#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Compile the exact World tool callback with synthetic visibility and tool recorder."""
from pathlib import Path
import subprocess
import tempfile
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]
VIEW = ROOT / 'indra/newview'
source = (VIEW / 'llviewerwindow.cpp').read_text()
xml = ET.parse(VIEW / 'skins/default/xui/en/panel_forme_inworld_hud.xml').getroot()
page = xml.find(".//panel[@name='forme_hud_page_actions']")
assert page is not None and page.get('visible') == 'false'
for name, action in [('forme_hud_move_tool', 'movement'), ('forme_hud_camera_tool', 'camera')]:
    button = page.find(f"./button[@name='{name}']")
    assert button.find(f"button.commit_callback[@function='ForMe.WorldTool'][@parameter='{action}']") is not None
    assert int(button.get('top')) + int(button.get('height')) <= int(page.get('height'))
    assert int(button.get('left')) + int(button.get('width')) <= int(page.get('width'))
assert '"ForMe.WorldTool", openForMeWorldTool);' in source
registration = (VIEW / 'llviewerfloaterreg.cpp').read_text()
assert 'LLFloaterReg::add("moveview", "floater_moveview.xml", (LLFloaterBuildFunc)&LLFloaterReg::build<LLFloaterMove>);' in registration
assert 'LLFloaterReg::add("camera", "floater_camera.xml", (LLFloaterBuildFunc)&LLFloaterReg::build<LLFloaterCamera>);' in registration
start = source.index('static void openForMeWorldTool(')
end = source.index('static void updateForMeHomeStatus(', start)
actual = source[start:end]
layout_start = source.index('else if (page->getName() == "forme_hud_page_actions")')
layout_end = source.index('else if (page->getName() == "forme_hud_page_emotes")', layout_start)
actual_layout = source[layout_start:layout_end]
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
    bool isInVisibleChain()const{return visible&&(!parent||parent->isInVisibleChain());}
    bool isInEnabledChain()const{return enabled&&(!parent||parent->isInEnabledChain());}
};
struct LLUICtrl : LLView {MainPanel* root=nullptr; template<class T>T* getParentByType()const{return root;}};
struct LLPanel : LLView {
    std::map<string,LLPanel*> panels; std::map<string,LLView*> controls;
    template<class T> T* findChild(const char* name,bool){auto i=panels.find(name);return i==panels.end()?nullptr:i->second;}
    LLView* findChildView(const char* name,bool){auto i=controls.find(name);return i==controls.end()?nullptr:i->second;}
    string getName()const{return "forme_hud_page_actions";}
};
struct MainPanel : LLPanel {};
enum{STATE_STARTED=2}; bool gDisconnected=false;
struct LLStartUp {static inline int state=STATE_STARTED;static int getStartupState(){return state;}};
struct LLFloaterReg {static inline std::vector<string> opened; static void showInstance(const char* key){opened.emplace_back(key);}};
'''
scenarios = r'''
int main(){
 MainPanel root; LLPanel hud,drawer,page; LLUICtrl move,camera,other;
 hud.parent=&root; drawer.parent=&hud; page.parent=&drawer;
 move.parent=camera.parent=other.parent=&page; move.root=camera.root=other.root=&root;
 root.panels["forme_inworld_hud"]=&hud; hud.panels["forme_hud_action_panel"]=&drawer;
 drawer.panels["forme_hud_page_actions"]=&page;
 page.controls["forme_hud_move_tool"]=&move; page.controls["forme_hud_camera_tool"]=&camera;
 auto denied=[&](LLUICtrl* c,const char* key){auto n=LLFloaterReg::opened.size();openForMeWorldTool(c,LLSD{key});assert(LLFloaterReg::opened.size()==n);};
 denied(nullptr,"movement"); denied(&other,"movement"); denied(&move,"camera"); denied(&camera,"movement"); denied(&move,"snapshot");
 for(auto* v:std::vector<LLView*>{&root,&hud,&drawer,&page,&move}){
    v->visible=false; denied(&move,"movement"); v->visible=true;
    v->enabled=false; denied(&move,"movement"); v->enabled=true;
 }
 gDisconnected=true; denied(&move,"movement"); gDisconnected=false;
 LLStartUp::state=1; denied(&camera,"camera"); LLStartUp::state=STATE_STARTED;
 move.root=nullptr; denied(&move,"movement"); move.root=&root;
 drawer.panels.clear(); denied(&move,"movement"); drawer.panels["forme_hud_page_actions"]=&page;
 openForMeWorldTool(&move,LLSD{"movement"});openForMeWorldTool(&camera,LLSD{"camera"});
 assert((LLFloaterReg::opened==std::vector<string>{"moveview","camera"}));
 // Actual layout fragment: 236..500 corresponds to existing World 320..584+ viewport width.
 for(S32 pageWidth=236;pageWidth<=500;++pageWidth){
    LLPanel* page=&drawer; std::map<string,std::pair<int,int>> placed;
    auto place=[&](LLView*,const char* n,int x,int w){placed[n]={x,w};};
    if(false){}
'''
scenarios_end = r'''
    auto first=placed.at("forme_hud_move_tool"), second=placed.at("forme_hud_camera_tool");
    assert(first.first==0&&first.second>0&&second.first-first.second==8&&second.second>0&&second.first+second.second==pageWidth);
 }
 std::cout<<"World action tools: native tool routes, hidden/disabled/disconnected guards, 265 layout widths passed\n";
}
'''
with tempfile.TemporaryDirectory() as d:
    cpp=Path(d)/'tool.cpp';exe=Path(d)/'tool'
    cpp.write_text(fixture+actual+scenarios+actual_layout+scenarios_end)
    subprocess.run(['c++','-std=c++20','-Wall','-Wextra','-Werror',str(cpp),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
