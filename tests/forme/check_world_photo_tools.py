#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Compile exact photo tool callback using synthetic controls/native route recorders."""
from pathlib import Path
import subprocess
import tempfile
import xml.etree.ElementTree as ET
ROOT=Path(__file__).resolve().parents[2]
VIEW=ROOT/'indra/newview'
source=(VIEW/'llviewerwindow.cpp').read_text()
xml=ET.parse(VIEW/'skins/default/xui/en/panel_forme_inworld_hud.xml').getroot()
page=xml.find(".//panel[@name='forme_hud_page_photo']")
assert page is not None and page.get('visible')=='false'
for name,action in [('forme_hud_photo_snapshot','snapshot'),('forme_hud_photo_lighting','lighting')]:
    b=page.find(f"./button[@name='{name}']")
    assert b.find(f"button.commit_callback[@function='ForMe.PhotoTool'][@parameter='{action}']") is not None
    assert int(b.get('top'))+int(b.get('height'))<=int(page.get('height'))
    assert int(b.get('left'))+int(b.get('width'))<=int(page.get('width'))
assert '"ForMe.PhotoTool", openForMePhotoTool);' in source
assert 'if (action == "photo") LLFloaterReg::showInstance("snapshot");' not in source
start=source.index('static void openForMePhotoTool(')
end=source.index('static void updateForMeHomeStatus(',start)
actual=source[start:end]
layout_start=source.index('else if (page->getName() == "forme_hud_page_photo")')
layout_end=source.index('\n            }',layout_start)+len('\n            }')
actual_layout=source[layout_start:layout_end]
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
    string getName()const{return "forme_hud_page_photo";}
};
struct MainPanel : LLPanel {};
enum{STATE_STARTED=2}; bool gDisconnected=false;
struct LLStartUp {static inline int state=STATE_STARTED;static int getStartupState(){return state;}};
bool avatarValid=true; bool isAgentAvatarValid(){return avatarValid;}
int layouts=0;void layoutWorldPanels(LLPanel*,int,int){++layouts;}
struct RlvActions { static inline bool allowed=true; static bool canChangeEnvironment(){return allowed;} };
struct LLFloaterReg {static inline std::vector<string> opened; static void showInstance(const char* key){opened.emplace_back(key);}};
'''
scenarios = r'''
int main(){
 MainPanel root; LLPanel hud,drawer,page; LLUICtrl snapshot,lighting,other;
 hud.parent=&root; drawer.parent=&hud; page.parent=&drawer;
 snapshot.parent=lighting.parent=other.parent=&page; snapshot.root=lighting.root=other.root=&root;
 root.panels["forme_inworld_hud"]=&hud; hud.panels["forme_hud_action_panel"]=&drawer;
 drawer.panels["forme_hud_page_photo"]=&page;
 page.controls["forme_hud_photo_snapshot"]=&snapshot; page.controls["forme_hud_photo_lighting"]=&lighting;
 auto denied=[&](LLUICtrl* c,const char* key){auto n=LLFloaterReg::opened.size();openForMePhotoTool(c,LLSD{key});assert(LLFloaterReg::opened.size()==n);};
 denied(nullptr,"snapshot"); denied(&other,"snapshot"); denied(&snapshot,"lighting"); denied(&lighting,"snapshot"); denied(&lighting,"unknown");
 for(auto* v:std::vector<LLView*>{&root,&hud,&drawer,&page,&snapshot}){
    v->visible=false; denied(&snapshot,"snapshot"); v->visible=true;
    v->enabled=false; denied(&snapshot,"snapshot"); v->enabled=true;
 }
 gDisconnected=true; denied(&lighting,"lighting"); gDisconnected=false;
 LLStartUp::state=1; denied(&lighting,"lighting"); LLStartUp::state=STATE_STARTED;
 avatarValid=false; denied(&lighting,"lighting"); avatarValid=true;
 snapshot.root=nullptr;denied(&snapshot,"snapshot");snapshot.root=&root;
 drawer.panels.clear();denied(&snapshot,"snapshot");drawer.panels["forme_hud_page_photo"]=&page;
 RlvActions::allowed=false;denied(&lighting,"lighting");
 openForMePhotoTool(&snapshot,LLSD{"snapshot"});assert(!drawer.visible&&layouts==1);
 assert((LLFloaterReg::opened==std::vector<string>{"snapshot"}));
 drawer.visible=true;RlvActions::allowed=true;
 openForMePhotoTool(&lighting,LLSD{"lighting"});assert(drawer.visible&&layouts==1);
 assert((LLFloaterReg::opened==std::vector<string>{"snapshot","env_adjust_snapshot"}));
 for(S32 pageWidth=236;pageWidth<=500;++pageWidth){
    LLPanel* page=&drawer;std::map<string,std::pair<int,int>> placed;
    auto place=[&](LLView*,const char* n,int x,int w){placed[n]={x,w};};
    if(false){}
'''
scenarios_end = r'''
    auto a=placed.at("forme_hud_photo_snapshot"),b=placed.at("forme_hud_photo_lighting");
    assert(a.first==0&&a.second>0&&b.first-a.second==8&&b.second>0&&b.first+b.second==pageWidth);
 }
 std::cout<<"Photo studio native tools, RLV gate and 265 layout widths PASS\n";
}
'''
with tempfile.TemporaryDirectory() as d:
    cpp=Path(d)/'tool.cpp';exe=Path(d)/'tool'
    cpp.write_text(fixture+actual+scenarios+actual_layout+scenarios_end)
    subprocess.run(['c++','-std=c++20','-Wall','-Wextra','-Werror',str(cpp),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
