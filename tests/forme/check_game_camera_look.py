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
# Native persisted control, exact View-tab binding, native reset and preference
# save/cancel semantics. No real saved profile is read or written.
settings=ET.parse(VIEW/'app_settings/settings.xml').getroot().find('map')
settings_map={node.text:settings[i+1] for i,node in enumerate(settings) if node.tag=='key'}
setting=settings_map['ForMeGameLookSensitivity']
fields={node.text:setting[i+1].text for i,node in enumerate(setting) if node.tag=='key'}
assert fields['Type']=='F32' and fields['Persist']=='1' and float(fields['Value'])==1.0
for name,kind,value in [('ForMeGameLookVerticalScale','F32',1.0),('ForMeGameLookInvertVertical','Boolean',0.0)]:
    setting=settings_map[name]
    fields={node.text:setting[i+1].text for i,node in enumerate(setting) if node.tag=='key'}
    assert fields['Type']==kind and fields['Persist']=='1' and float(fields['Value'])==value
pref_root=ET.parse(VIEW/'skins/default/xui/en/panel_preferences_move.xml').getroot()
view_tab=pref_root.find(".//panel[@name='tab-view']")
slider=view_tab.find("slider[@name='game_look_sensitivity']")
reset=view_tab.find("button[@name='Def_ForMeGameLookSensitivity']")
assert slider.get('control_name')=='ForMeGameLookSensitivity'
assert tuple(float(slider.get(key)) for key in ('min_val','max_val','initial_value','increment'))==(0.25,3.,1.,0.05)
assert reset.find("button.commit_callback[@function='ResetControl'][@parameter='ForMeGameLookSensitivity']") is not None
vertical=view_tab.find("slider[@name='game_look_vertical_scale']")
vertical_reset=view_tab.find("button[@name='Def_ForMeGameLookVerticalScale']")
invert=view_tab.find("check_box[@name='game_look_invert_vertical']")
assert vertical.get('control_name')=='ForMeGameLookVerticalScale'
assert tuple(float(vertical.get(key)) for key in ('min_val','max_val','initial_value','increment'))==(0.25,2.,1.,0.05)
assert vertical_reset.find("button.commit_callback[@function='ResetControl'][@parameter='ForMeGameLookVerticalScale']") is not None
assert invert.get('control_name')=='ForMeGameLookInvertVertical'
assert pref_root.find(".//panel[@name='tab-mouselook']/check_box[@name='invert_mouse']").get('control_name')=='InvertMouse'
assert pref_root.find(".//panel[@name='tab-mouselook']/slider[@control_name='MouseSensitivity']") is not None
ru=ET.parse(VIEW/'skins/default/xui/ru/panel_preferences_move.xml').getroot().find(".//panel[@name='tab-view']")
assert ru.find("slider[@name='game_look_sensitivity']").get('label')=='Чувствительность обзора Q'
assert ru.find("button[@name='Def_ForMeGameLookSensitivity']").get('tool_tip')
assert ru.find("slider[@name='game_look_vertical_scale']").get('label')=='Вертикальная скорость Q'
assert ru.find("button[@name='Def_ForMeGameLookVerticalScale']").get('tool_tip')
assert ru.find("check_box[@name='game_look_invert_vertical']").get('label')=='Инвертировать вертикаль обзора Q'
# Native LLView::createRect top-left placement rules (top_pad, top_delta,
# same bottom for left_pad and VPAD=4 by default), on existing explicit sizes.
layout_source=(ROOT/'indra/llui/llview.cpp').read_text()
assert 'p.bottom_delta = -(p.rect.height + p.top_pad);' in layout_source
assert 'const S32 VPAD = 4;' in layout_source
x=y=w=h=0; rects={}
for node in view_tab:
    a=node.attrib; w2=int(a.get('width',w));h2=int(a.get('height',h))
    if 'top' in a:y2=int(a['top'])
    elif 'top_pad' in a:y2=y+h+int(a['top_pad'])
    elif 'top_delta' in a:y2=y+int(a['top_delta'])
    elif 'left_delta' in a or 'left_pad' in a:y2=y+h-h2
    else:y2=y+h+4
    if 'left_pad' in a:x2=x+w+int(a['left_pad'])
    elif 'left_delta' in a:x2=x+int(a['left_delta'])
    else:x2=int(a.get('left',x))
    rects[node.get('name')]=(x2,y2,w2,h2);x,y,w,h=x2,y2,w2,h2
assert rects['mouse_warp_combo']==(110,331,100,23)
assert rects['game_look_sensitivity']==(20,366,400,20)
assert rects['Def_ForMeGameLookSensitivity']==(424,366,20,20)
assert rects['game_look_vertical_scale']==(20,392,400,20)
assert rects['Def_ForMeGameLookVerticalScale']==(424,392,20,20)
assert rects['game_look_invert_vertical']==(20,418,400,16)
body=pref_root.find(".//panel[@name='compact_preferences_body']")
# Conservative: reserve top/bottom/panel boundaries plus tab header; existing
# parent is scrollable, not clipped by the smaller viewport.
assert 434 < int(body.get('height'))-21-20 and 444 < int(body.get('width'))-20
reset_source=(VIEW/'llviewermenu.cpp').read_text();assert 'gSavedSettings.getControl(callback_data)->resetToDefault(true);' in reset_source
prefs_source=(VIEW/'llfloaterpreference.cpp').read_text();assert 'mSavedValues[control] = control->getValue();' in prefs_source and 'control->set(ctrl_value);' in prefs_source

# Compile the production dispatcher prefix through native captured-mouse/RMB
# forwarding, plus its no-UI exit branch. Ordinary UI/world callbacks beyond
# that boundary are recorded rather than executing the viewer.
start=window.index('bool LLViewerWindow::handleAnyMouseClick(')
end=window.index('        // Mark the click as handled',start)
no_ui_start=window.index('    if (game_look_exit_click)\n    {',end)
no_ui_end=window.index('    // Do not allow tool manager',no_ui_start)
dispatch=window[start:end]+'(void)window; (void)is_toolmgr_action; ++ordinary; return true;\n    }\n'+window[no_ui_start:no_ui_end]+'++ordinary; return true;\n}\n'

# Keep the fixture's selection-handle cv semantics aligned with the real
# API: a const handle returns a const object, and the count cleans dead nodes.
safe_handle=(ROOT/'indra/llcommon/llsafehandle.h').read_text()
select_header=(VIEW/'llselectmgr.h').read_text()
assert 'const Type* operator->() const' in safe_handle
assert 'Type*   operator->()' in safe_handle
assert 'typedef LLSafeHandle<LLObjectSelection> LLObjectSelectionHandle;' in select_header
assert 'S32 getObjectCount();' in select_header
assert 'ESelectType getSelectType() const' in select_header

# Native center and viewport refresh execute verbatim in the recorder.
# LLUI scales absolute screen coordinates; platform GL/window conversion is
# an explicit fixture identity (real OS cursor/DPI acceptance remains pending).
center_start=window.index('void LLViewerWindow::moveCursorToCenter()')
native_center=window[center_start:window.index('//////////////////////////////////////////////////////////////////////',center_start)]
native_update=window[window.index('void LLViewerWindow::updateWorldViewRect('):window.index('void LLViewerWindow::saveLastMouse(')]
native_scale=window[window.index('LLRect  LLViewerWindow::calcScaledRect('):window.index('S32 LLViewerWindow::getChatConsoleBottomPad()')]
ui_source=(ROOT/'indra/llui/llui.cpp').read_text()
native_screen=ui_source[ui_source.index('void LLUI::setMousePositionScreen('):ui_source.index('void LLUI::getMousePositionScreen(')]
assert 'mWindow->getCursorDelta(&delta)' in window
assert 'mWorldViewPlaceholder.get()->calcScreenRect()' in native_update
assert 'updateWorldViewRect(world_view_uses_full_window);' in window
assert 'LLCoordGL(screen_x, screen_y).convert()' in native_screen
actual=source[source.index('LLToolGameLook::LLToolGameLook()'):source.index('// Globals')]
assert 'pickAsync' not in actual and 'agent_push_forward' not in actual and 'LLTool::handleMouse' not in actual
class_decl=header[header.index('class LLToolGameLook :'):header.index('extern bool gCameraBtnOrbit;')]
action=inp[inp.index('static bool toggle_game_look('):inp.index('// In-world keybindings, like walking or camera')]
scan=inp[inp.index('bool LLViewerInput::scanKey(const std::vector<LLKeyboardBinding>'):inp.index('// Called from scanKeyboard.')]
# Execute the actual native wheel handler and avatar-focused orbit-in branch.
# The first-person transition prefix (including native refusal and release) is
# exact; its later tool/UI/animation operations are a synthetic acquisition.
camera_source=(VIEW/'llagentcamera.cpp').read_text()
wheel_start=camera_source.index('void LLAgentCamera::handleScrollWheel(')
wheel_end=camera_source.index('// getCameraMinOffGround()',wheel_start)
native_wheel=camera_source[wheel_start:camera_source.rindex('}',wheel_start,wheel_end)+1]
orbit_start=camera_source.index('void LLAgentCamera::cameraOrbitIn(')
orbit_end=camera_source.index('    else\n    {',orbit_start)
native_orbit=camera_source[orbit_start:orbit_end].replace('\n{','\n{\n    ++wheelOrbitCalls;',1)+'else { assert(false); }\n}\n'
transition_start=camera_source.index('void LLAgentCamera::changeCameraToMouselook(')
transition_end=camera_source.index('    // visibility changes at end of animation',transition_start)
transition=camera_source[transition_start:transition_end]+'    (void)animate;\n    assert(!LLToolGameLook::getInstance()->hasMouseCapture());\n    ++acceptedTransitions;\n    first=true; third=false; mCameraMode=CAMERA_MODE_MOUSELOOK;\n    gViewerWindow->hideCursor();\n}\n'

fixture=r'''
#include <cassert>
#include <cmath>
#include <limits>
#include <type_traits>
#include <algorithm>
#include <functional>
#include <iostream>
#include <string>
#include <vector>
using S32=int; using F32=float; using KEY=int;using MASK=int;
constexpr F32 DEG_TO_RAD=0.017453292519943295f;
enum EMouseClickType{CLICK_LEFT,CLICK_RIGHT,CLICK_MIDDLE,CLICK_DOUBLELEFT,CLICK_BUTTON4,CLICK_BUTTON5};enum EKeystate{KEYSTATE_DOWN,KEYSTATE_UP,KEYSTATE_LEVEL};
enum{STATE_STARTED=2,RLV_BHVR_SETCAM_UNLOCK=1,VX=0,VY=1,VZ=2,MASK_NONE=0,MASK_SHIFT=1,MASK_CONTROL=2,SELECT_TYPE_HUD=3,CAMERA_MODE_THIRD_PERSON=4,CAMERA_MODE_FOLLOW=5,CAMERA_MODE_MOUSELOOK=6};
constexpr float F_SQRT2=1.4142135623730950488016887242097f,MIN_ZOOM_FRACTION=0.25f,MAX_ZOOM_FRACTION=8.f;
float llmax(float a,float b){return std::max(a,b);} float llclamp(float v,float a,float b){return std::clamp(v,a,b);}
struct LLRect{int mLeft=0,mTop=0,mRight=0,mBottom=0;int getWidth()const{return mRight-mLeft;}int getHeight()const{return mTop-mBottom;}bool operator==(const LLRect&)const=default;};
struct LLVector2{float mV[2]={1.f,1.f};bool operator==(const LLVector2&)const=default;};
struct LLCoordGL{int mX=0,mY=0;void set(int x,int y){mX=x;mY=y;}LLCoordGL convert()const{return *this;}bool operator==(const LLCoordGL&)const=default;};
int ll_round(float x){return static_cast<int>(std::floor(x+.5f));} int llmax(int a,int b){return std::max(a,b);}
#define LL_RECORD_BLOCK_TIME(x) ((void)0)
bool gResizeScreenTexture=false;
struct LLViewerCamera{int heights=0,aspects=0;static LLViewerCamera* getInstance(){static LLViewerCamera t;return &t;}void setViewHeightInPixels(int){++heights;}void setAspect(float){++aspects;}};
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
struct Window;
struct LLView {static inline bool sDebugMouseHandling=false; static inline std::string sMouseHandlerMessage;static Window* getWindow();};
struct Menu {void resetMenuTrigger(){}}; Menu* gMenuBarView=nullptr;
struct LLUI{static inline LLVector2 scale;static LLUI* getInstance(){static LLUI t;return &t;}static const LLVector2& getScaleFactor(){return scale;}void resetMouseIdleTimer(){}void setMousePositionScreen(int,int);};
struct LLViewerEventRecorder {static LLViewerEventRecorder& instance(){static LLViewerEventRecorder t;return t;} void setMouseGlobalCoords(int,int){} void logMouseEvent(std::string,std::string){}};
struct View {bool visible=true;bool isInVisibleChain()const{return visible;}bool getVisible()const{return visible;}};
struct Main {View* hud=nullptr;View* findChildView(const char*,bool){return hud;}};
struct Window {bool shown=true,minimized=false,hidden=false,wrap=false;int capture=0,release=0,warps=0;LLCoordGL pos;void setCursorPosition(LLCoordGL p){pos=p;++warps;}bool clipped=false;void captureMouse(){++capture;}void releaseMouse(){++release;}void setMouseClipping(bool v){clipped=v;}bool getVisible(){return shown;}bool getMinimized(){return minimized;}bool isCursorHidden(){return hidden;}bool isWrapMouse()const{return wrap;}};
using LLWindow=Window;
struct Placeholder{LLRect rect;LLRect calcScreenRect()const{return rect;}};
struct PlaceholderHandle{Placeholder* value=nullptr;Placeholder* get()const{return value;}};
struct LLViewerWindow {Main main;Window window;Window* mWindow=&window;LLVector2 mDisplayScale;int ordinary=0,pies=0;LLTool* replace_on_show=nullptr;
 LLRect mWindowRectRaw{0,480,640,0},mWorldViewRectRaw{0,480,640,0},mWorldViewRectScaled{0,480,640,0};
 PlaceholderHandle mWorldViewPlaceholder;LLRect old_signal,new_signal;int signals=0;
 void mOnWorldViewRectUpdated(LLRect old_rect,LLRect new_rect){old_signal=old_rect;new_signal=new_rect;++signals;}
 static LLRect calcScaledRect(const LLRect&,const LLVector2&);void updateWorldViewRect(bool);
 float getWorldViewAspectRatio()const{return float(mWorldViewRectRaw.getWidth())/mWorldViewRectRaw.getHeight();}
 LLCoordGL mCurrentMousePoint,mLastMousePoint,mCurrentMouseDelta;
 bool handleAnyMouseClick(LLWindow*,LLCoordGL,MASK,EMouseClickType,bool,bool&);void handlePieMenu(int,int,MASK){++pies;}int &width=mWorldViewRectScaled.mRight,&height=mWorldViewRectScaled.mTop,&dx=mCurrentMouseDelta.mX,&dy=mCurrentMouseDelta.mY;
 int hides=0,shows=0,wheel=0;bool left=false,right=false,middle=false,root=true;bool &mLeftMouseDown=left,&mRightMouseDown=right,&mMiddleMouseDown=middle;
 Window* getWindow(){return &window;}Main* getMainView(){return root?&main:nullptr;}
 bool getCursorHidden(){return window.hidden;}bool getLeftMouseDown(){return left;}bool getMiddleMouseDown(){return middle;}bool getRightMouseDown(){return right;}
 LLRect getWorldViewRectScaled()const{return mWorldViewRectScaled;}LLRect getWorldViewRectRaw()const{return mWorldViewRectRaw;}const LLVector2& getDisplayScale()const{return mDisplayScale;}
 int getWorldViewWidthScaled(){return mWorldViewRectScaled.getWidth();}int getWorldViewHeightScaled(){return mWorldViewRectScaled.getHeight();}int getCurrentMouseDX(){return dx;}int getCurrentMouseDY(){return dy;}
 void hideCursor(){window.hidden=true;++hides;}void showCursor(){window.hidden=false;++shows;if(replace_on_show){gFocusMgr.setMouseCapture(replace_on_show);replace_on_show=nullptr;}}
 void moveCursorToCenter();void handleScrollWheel(int n){assert(gFocusMgr.capture==nullptr);wheel+=n;}
} viewer,*gViewerWindow=&viewer;
Window* LLView::getWindow(){return &viewer.window;}
struct LLStartUp {static inline int state=STATE_STARTED;static int getStartupState(){return state;}};
bool gDisconnected=false;struct LLAgent{enum{TELEPORT_NONE=0};bool init=true;int teleport=0;bool isInitialized(){return init;}int getTeleportState(){return teleport;}}gAgent;
struct Avatar{bool sitting=false;bool isSitting(){return sitting;}}avatar,*gAgentAvatarp=&avatar;bool isAgentAvatarValid(){return gAgentAvatarp!=nullptr;}
struct LLVector3{float mV[3]={10.f,0.f,0.f};float magVec()const{return mV[0];}};
struct LLVector3d{double mdV[3]={10.,0.,0.};double magVec()const{return mdV[0];}};
struct LLAgentCamera{bool initialized=true,third=true,focus=true,first=false,mCameraAnimating=false;
 bool &mFocusOnAvatar=focus;int mCameraMode=CAMERA_MODE_THIRD_PERSON,around=0,over=0,wheelOrbitCalls=0,acceptedTransitions=0,hudZoom=0;
 float a=0,b=0,mCameraZoomFraction=1.f,mTargetCameraDistance=10.f; LLVector3d mCameraFocusOffsetTarget;
 struct {bool getPositionLocked(){return false;}void zoom(int){}bool isZoomedToMinimumDistance(){return false;}}mFollowCam;
 bool isInitialized(){return initialized;}bool cameraThirdPerson(){return third;}bool getFocusOnAvatar(){return focus;}bool cameraMouselook(){return first;}
 void cameraOrbitAround(float v){++around;a=v;}void cameraOrbitOver(float v){++over;b=v;}
 void cameraZoomIn(float){++hudZoom;} LLVector3 getCameraOffsetInitial(){return {};}
 float getCameraOffsetScale(){return 1.f;}bool isDisableCameraConstraints(){return false;}
 void handleScrollWheel(S32);void cameraOrbitIn(F32);void changeCameraToMouselook(bool);
}gAgentCamera;
View morph,*gMorphView=&morph;
struct Saved{bool freeze=false,disable_wheel=false,enable_mouselook=true,invert_vertical=false;int warp=1,writes=0;float sensitivity=1.f,vertical=1.f;
 bool getBOOL(const char* key){std::string k(key);return k=="EnableMouselook"?enable_mouselook:k=="FSDisableMouseWheelCameraZoom"?disable_wheel:k=="ForMeGameLookInvertVertical"?invert_vertical:freeze;}
 float getF32(const char* key){std::string k(key);assert(k=="ForMeGameLookSensitivity"||k=="ForMeGameLookVerticalScale");return k=="ForMeGameLookVerticalScale"?vertical:sensitivity;}int getS32(const char*){return warp;}LLVector3d getVector3d(const char*){return {};}LLVector3 getVector3(const char*){return {};}
 void setVector3d(const char*,LLVector3d){++writes;}void setVector3(const char*,LLVector3){++writes;}}gSavedSettings;
template<class T>struct LLCachedControl{const char* key;LLCachedControl(Saved&,const char* k,T = T{}):key(k){}operator T()const{if constexpr(std::is_same_v<T,F32>)return gSavedSettings.getF32(key);else if constexpr(std::is_same_v<T,S32>)return gSavedSettings.getS32(key);else return gSavedSettings.getBOOL(key);}T operator()()const{return static_cast<T>(*this);}};
struct Keyboard{MASK mask=MASK_NONE;MASK currentMask(bool){return mask;}}keyboard,*gKeyboard=&keyboard;
struct Selection{int count=0,type=0;int getObjectCount(){return count;}int getSelectType()const{return type;}}selection;
struct LLObjectSelectionHandle{
 Selection* ptr;
 const Selection* operator->()const{return ptr;}
 Selection* operator->(){return ptr;}
};
struct LLSelectMgr{static LLSelectMgr* getInstance(){static LLSelectMgr t;return &t;}LLObjectSelectionHandle getSelection(){return {&selection};}};
struct LLPipeline{enum{RENDER_DEBUG_FEATURE_UI=1};bool ui=true;bool hasRenderDebugFeatureMask(int){return ui;}}gPipeline;
struct LLModalDialog{static inline int count=0;static int activeCount(){return count;}};
struct LLViewerJoystick{bool override_camera=false;static LLViewerJoystick* getInstance(){static LLViewerJoystick t;return &t;}bool getOverrideCamera(){return override_camera;}};
struct LLFloaterCamera{static inline bool free=false;static bool inFreeCameraMode(){return free;}};
struct RlvActions{static inline bool preset=false,distance=false,fov=false,enabled=false,allow_mouselook=true;static bool isRlvEnabled(){return enabled;}static bool canChangeToMouselook(){return allow_mouselook;}static bool isCameraPresetLocked(){return preset;}static bool isCameraDistanceClamped(){return distance;}static bool isCameraFOVClamped(){return fov;}};
struct {bool locked=false;bool hasBehaviour(int){return locked;}}gRlvHandler;
struct LLKeyboardBinding{KEY mKey;MASK mMask;std::function<bool(EKeystate)> mFunction;std::string mFunctionName;};
struct LLViewerInput{int globals=0;std::function<void()> global_hook;void handleGlobalBindsMouse(EMouseClickType,MASK,bool){++globals;if(global_hook)global_hook();}bool scanKey(const std::vector<LLKeyboardBinding>&,S32,KEY,MASK,bool,bool,bool,bool)const;}input;LLViewerInput& gViewerInput=input;
'''
scenarios=r'''
int main(){
 View hud;viewer.main.hud=&hud;morph.visible=false;
 // Native scaled viewport signal, raw-only resize, DPI-only change,
 // placeholder absolute origin and shared native mouse recenter.
 auto* vc=LLViewerCamera::getInstance();
 auto centre_is=[&](int x,int y,int rx,int ry){assert(viewer.mCurrentMousePoint==(LLCoordGL{x,y}));assert(viewer.mLastMousePoint==(LLCoordGL{x,y}));assert(viewer.window.pos==(LLCoordGL{rx,ry}));assert(viewer.dx==0&&viewer.dy==0);};
 viewer.updateWorldViewRect(true);assert(viewer.signals==0&&!gResizeScreenTexture);
 viewer.dx=2;viewer.dy=-7;viewer.moveCursorToCenter();centre_is(320,240,320,240);
 viewer.mDisplayScale={{2.f,1.5f}};LLUI::scale=viewer.mDisplayScale;
 viewer.updateWorldViewRect(true);assert(viewer.signals==1&&!gResizeScreenTexture&&vc->heights==0&&vc->aspects==0);
 assert(viewer.old_signal==(LLRect{0,480,640,0})&&viewer.new_signal==(LLRect{0,320,320,0}));
 viewer.moveCursorToCenter();centre_is(160,160,320,240);
 viewer.updateWorldViewRect(true);assert(viewer.signals==1);
 Placeholder ph{{31,137,132,22}};viewer.mWorldViewPlaceholder.value=&ph;
 viewer.updateWorldViewRect(false);
 assert(gResizeScreenTexture&&vc->heights==1&&vc->aspects==1&&viewer.signals==2);
 assert(viewer.mWorldViewRectRaw==(LLRect{62,206,264,33})&&viewer.mWorldViewRectScaled==(LLRect{31,137,132,22}));
 viewer.moveCursorToCenter();centre_is(81,79,162,119);
 // Existing MouseWarpMode policy: disabled and wrap-dependent.
 int warps=viewer.window.warps;gSavedSettings.warp=2;viewer.dx=5;viewer.moveCursorToCenter();assert(viewer.window.warps==warps&&viewer.dx==5);
 gSavedSettings.warp=0;viewer.moveCursorToCenter();assert(viewer.window.warps==warps);
 viewer.window.wrap=true;viewer.moveCursorToCenter();assert(viewer.window.warps==warps+1);centre_is(81,79,162,119);
 viewer.window.wrap=false;gSavedSettings.warp=1;viewer.mDisplayScale={{1.f,1.f}};LLUI::scale=viewer.mDisplayScale;
 viewer.updateWorldViewRect(true);assert(viewer.mWorldViewRectScaled==(LLRect{0,480,640,0}));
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
 // Changed origin, dimensions and display scale each discard current motion
 // once while retaining hidden Q capture. The next unchanged hover orbits.
 auto stale=[&]{int a=gAgentCamera.around,b=gAgentCamera.over,w=viewer.window.warps;viewer.dx=123;viewer.dy=-234;
   assert(look->handleHover(0,0,0)&&look->hasMouseCapture()&&viewer.window.hidden);
   assert(gAgentCamera.around==a&&gAgentCamera.over==b&&viewer.window.warps==w+1&&viewer.dx==0&&viewer.dy==0);
   viewer.dx=1;viewer.dy=1;assert(look->handleHover(0,0,0)&&gAgentCamera.around==a+1&&gAgentCamera.over==b+1);
 };
 viewer.mWorldViewRectScaled={17,501,657,21};stale();
 viewer.mWorldViewRectScaled={17,500,656,21};stale();
 viewer.mWorldViewRectRaw={34,750,1312,32};stale();
 viewer.mDisplayScale={{2.f,1.5f}};LLUI::scale=viewer.mDisplayScale;stale();
 viewer.mWorldViewRectScaled={0,480,640,0};viewer.mWorldViewRectRaw=viewer.mWorldViewRectScaled;
 viewer.mDisplayScale={{1.f,1.f}};LLUI::scale=viewer.mDisplayScale;stale();
 // Exact default parity and finite, bounded local-only setting reads across
 // native viewport sizes. Nonfinite/saved out-of-range values are not rewritten.
 struct Case {float raw,effective;};const float inf=std::numeric_limits<float>::infinity(),nan=std::numeric_limits<float>::quiet_NaN();
 const std::vector<Case> sensitivities{{.25f,.25f},{.5f,.5f},{1.f,1.f},{1.55f,1.55f},{3.f,3.f},{0.f,.25f},{-8.f,.25f},{300.f,3.f},{inf,1.f},{-inf,1.f},{nan,1.f}};
 int writes_before=gSavedSettings.writes;
 for(int width:{320,640,1920}){viewer.width=width;stale();
    for(auto c:sensitivities){gSavedSettings.sensitivity=c.raw;viewer.dx=16;viewer.dy=-8;
        assert(look->handleHover(0,0,0)&&look->hasMouseCapture());
        const float native=360.f*DEG_TO_RAD/width;
        assert(gAgentCamera.a==(-16.f*(native*c.effective))&&gAgentCamera.b==(8.f*(native*c.effective)));
        assert(std::isfinite(gAgentCamera.a)&&std::isfinite(gAgentCamera.b)&&gSavedSettings.writes==writes_before);
        assert(std::isnan(c.raw)?std::isnan(gSavedSettings.sensitivity):gSavedSettings.sensitivity==c.raw);
    }
 }
 const std::vector<Case> verticals{{.25f,.25f},{.5f,.5f},{1.f,1.f},{1.55f,1.55f},{2.f,2.f},{0.f,.25f},{-8.f,.25f},{300.f,2.f},{inf,1.f},{-inf,1.f},{nan,1.f}};
 for(int width:{320,640,1920}){viewer.width=width;stale();
    for(auto base:sensitivities)for(auto scale:verticals)for(bool invert:{false,true})for(int dy:{-8,8}){
        gSavedSettings.sensitivity=base.raw;gSavedSettings.vertical=scale.raw;gSavedSettings.invert_vertical=invert;
        viewer.dx=16;viewer.dy=dy;assert(look->handleHover(0,0,0)&&look->hasMouseCapture());
        const float native=360.f*DEG_TO_RAD/width,rad=native*base.effective;
        assert(gAgentCamera.a==(-16.f*rad)&&gAgentCamera.b==(float(invert?dy:-dy)*(rad*scale.effective)));
        assert(std::isfinite(gAgentCamera.a)&&std::isfinite(gAgentCamera.b)&&gSavedSettings.writes==writes_before);
        assert(std::isnan(scale.raw)?std::isnan(gSavedSettings.vertical):gSavedSettings.vertical==scale.raw);
        assert(gSavedSettings.invert_vertical==invert);
    }
 }
 const int around_before=gAgentCamera.around,over_before=gAgentCamera.over;
 viewer.dx=0;viewer.dy=0;assert(look->handleHover(0,0,0)&&gAgentCamera.around==around_before&&gAgentCamera.over==over_before);
 viewer.width=640;stale();gSavedSettings.sensitivity=3.f;gSavedSettings.vertical=2.f;gSavedSettings.invert_vertical=true;
 viewer.dx=std::numeric_limits<int>::min();viewer.dy=std::numeric_limits<int>::max();
 assert(look->handleHover(0,0,0)&&std::isfinite(gAgentCamera.a)&&std::isfinite(gAgentCamera.b));
 gSavedSettings.sensitivity=1.f;gSavedSettings.vertical=1.f;gSavedSettings.invert_vertical=false;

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
 start();viewer.showCursor();LLToolGameLook::validateActive(true);released();
 start();viewer.showCursor();int a_hidden=gAgentCamera.around,b_hidden=gAgentCamera.over,w_hidden=viewer.window.warps;
 viewer.dx=1;viewer.dy=1;assert(!look->handleHover(0,0,0));released();
 assert(gAgentCamera.around==a_hidden&&gAgentCamera.over==b_hidden&&viewer.window.warps==w_hidden);
 start();gFocusMgr.setMouseCapture(&other);released();assert(gFocusMgr.capture==&other&&!LLToolGameLook::cancel());gFocusMgr.setMouseCapture(nullptr);
 start();gFocusMgr.setMouseCapture(LLToolCamera::getInstance());assert(!look->hasMouseCapture()&&viewer.window.hidden);gFocusMgr.setMouseCapture(nullptr);viewer.showCursor();
 start();gAgentCamera.first=true;gFocusMgr.setMouseCapture(nullptr);assert(!look->hasMouseCapture()&&viewer.window.hidden);gAgentCamera.first=false;viewer.showCursor();
 start();assert(!look->handleAnyMouseClick(0,0,0,CLICK_RIGHT,true));released();
 start();assert(look->handleAnyMouseClick(0,0,0,CLICK_LEFT,true));released();assert(LLToolGameLook::consumeExitClick(CLICK_LEFT,false));
 // Native wheel continues Q; no hidden UI re-dispatch. Zero/disabled/animation
 // preserve capture and do not call the orbit-in branch.
 start();int native=gAgentCamera.wheelOrbitCalls, visible=viewer.wheel;
 assert(look->handleScrollWheel(0,0,0));assert(look->hasMouseCapture()&&gAgentCamera.wheelOrbitCalls==native);
 assert(look->handleScrollWheel(0,0,2));assert(look->hasMouseCapture()&&gAgentCamera.wheelOrbitCalls==native+1&&viewer.wheel==visible);
 assert(look->handleScrollWheel(0,0,-1));assert(look->hasMouseCapture()&&gAgentCamera.wheelOrbitCalls==native+2&&viewer.wheel==visible);
 gSavedSettings.disable_wheel=true;assert(look->handleScrollWheel(0,0,-1));assert(look->hasMouseCapture()&&gAgentCamera.wheelOrbitCalls==native+2);gSavedSettings.disable_wheel=false;
 gAgentCamera.mCameraAnimating=true;assert(look->handleScrollWheel(0,0,-1));assert(look->hasMouseCapture()&&gAgentCamera.wheelOrbitCalls==native+2);gAgentCamera.mCameraAnimating=false;
 // A real threshold crossing is attempted by exact native wheel/orbit code.
 gAgentCamera.mTargetCameraDistance=2.f;gSavedSettings.enable_mouselook=false;int transitions=gAgentCamera.acceptedTransitions;
 assert(look->handleScrollWheel(0,0,-1));assert(look->hasMouseCapture()&&gAgentCamera.acceptedTransitions==transitions);
 gSavedSettings.enable_mouselook=true;RlvActions::enabled=true;RlvActions::allow_mouselook=false;
 assert(look->handleScrollWheel(0,0,-1));assert(look->hasMouseCapture()&&gAgentCamera.acceptedTransitions==transitions);
 RlvActions::enabled=false;RlvActions::allow_mouselook=true;int shows=viewer.shows;
 assert(look->handleScrollWheel(0,0,-1));assert(!look->hasMouseCapture()&&gAgentCamera.first&&viewer.window.hidden&&viewer.shows==shows+1&&gAgentCamera.acceptedTransitions==transitions+1&&viewer.wheel==visible);
 gAgentCamera.first=false;gAgentCamera.third=true;gAgentCamera.mCameraMode=CAMERA_MODE_THIRD_PERSON;gAgentCamera.mTargetCameraDistance=10.f;viewer.showCursor();
 // Modifier/HUD selection use only the ordinary visible dispatch; no native
 // camera offset writes or HUD zoom are made as hidden world operations.
 for(MASK modifier:{MASK_SHIFT,MASK_CONTROL}){start();keyboard.mask=modifier;native=gAgentCamera.wheelOrbitCalls;visible=viewer.wheel;
    assert(look->handleScrollWheel(0,0,2));released();assert(viewer.wheel==visible+2&&gAgentCamera.wheelOrbitCalls==native&&gSavedSettings.writes==0);keyboard.mask=MASK_NONE;}
 start();selection.count=1;selection.type=SELECT_TYPE_HUD;visible=viewer.wheel;
 assert(look->handleScrollWheel(0,0,-1));released();assert(viewer.wheel==visible-1&&gAgentCamera.hudZoom==0);selection.count=0;selection.type=0;
 start();gFocusMgr.setMouseCapture(&other);native=gAgentCamera.wheelOrbitCalls;visible=viewer.wheel;
 assert(look->handleScrollWheel(0,0,1));assert(gFocusMgr.capture==&other&&gAgentCamera.wheelOrbitCalls==native&&viewer.wheel==visible);gFocusMgr.setMouseCapture(nullptr);
 start();gDisconnected=true;assert(look->handleScrollWheel(0,0,1));released();assert(gAgentCamera.wheelOrbitCalls==native&&viewer.wheel==visible);gDisconnected=false;
 start();gKeyboard=nullptr;assert(look->handleScrollWheel(0,0,1));released();assert(gAgentCamera.wheelOrbitCalls==native&&viewer.wheel==visible);gKeyboard=&keyboard;
 start();viewer.showCursor();assert(look->handleScrollWheel(0,0,1));released();assert(gAgentCamera.wheelOrbitCalls==native&&viewer.wheel==visible);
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
    cpp=Path(d)/'look.cpp';exe=Path(d)/'look';cpp.write_text(fixture+class_decl+actual+native_scale+native_update+native_center+native_screen+native_wheel+native_orbit+transition+action+scan+dispatch+scenarios)
    subprocess.run(['c++','-std=c++20','-Wall','-Wextra','-Werror',str(cpp),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
