#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Compile exact gesture manager callback with synthetic HUD/native route recorders."""
from pathlib import Path
import subprocess
import tempfile
import xml.etree.ElementTree as ET
ROOT=Path(__file__).resolve().parents[2]
VIEW=ROOT/'indra/newview'
source=(VIEW/'llviewerwindow.cpp').read_text()
xml=ET.parse(VIEW/'skins/default/xui/en/panel_forme_inworld_hud.xml').getroot()
page=xml.find(".//panel[@name='forme_hud_page_emotes']")
assert page is not None and page.get('visible')=='false'
manager=page.find("./button[@name='forme_hud_gesture_manager']")
title=page.find("./text[@name='forme_hud_page_title']")
listing=page.find("./scroll_list[@name='forme_hud_gesture_list']")
assert manager.find("button.commit_callback[@function='ForMe.GestureManager'][@parameter='manager']") is not None
assert int(title.get('top'))+int(title.get('height'))<=int(manager.get('top'))
assert int(manager.get('top'))+int(manager.get('height'))<=int(listing.get('top'))
assert int(manager.get('left'))+int(manager.get('width'))<=int(page.get('width'))
for name,action in [('forme_hud_gesture_play','toggle'),('forme_hud_gesture_refresh','refresh')]:
    b=page.find(f"./button[@name='{name}']")
    assert b.find(f"button.commit_callback[@function='ForMe.GestureAction'][@parameter='{action}']") is not None
    assert int(b.get('top'))+int(b.get('height'))<=int(page.get('height'))
    assert int(b.get('left'))+int(b.get('width'))<=int(page.get('width'))
start=source.index('[](LLUICtrl* ctrl, const LLSD& param)',source.index('"ForMe.GestureManager",'))
end=source.index('\n        });',start)+len('\n        }')
actual='auto openForMeGestureManager = '+source[start:end]+';\n'
layout_start=source.index('else if (page->getName() == "forme_hud_page_emotes")')
layout_end=source.index('\n            }',layout_start)+len('\n            }')
actual_layout=source[layout_start:layout_end]
for forbidden in ('gInventory','LLGestureMgr','playGesture','activateGesture','fetch'):
    assert forbidden not in actual
fixture = r'''
#include <cassert>
#include <iostream>
#include <map>
#include <string>
#include <vector>
using S32=int;
using std::string;
struct LLSD {string value; string asString()const{return value;}};
struct LLPanel;
struct MainPanel;
struct LLView {
    LLView* parent=nullptr; bool visible=true,enabled=true;
    void setVisible(bool b){visible=b;}
    bool isInVisibleChain()const{return visible&&(!parent||parent->isInVisibleChain());}
    bool isInEnabledChain()const{return enabled&&(!parent||parent->isInEnabledChain());}
};
struct LLUICtrl : LLView {MainPanel* root=nullptr; template<class T>T* getParentByType()const{return root;}};
struct LLPanel : LLView {
    std::map<string,LLPanel*> panels; std::map<string,LLView*> controls;
    template<class T> T* findChild(const char* name,bool){auto i=panels.find(name);return i==panels.end()?nullptr:i->second;}
    LLView* findChildView(const char* name,bool){auto i=controls.find(name);return i==controls.end()?nullptr:i->second;}
    struct Rect { int getWidth()const{return 1024;} int getHeight()const{return 768;} };
    Rect getRect()const{return {};}
    string getName()const{return "forme_hud_page_emotes";}
};
struct MainPanel : LLPanel {};
enum{STATE_STARTED=2}; bool gDisconnected=false;
struct LLStartUp {static inline int state=STATE_STARTED;static int getStartupState(){return state;}};
bool avatarValid=true; bool isAgentAvatarValid(){return avatarValid;}
enum{RLV_BHVR_SHOWINV}; struct RlvActions { static inline bool hideInv=false,playAllowed=true; static bool hasBehaviour(int b){assert(b==RLV_BHVR_SHOWINV);return hideInv;} static bool canPlayGestures(){return playAllowed;} };
struct LLFloaterReg { static inline std::vector<string> opened; static inline bool allowed=true; static void showInstance(const char* key,const LLSD& value,bool focus){assert(value.value.empty()&&focus); if(allowed)opened.emplace_back(key);} };
'''
scenarios = r'''
int main(){
 MainPanel root; LLPanel hud,drawer,page; LLUICtrl manager,other;
 hud.parent=&root; drawer.parent=&hud; page.parent=&drawer;
 manager.parent=other.parent=&page; manager.root=other.root=&root;
 root.panels["forme_inworld_hud"]=&hud; hud.panels["forme_hud_action_panel"]=&drawer;
 drawer.panels["forme_hud_page_emotes"]=&page; page.controls["forme_hud_gesture_manager"]=&manager;
 auto denied=[&](LLUICtrl* c,const char* key){auto n=LLFloaterReg::opened.size();openForMeGestureManager(c,LLSD{key});assert(LLFloaterReg::opened.size()==n);};
 denied(nullptr,"manager"); denied(&other,"manager"); denied(&manager,"toggle"); denied(&manager,"refresh"); denied(&manager,"");
 for(auto* v:std::vector<LLView*>{&root,&hud,&drawer,&page,&manager}){
    v->visible=false; denied(&manager,"manager"); v->visible=true;
    v->enabled=false; denied(&manager,"manager"); v->enabled=true;
 }
 gDisconnected=true; denied(&manager,"manager"); gDisconnected=false;
 LLStartUp::state=1; denied(&manager,"manager"); LLStartUp::state=STATE_STARTED;
 avatarValid=false; denied(&manager,"manager"); avatarValid=true;
 manager.root=nullptr;denied(&manager,"manager");manager.root=&root;
 drawer.panels.clear();denied(&manager,"manager");drawer.panels["forme_hud_page_emotes"]=&page;
 RlvActions::hideInv=true; denied(&manager,"manager"); RlvActions::hideInv=false;
 RlvActions::playAllowed=false; denied(&manager,"manager"); RlvActions::playAllowed=true;
 LLFloaterReg::allowed=false;denied(&manager,"manager");LLFloaterReg::allowed=true;
 openForMeGestureManager(&manager,LLSD{"manager"}); assert((LLFloaterReg::opened==std::vector<string>{"gestures"}));assert(drawer.visible);
 for(S32 pageWidth=236;pageWidth<=500;++pageWidth){
    LLPanel* page=&drawer;std::map<string,std::pair<int,int>> placed;
    auto place=[&](LLView*,const char* n,int x,int w){placed[n]={x,w};};
    if(false){}
'''
scenarios_end = r'''
    auto m=placed.at("forme_hud_gesture_manager"),list=placed.at("forme_hud_gesture_list"),play=placed.at("forme_hud_gesture_play"),refresh=placed.at("forme_hud_gesture_refresh");
    assert(m.first==0&&m.second==pageWidth&&list.first==0&&list.second>0&&play.first==list.second+8&&play.first+play.second==pageWidth&&refresh==play);
 }
 std::cout<<"Gesture manager native route and 265 widths PASS\n";
}
'''
with tempfile.TemporaryDirectory() as d:
    cpp=Path(d)/'tool.cpp';exe=Path(d)/'tool'
    cpp.write_text(fixture+actual+scenarios+actual_layout+scenarios_end)
    subprocess.run(['c++','-std=c++20','-Wall','-Wextra','-Werror',str(cpp),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
