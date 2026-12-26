#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Compile actual game-look owner and input dispatch with synthetic viewer and cursor."""
from pathlib import Path
import subprocess
import tempfile
import xml.etree.ElementTree as ET

ROOT=Path(__file__).resolve().parents[2]; VIEW=ROOT/'indra/newview'
source=(VIEW/'lltoolfocus.cpp').read_text(); header=(VIEW/'lltoolfocus.h').read_text(); inp=(VIEW/'llviewerinput.cpp').read_text()
keys=ET.parse(VIEW/'app_settings/key_bindings.xml').getroot()
for mode in ('first_person','third_person','sitting','edit_avatar'):
    found=keys.find(mode).findall("binding[@command='toggle_game_look']")
    assert len(found)==(1 if mode=='third_person' else 0)
    if found:
        assert found[0].get('key')=='Q' and found[0].get('mask')=='NONE'
        assert len(keys.find(mode).findall("binding[@key='Q'][@mask='NONE']"))==1
    assert all(keys.find(mode).find(f"binding[@key='{k}'][@mask='NONE']") is not None for k in 'WASD')
for locale in ('en','ru'):
    assert ET.parse(VIEW/f'skins/default/xui/{locale}/control_table_contents_movement.xml').find("rows[@name='toggle_game_look']/columns") is not None
assert 'REGISTER_KEYBOARD_ACTION("toggle_game_look", toggle_game_look);' in inp
assert 'REGISTER_KEYBOARD_GLOBAL_ACTION("toggle_game_look"' not in inp
assert 'if (load_mode != MODE_THIRD_PERSON)\n        registerTemporaryControl("toggle_game_look");' in (VIEW/'llkeyconflict.cpp').read_text()
assert 'if (translated_key == KEY_ESCAPE && translated_mask == MASK_NONE && LLToolGameLook::cancel())' in inp
window=(VIEW/'llviewerwindow.cpp').read_text()
assert 'LLToolGameLook::validateActive(gPipeline.hasRenderDebugFeatureMask(LLPipeline::RENDER_DEBUG_FEATURE_UI));' in window
assert 'gFocusMgr.setMouseCapture( NULL );' in window[window.index('void LLViewerWindow::handleFocusLost('):window.index('bool LLViewerWindow::handleTranslatedKeyDown(')]
assert 'LLToolGameLook::cancel();' in (VIEW/'llviewermenu.cpp').read_text().split('void toggle_mouselook()')[1].split('class LLViewMouselook')[0]
assert 'LLToolGameLook::clearPendingExitClicks();' in window[window.index('void LLViewerWindow::handleFocusLost('):window.index('bool LLViewerWindow::handleTranslatedKeyDown(')]
assert 'LLToolGameLook::clearPendingExitClicks();' in window[window.index('void LLViewerWindow::shutdownViews()'):window.index('void LLViewerWindow::showCursor()')]
# Compile the production dispatcher prefix through native captured-mouse/RMB
# forwarding, plus its no-UI exit branch. Ordinary UI/world callbacks beyond
# that boundary are recorded rather than executing the viewer.
start=window.index('bool LLViewerWindow::handleAnyMouseClick(')
end=window.index('        // Mark the click as handled',start)
no_ui_start=window.index('    if (game_look_exit_click)\n    {',end)
no_ui_end=window.index('    // Do not allow tool manager',no_ui_start)
dispatch=window[start:end]+'(void)window; (void)is_toolmgr_action; ++ordinary; return true;\n    }\n'+window[no_ui_start:no_ui_end]+'++ordinary; return true;\n}\n'

actual=source[source.index('LLToolGameLook::LLToolGameLook()'):source.index('// Globals')]
assert 'pickAsync' not in actual and 'agent_push_forward' not in actual and 'LLTool::handleMouse' not in actual
class_decl=header[header.index('class LLToolGameLook :'):header.index('extern bool gCameraBtnOrbit;')]
action=inp[inp.index('static bool toggle_game_look('):inp.index('// In-world keybindings, like walking or camera')]
scan=inp[inp.index('bool LLViewerInput::scanKey(const std::vector<LLKeyboardBinding>'):inp.index('// Called from scanKeyboard.')]
fixture=r'''
#include <cassert>
#include <cmath>
#include <functional>
#include <iostream>
#include <string>
#include <vector>
using S32=int; using F32=float; using KEY=int;using MASK=int;
constexpr F32 DEG_TO_RAD=0.017453292519943295f;
enum EMouseClickType{CLICK_LEFT,CLICK_RIGHT,CLICK_MIDDLE,CLICK_DOUBLELEFT,CLICK_BUTTON4,CLICK_BUTTON5};enum EKeystate{KEYSTATE_DOWN,KEYSTATE_UP,KEYSTATE_LEVEL};
enum{STATE_STARTED=2,RLV_BHVR_SETCAM_UNLOCK=1,VX=0,VY=1};
struct LLCoordGL{int mX=0,mY=0;}; int ll_round(float x){return static_cast<int>(x);}
#define LL_INFOS() std::cerr
#define LL_DEBUGS(x) std::cerr
#define LL_ENDL std::endl
bool gDebugClicks=false;
class LLTool;
struct Focus {LLTool* capture=nullptr;bool app=true,keyboard=false,top=false,locked=false;
 LLTool* getMouseCapture(){return capture;}void setMouseCapture(LLTool*);
 bool getAppHasFocus(){return app;}void* getKeyboardFocus(){return keyboard?this:nullptr;}
 void* getTopCtrl(){return top?this:nullptr;}bool focusLocked(){return locked;}}gFocusMgr;
class LLTool {
 public:explicit LLTool(const char*){} virtual ~LLTool()=default;
 virtual bool handleHover(S32,S32,MASK){return false;}virtual bool handleAnyMouseClick(S32,S32,MASK,EMouseClickType,bool){return false;}
 virtual bool handleScrollWheel(S32,S32,S32){return false;}virtual void onMouseCaptureLost(){}
 bool clipMouseWhenDown(){return true;} const char* getName(){return "fixture";}
 void screenPointToLocal(int x,int y,int* a,int* b){*a=x;*b=y;}
 bool hasMouseCapture(){return gFocusMgr.capture==this;}void setMouseCapture(bool b){if(b)gFocusMgr.setMouseCapture(this);else if(hasMouseCapture())gFocusMgr.setMouseCapture(nullptr);}
};
void Focus::setMouseCapture(LLTool* next){if(next==capture)return;LLTool* old=capture;capture=next;if(old)old->onMouseCaptureLost();}
template<class T> struct LLSingleton {static inline T* p=nullptr;static bool instanceExists(){return p!=nullptr;}static T* getInstance(){static T instance;p=&instance;return p;}};
#define LLSINGLETON(T) public: T()
struct LLToolCamera:LLTool {LLToolCamera():LLTool("native"){}static LLToolCamera* getInstance(){static LLToolCamera t;return &t;}static bool instanceExists(){return true;}};
struct LLToolPie:LLTool {LLToolPie():LLTool("pie"){}static LLToolPie* getInstance(){static LLToolPie t;return &t;}};
struct LLToolMgr {LLTool* base=LLToolPie::getInstance(),*current=base;static LLToolMgr* getInstance(){static LLToolMgr t;return &t;} LLTool* getBaseTool(){return base;}LLTool* getCurrentTool(){return current;}};
using LLMouseHandler=LLTool;
struct LLView {static inline bool sDebugMouseHandling=false; static inline std::string sMouseHandlerMessage;};
struct Menu {void resetMenuTrigger(){}}; Menu* gMenuBarView=nullptr;
struct LLUI{static LLUI* getInstance(){static LLUI t;return &t;}void resetMouseIdleTimer(){}};
struct LLViewerEventRecorder {static LLViewerEventRecorder& instance(){static LLViewerEventRecorder t;return t;} void setMouseGlobalCoords(int,int){} void logMouseEvent(std::string,std::string){}};
struct View {bool visible=true;bool isInVisibleChain()const{return visible;}bool getVisible()const{return visible;}};
struct Main {View* hud=nullptr;View* findChildView(const char*,bool){return hud;}};
struct Window {bool shown=true,minimized=false,hidden=false,wrap=false;int capture=0,release=0;bool clipped=false;void captureMouse(){++capture;}void releaseMouse(){++release;}void setMouseClipping(bool v){clipped=v;}bool getVisible(){return shown;}bool getMinimized(){return minimized;}bool isCursorHidden(){return hidden;}bool isWrapMouse()const{return wrap;}};
using LLWindow=Window;
struct LLViewerWindow {Main main;Window window;Window* mWindow=&window;struct {float mV[2]={1.f,1.f};}mDisplayScale;int ordinary=0,pies=0;LLTool* replace_on_show=nullptr;
 bool handleAnyMouseClick(LLWindow*,LLCoordGL,MASK,EMouseClickType,bool,bool&);void handlePieMenu(int,int,MASK){++pies;}int width=640,height=480,dx=0,dy=0,hides=0,shows=0,centres=0,wheel=0;bool left=false,right=false,middle=false,root=true;bool &mLeftMouseDown=left,&mRightMouseDown=right,&mMiddleMouseDown=middle;
 Window* getWindow(){return &window;}Main* getMainView(){return root?&main:nullptr;}
 bool getCursorHidden(){return window.hidden;}bool getLeftMouseDown(){return left;}bool getMiddleMouseDown(){return middle;}bool getRightMouseDown(){return right;}
 int getWorldViewWidthScaled(){return width;}int getWorldViewHeightScaled(){return height;}int getCurrentMouseDX(){return dx;}int getCurrentMouseDY(){return dy;}
 void hideCursor(){window.hidden=true;++hides;}void showCursor(){window.hidden=false;++shows;if(replace_on_show){gFocusMgr.setMouseCapture(replace_on_show);replace_on_show=nullptr;}}
 void moveCursorToCenter(){dx=dy=0;++centres;}void handleScrollWheel(int n){assert(gFocusMgr.capture==nullptr);wheel+=n;}
} viewer,*gViewerWindow=&viewer;
struct LLStartUp {static inline int state=STATE_STARTED;static int getStartupState(){return state;}};
bool gDisconnected=false;struct LLAgent{enum{TELEPORT_NONE=0};bool init=true;int teleport=0;bool isInitialized(){return init;}int getTeleportState(){return teleport;}}gAgent;
struct Avatar{bool sitting=false;bool isSitting(){return sitting;}}avatar,*gAgentAvatarp=&avatar;bool isAgentAvatarValid(){return gAgentAvatarp!=nullptr;}
struct Camera{bool initialized=true,third=true,focus=true,first=false;int around=0,over=0;float a=0,b=0;bool isInitialized(){return initialized;}bool cameraThirdPerson(){return third;}bool getFocusOnAvatar(){return focus;}bool cameraMouselook(){return first;}void cameraOrbitAround(float v){++around;a=v;}void cameraOrbitOver(float v){++over;b=v;}}gAgentCamera;
View morph,*gMorphView=&morph;
struct Saved{bool freeze=false;int warp=1;bool getBOOL(const char*){return freeze;}int getS32(const char*){return warp;}}gSavedSettings;
struct LLPipeline{enum{RENDER_DEBUG_FEATURE_UI=1};bool ui=true;bool hasRenderDebugFeatureMask(int){return ui;}}gPipeline;
struct LLModalDialog{static inline int count=0;static int activeCount(){return count;}};
struct LLViewerJoystick{bool override_camera=false;static LLViewerJoystick* getInstance(){static LLViewerJoystick t;return &t;}bool getOverrideCamera(){return override_camera;}};
struct LLFloaterCamera{static inline bool free=false;static bool inFreeCameraMode(){return free;}};
struct RlvActions{static inline bool preset=false,distance=false,fov=false;static bool isCameraPresetLocked(){return preset;}static bool isCameraDistanceClamped(){return distance;}static bool isCameraFOVClamped(){return fov;}};
struct {bool locked=false;bool hasBehaviour(int){return locked;}}gRlvHandler;
struct LLKeyboardBinding{KEY mKey;MASK mMask;std::function<bool(EKeystate)> mFunction;std::string mFunctionName;};
struct LLViewerInput{int globals=0;std::function<void()> global_hook;void handleGlobalBindsMouse(EMouseClickType,MASK,bool){++globals;if(global_hook)global_hook();}bool scanKey(const std::vector<LLKeyboardBinding>&,S32,KEY,MASK,bool,bool,bool,bool)const;}input;LLViewerInput& gViewerInput=input;
'''
scenarios=r'''
int main(){
 View hud;viewer.main.hud=&hud;morph.visible=false;
 LLTool other("other");auto* look=LLToolGameLook::getInstance();
 auto denied=[&]{int h=viewer.hides;assert(!LLToolGameLook::toggle());assert(viewer.hides==h&&!look->hasMouseCapture());};
 gDisconnected=true;denied();gDisconnected=false;LLStartUp::state=0;denied();LLStartUp::state=STATE_STARTED;
 gAgent.init=false;denied();gAgent.init=true;gAgent.teleport=1;denied();gAgent.teleport=0;
 gAgentAvatarp=nullptr;denied();gAgentAvatarp=&avatar;avatar.sitting=true;denied();avatar.sitting=false;
 gAgentCamera.initialized=false;denied();gAgentCamera.initialized=true;gAgentCamera.third=false;denied();gAgentCamera.third=true;
 gAgentCamera.focus=false;denied();gAgentCamera.focus=true;morph.visible=true;denied();morph.visible=false;
 gSavedSettings.freeze=true;denied();gSavedSettings.freeze=false;gPipeline.ui=false;denied();gPipeline.ui=true;
 gFocusMgr.app=false;denied();gFocusMgr.app=true;gFocusMgr.keyboard=true;denied();gFocusMgr.keyboard=false;
 gFocusMgr.top=true;denied();gFocusMgr.top=false;gFocusMgr.locked=true;denied();gFocusMgr.locked=false;
 LLModalDialog::count=1;denied();LLModalDialog::count=0;LLViewerJoystick::getInstance()->override_camera=true;denied();LLViewerJoystick::getInstance()->override_camera=false;
 LLFloaterCamera::free=true;denied();LLFloaterCamera::free=false;RlvActions::preset=true;denied();RlvActions::preset=false;
 RlvActions::distance=true;denied();RlvActions::distance=false;RlvActions::fov=true;denied();RlvActions::fov=false;gRlvHandler.locked=true;denied();gRlvHandler.locked=false;
 hud.visible=false;denied();hud.visible=true;viewer.window.minimized=true;denied();viewer.window.minimized=false;
 viewer.window.shown=false;denied();viewer.window.shown=true;gSavedSettings.warp=0;denied();gSavedSettings.warp=1;
 viewer.width=0;denied();viewer.width=640;viewer.left=true;denied();viewer.left=false;viewer.right=true;denied();viewer.right=false;
 viewer.middle=true;denied();viewer.middle=false;viewer.window.hidden=true;denied();viewer.window.hidden=false;
 gFocusMgr.setMouseCapture(&other);denied();assert(gFocusMgr.capture==&other);gFocusMgr.setMouseCapture(nullptr);
 LLToolMgr::getInstance()->base=&other;denied();LLToolMgr::getInstance()->base=LLToolPie::getInstance();
 LLToolMgr::getInstance()->current=&other;denied();LLToolMgr::getInstance()->current=LLToolPie::getInstance();
 std::vector<LLKeyboardBinding> binds{{'Q',0,toggle_game_look,"toggle_game_look"}};
 auto key=[&](int mask,bool down,bool up,bool level,bool repeat){return input.scanKey(binds,binds.size(),'Q',mask,down,up,level,repeat);};
 assert(!key(1,true,false,false,false));assert(key(0,true,false,false,false));assert(look->hasMouseCapture()&&viewer.window.hidden);
 key(0,true,false,true,true);key(0,false,false,true,false);key(0,false,true,false,false);assert(look->hasMouseCapture());
 viewer.dx=16;viewer.dy=-8;assert(look->handleHover(0,0,0));assert(gAgentCamera.around==1&&gAgentCamera.over==1);
 assert(std::fabs(gAgentCamera.a+16*360.f*DEG_TO_RAD/640)<1e-5f&&std::fabs(gAgentCamera.b-8*360.f*DEG_TO_RAD/640)<1e-5f);
 assert(viewer.dx==0&&viewer.dy==0&&viewer.window.hidden);
 assert(key(0,true,false,false,false));assert(!look->hasMouseCapture()&&!viewer.window.hidden);
 auto start=[&]{assert(LLToolGameLook::toggle()&&look->hasMouseCapture()&&viewer.window.hidden);};
 auto released=[&]{assert(!look->hasMouseCapture()&&!viewer.window.hidden);};
 for(bool* state:{&gDisconnected,&gFocusMgr.keyboard,&gFocusMgr.top,&gFocusMgr.locked,&avatar.sitting,&gSavedSettings.freeze,&morph.visible,&RlvActions::preset}){
    start();*state=true;LLToolGameLook::validateActive(true);released();*state=false;
 }
 start();gAgent.teleport=2;LLToolGameLook::validateActive(true);released();gAgent.teleport=0;
 start();gFocusMgr.app=false;gFocusMgr.setMouseCapture(nullptr);released();gFocusMgr.app=true;
 start();LLToolGameLook::validateActive(false);released();
 start();gFocusMgr.setMouseCapture(&other);released();assert(gFocusMgr.capture==&other&&!LLToolGameLook::cancel());gFocusMgr.setMouseCapture(nullptr);
 start();gFocusMgr.setMouseCapture(LLToolCamera::getInstance());assert(!look->hasMouseCapture()&&viewer.window.hidden);gFocusMgr.setMouseCapture(nullptr);viewer.showCursor();
 start();gAgentCamera.first=true;gFocusMgr.setMouseCapture(nullptr);assert(!look->hasMouseCapture()&&viewer.window.hidden);gAgentCamera.first=false;viewer.showCursor();
 start();assert(!look->handleAnyMouseClick(0,0,0,CLICK_RIGHT,true));released();
 start();assert(look->handleAnyMouseClick(0,0,0,CLICK_LEFT,true));released();assert(LLToolGameLook::consumeExitClick(CLICK_LEFT,false));
 start();assert(look->handleScrollWheel(0,0,2));released();assert(viewer.wheel==2);
 start();assert(LLToolGameLook::cancel());released();assert(!LLToolGameLook::cancel());
 // Dispatcher prefix is verbatim production; only ordinary downstream
 // UI/world action calls are counted. The captured branch is not simulated.
 auto click=[&](EMouseClickType type,bool down){bool world=false;return viewer.handleAnyMouseClick(&viewer.window,LLCoordGL{},0,type,down,world);};
 auto count=[&]{return viewer.ordinary+viewer.pies+input.globals;};
 for(auto button:{CLICK_LEFT,CLICK_MIDDLE,CLICK_DOUBLELEFT}){
    LLToolGameLook::clearPendingExitClicks();start();int n=count(),d=viewer.window.capture,u=viewer.window.release;
    assert(click(button,true));released();assert(count()==n&&viewer.window.capture==d+1&&viewer.window.clipped);
    // Unrelated up does not consume the matching pending pair.
    if(button==CLICK_MIDDLE){assert(click(CLICK_LEFT,false));n=count();u=viewer.window.release;}
    auto up=button==CLICK_DOUBLELEFT?CLICK_LEFT:button;assert(click(up,false));assert(count()==n&&viewer.window.release==u+1&&!viewer.window.clipped);
    assert(click(up,true));assert(click(up,false));assert(count()==n+4);
 }
 // Platforms may send DOUBLELEFT down after an already swallowed left pair.
 // Native dispatch still sees it before LLViewerInput's skip flag, so retire it here.
 start();int n=count();assert(click(CLICK_LEFT,true));released();assert(click(CLICK_LEFT,false));
 assert(click(CLICK_DOUBLELEFT,true));assert(click(CLICK_LEFT,false));assert(count()==n);
 assert(click(CLICK_LEFT,true));assert(click(CLICK_LEFT,false));
 assert(click(CLICK_DOUBLELEFT,true));assert(click(CLICK_LEFT,false));assert(count()==n+8);
 start();n=count();assert(click(CLICK_LEFT,true));released();LLToolGameLook::clearPendingExitClicks();
 assert(click(CLICK_LEFT,true));assert(click(CLICK_LEFT,false));assert(count()==n+4);
 start();n=count();assert(click(CLICK_LEFT,true));released();gPipeline.ui=false;
 int upcalls=viewer.window.release;assert(click(CLICK_LEFT,false));assert(count()==n&&viewer.window.release==upcalls+1&&!viewer.window.clipped&&!viewer.left);gPipeline.ui=true;
 for(auto button:{CLICK_LEFT,CLICK_MIDDLE}){
    start();n=count();assert(click(button,true));released();gDisconnected=true;
    LLToolGameLook::validateActive(true);assert(click(button,false));assert(count()==n);gDisconnected=false;
 }
 start();n=count();assert(click(CLICK_LEFT,true));released();gAgent.teleport=2;
 LLToolGameLook::validateActive(true);assert(click(CLICK_LEFT,false));assert(count()==n);gAgent.teleport=0;
 for(bool* bad:{&gDisconnected,&gFocusMgr.top,&gFocusMgr.keyboard}){
    start();*bad=true;n=count();assert(click(CLICK_RIGHT,true));released();
    LLToolGameLook::validateActive(true);assert(click(CLICK_RIGHT,false));assert(count()==n);*bad=false;
 }
 start();LLModalDialog::count=1;n=count();assert(click(CLICK_RIGHT,true));released();assert(click(CLICK_RIGHT,false));assert(count()==n);LLModalDialog::count=0;
 start();gAgent.teleport=2;n=count();assert(click(CLICK_RIGHT,true));released();assert(click(CLICK_RIGHT,false));assert(count()==n);gAgent.teleport=0;
 start();n=viewer.pies;assert(click(CLICK_RIGHT,true));released();assert(viewer.pies==n+1);assert(click(CLICK_RIGHT,false));
 start();n=viewer.pies;input.global_hook=[&]{LLModalDialog::count=1;};assert(click(CLICK_RIGHT,true));released();input.global_hook={};assert(click(CLICK_RIGHT,false));assert(viewer.pies==n);LLModalDialog::count=0;
 start();n=viewer.pies;viewer.replace_on_show=&other;assert(click(CLICK_RIGHT,true));assert(gFocusMgr.capture==&other&&viewer.pies==n);assert(click(CLICK_RIGHT,false));assert(gFocusMgr.capture==&other);gFocusMgr.setMouseCapture(nullptr);
 for(auto button:{CLICK_BUTTON4,CLICK_BUTTON5}){start();n=input.globals;assert(!click(button,true));released();assert(click(button,false));assert(input.globals==n+2);}
 std::cout<<"Game look: admission, Q edge/modifiers, native orbit deltas, cursor ownership, interruption, matched dispatcher clicks/wheel passed\n";

}
'''
with tempfile.TemporaryDirectory() as d:
    cpp=Path(d)/'look.cpp';exe=Path(d)/'look';cpp.write_text(fixture+class_decl+actual+action+scan+dispatch+scenarios)
    subprocess.run(['c++','-std=c++20','-Wall','-Wextra','-Werror',str(cpp),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
