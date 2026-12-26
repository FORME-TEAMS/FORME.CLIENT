#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Verify native perspective control defaults and compile actual input dispatch with fake state."""
from pathlib import Path
import subprocess
import tempfile
import xml.etree.ElementTree as ET

ROOT=Path(__file__).resolve().parents[2]; VIEW=ROOT/'indra/newview'
source=(VIEW/'llviewerinput.cpp').read_text(); menu=(VIEW/'llviewermenu.cpp').read_text()
keys=ET.parse(VIEW/'app_settings/key_bindings.xml').getroot()
for mode in ('first_person','third_person','sitting','edit_avatar'):
    bindings=keys.find(mode).findall('binding')
    found=[b for b in bindings if b.get('command')=='toggle_camera_view']
    assert len(found)==(1 if mode in ('first_person','third_person') else 0)
    if found:
        assert found[0].get('key')=='V' and found[0].get('mask')=='NONE'
        assert len([b for b in bindings if b.get('key')=='V' and b.get('mask')=='NONE'])==1
    assert all(any(b.get('key')==k and b.get('mask')=='NONE' for b in bindings) for k in 'WASD')
for locale in ('en','ru'):
    row=ET.parse(VIEW/f'skins/default/xui/{locale}/control_table_contents_movement.xml').find("rows[@name='toggle_camera_view']")
    assert row is not None and row.find('columns').get('tool_tip')
assert 'REGISTER_KEYBOARD_ACTION("toggle_camera_view", toggle_camera_view);' in source
assert 'REGISTER_KEYBOARD_GLOBAL_ACTION("toggle_camera_view"' not in source
assert 'if (mKeyHandledByUI[key])' in source
assert 'toggle_mouselook();' in menu[menu.index('class LLViewMouselook'):menu.index('class LLViewDefaultUISize')]
assert 'return can_toggle_mouselook();' in menu[menu.index('class LLViewEnableMouselook'):menu.index('class LLToolsEnableToolNotPie')]
menu_xml=ET.parse(VIEW/'skins/default/xui/en/menu_viewer.xml')
assert menu_xml.find(".//*[@name='Mouselook']").get('shortcut')=='M'
conflicts=(VIEW/'llkeyconflict.cpp').read_text()
assert 'if (load_mode == MODE_EDIT_AVATAR || load_mode == MODE_SITTING)\n        registerTemporaryControl("toggle_camera_view");' in conflicts
assert 'LL_PATH_USER_SETTINGS, filename_default' in conflicts and 'LL_PATH_APP_SETTINGS, filename_default' in conflicts
actual=source[source.index('static bool toggle_camera_view('):source.index('static bool toggle_game_look(')]
native=menu[menu.index('bool can_toggle_mouselook()'):menu.index('class LLViewMouselook')]
scan=source[source.index('bool LLViewerInput::scanKey(const std::vector<LLKeyboardBinding>'):source.index('// Called from scanKeyboard.')]
fixture=r'''
#include <cassert>
#include <functional>
#include <iostream>
#include <string>
#include <vector>
using S32=int; using F32=float; using KEY=int; using MASK=int;
enum EKeystate{KEYSTATE_DOWN,KEYSTATE_UP,KEYSTATE_LEVEL};
enum{CAMERA_MODE_CUSTOMIZE_AVATAR=3,STATE_STARTED=2,MODE_FIRST_PERSON=0,MODE_THIRD_PERSON=1,MODE_EDIT_AVATAR=2,MODE_SITTING=3,VX=0,VY=1,VZ=2};
struct LLVector3{float mV[3];};
struct {bool freeze=false; LLVector3 values{{1.0f,2.0f,1.0f}};float angle=0.5f;
 bool getBOOL(const char*){return freeze;} LLVector3 getVector3(const char*){return values;}
 float getF32(const char*){return angle;} void setVector3(const char*,LLVector3 v){values=v;} void setF32(const char*,float v){angle=v;}
} gSavedSettings;
struct {bool first=false; int mode=0,enter=0,leave=0; bool cameraMouselook()const{return first;}
 int getCameraMode()const{return mode;} void changeCameraToMouselook(){first=true;++enter;} void changeCameraToDefault(){first=false;++leave;}}
gAgentCamera;
bool gDisconnected=false;
struct LLStartUp{static inline int state=STATE_STARTED;static int getStartupState(){return state;}};
struct LLAgent{enum{TELEPORT_NONE=0,TELEPORT_LOCAL=1};int teleport=0;bool init=true;bool isInitialized(){return init;}int getTeleportState(){return teleport;}}gAgent;
struct {bool focused=false;void* getKeyboardFocus(){return focused?this:nullptr;}}gFocusMgr;
struct LLToolGameLook {static bool cancel(){return false;} static bool toggle(){return false;}};
struct LLKeyboardBinding{KEY mKey; MASK mMask; std::function<bool(EKeystate)> mFunction;std::string mFunctionName;};
struct LLViewerInput{int mode=MODE_THIRD_PERSON;int getMode(){return mode;}bool scanKey(const std::vector<LLKeyboardBinding>&,S32,KEY,MASK,bool,bool,bool,bool)const;}gViewerInput;
'''
scenarios=r'''
int main(){
 auto denied=[&](EKeystate s){int n=gAgentCamera.enter+gAgentCamera.leave;assert(!toggle_camera_view(s));assert(n==gAgentCamera.enter+gAgentCamera.leave);};
 denied(KEYSTATE_UP);denied(KEYSTATE_LEVEL);
 gDisconnected=true;denied(KEYSTATE_DOWN);gDisconnected=false;
 LLStartUp::state=0;denied(KEYSTATE_DOWN);LLStartUp::state=STATE_STARTED;
 gAgent.init=false;denied(KEYSTATE_DOWN);gAgent.init=true;
 gFocusMgr.focused=true;denied(KEYSTATE_DOWN);gFocusMgr.focused=false;
 gSavedSettings.freeze=true;denied(KEYSTATE_DOWN);gSavedSettings.freeze=false;
 gAgentCamera.mode=CAMERA_MODE_CUSTOMIZE_AVATAR;denied(KEYSTATE_DOWN);gAgentCamera.mode=0;
 gViewerInput.mode=MODE_EDIT_AVATAR;denied(KEYSTATE_DOWN);gViewerInput.mode=MODE_SITTING;denied(KEYSTATE_DOWN);
 gViewerInput.mode=MODE_THIRD_PERSON;gAgent.teleport=2;denied(KEYSTATE_DOWN);gAgent.teleport=0;
 std::vector<LLKeyboardBinding> b{{'V',0,toggle_camera_view,"toggle_camera_view"}};
 auto key=[&](int mask,bool down,bool up,bool level,bool repeat){return gViewerInput.scanKey(b,b.size(),'V',mask,down,up,level,repeat);};
 assert(!key(1,true,false,false,false));assert(!key(2,true,false,false,false));assert(!key(4,true,false,false,false));
 assert(key(0,true,false,false,false));assert(gAgentCamera.first&&gAgentCamera.enter==1);
 key(0,true,false,true,true);key(0,false,false,true,false);key(0,false,true,false,false);assert(gAgentCamera.enter==1&&gAgentCamera.leave==0);
 gViewerInput.mode=MODE_FIRST_PERSON;assert(key(0,true,false,false,false));assert(!gAgentCamera.first&&gAgentCamera.leave==1);
 assert(gSavedSettings.angle==1.0f&&gSavedSettings.values.mV[VY]==0.5f&&gSavedSettings.values.mV[VZ]==0.0f);
 b[0].mMask=2;assert(!key(0,true,false,false,false));assert(!key(3,true,false,false,false));assert(key(2,true,false,false,false));
 assert(gAgentCamera.enter==2);
 int custom=0;b={{'V',0,[&](EKeystate){++custom;return true;},"custom_action"}};
 assert(key(4,true,false,false,false)&&custom==1); // existing subset semantics unchanged for other commands
 std::cout<<"Camera control map: V edge, focus, modes, exact modifiers, FOV restoration and custom binding passed\n";
}
'''
with tempfile.TemporaryDirectory() as d:
    cpp=Path(d)/'camera.cpp';exe=Path(d)/'camera';cpp.write_text(fixture+native+actual+scan+scenarios)
    subprocess.run(['c++','-std=c++20','-Wall','-Wextra','-Werror',str(cpp),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
