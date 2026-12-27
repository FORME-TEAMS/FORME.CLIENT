#!/usr/bin/env python3
# Copyright (C) 2026 ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Compile and exercise the approved snapshot-only photo tool route."""
from pathlib import Path
import subprocess
import tempfile
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]
VIEW = ROOT / 'indra/newview'
source = (VIEW / 'llviewerwindow.cpp').read_text()
xml = ET.parse(VIEW / 'skins/default/xui/en/panel_forme_inworld_hud.xml').getroot()
page = xml.find(".//panel[@name='forme_hud_page_photo']")
assert page is not None and page.get('visible') == 'false'
snapshot = page.find("./button[@name='forme_hud_photo_snapshot']")
assert snapshot is not None
assert snapshot.find("button.commit_callback[@function='ForMe.PhotoTool'][@parameter='snapshot']") is not None
assert int(snapshot.get('top')) + int(snapshot.get('height')) <= int(page.get('height'))
assert int(snapshot.get('left')) + int(snapshot.get('width')) <= int(page.get('width'))
# Manual environment/lighting adjustment is intentionally not exposed.
assert page.find("./button[@name='forme_hud_photo_lighting']") is None
assert '"ForMe.PhotoTool", openForMePhotoTool);' in source
assert 'LLFloaterReg::showInstance("env_adjust_snapshot")' not in source
start = source.index('static void openForMePhotoTool(')
end = source.index('void MainPanel::draw()', start)
actual = source[start:end]
layout_start = source.index('else if (page->getName() == "forme_hud_page_photo")')
layout_end = source.index('\n            }', layout_start) + len('\n            }')
actual_layout = source[layout_start:layout_end]

fixture = r'''
#include <cassert>
#include <iostream>
#include <map>
#include <string>
#include <vector>
using S32=int;
using std::string;
struct LLSD { string value; string asString() const { return value; } };
struct LLPanel;
struct MainPanel;
struct LLView {
    LLView* parent=nullptr;
    bool visible=true, enabled=true;
    void setVisible(bool value) { visible=value; }
    bool isInVisibleChain() const { return visible && (!parent || parent->isInVisibleChain()); }
    bool isInEnabledChain() const { return enabled && (!parent || parent->isInEnabledChain()); }
};
struct LLUICtrl : LLView {
    MainPanel* root=nullptr;
    template<class T> T* getParentByType() const { return root; }
};
struct LLPanel : LLView {
    std::map<string,LLPanel*> panels;
    std::map<string,LLView*> controls;
    template<class T> T* findChild(const char* name,bool) {
        auto i=panels.find(name); return i==panels.end()?nullptr:i->second;
    }
    LLView* findChildView(const char* name,bool) {
        auto i=controls.find(name); return i==controls.end()?nullptr:i->second;
    }
    struct Rect { int getWidth() const { return 1024; } int getHeight() const { return 768; } };
    Rect getRect() const { return {}; }
    string getName() const { return "forme_hud_page_photo"; }
};
struct MainPanel : LLPanel {};
enum { STATE_STARTED=2 };
bool gDisconnected=false;
struct LLStartUp { static inline int state=STATE_STARTED; static int getStartupState(){return state;} };
bool avatarValid=true;
bool isAgentAvatarValid(){return avatarValid;}
int layouts=0;
void layoutWorldPanels(LLPanel*,int,int){++layouts;}
struct LLFloaterReg {
    static inline std::vector<string> opened;
    static void showInstance(const char* key){opened.emplace_back(key);}
};
'''
scenarios = r'''
int main(){
 MainPanel root; LLPanel hud,drawer,photoPage; LLUICtrl snapshot,other;
 hud.parent=&root; drawer.parent=&hud; photoPage.parent=&drawer;
 snapshot.parent=other.parent=&photoPage; snapshot.root=other.root=&root;
 root.panels["forme_inworld_hud"]=&hud;
 hud.panels["forme_hud_action_panel"]=&drawer;
 drawer.panels["forme_hud_page_photo"]=&photoPage;
 photoPage.controls["forme_hud_photo_snapshot"]=&snapshot;
 auto denied=[&](LLUICtrl* control,const char* action){
     const auto count=LLFloaterReg::opened.size();
     openForMePhotoTool(control,LLSD{action});
     assert(LLFloaterReg::opened.size()==count);
 };
 denied(nullptr,"snapshot");
 denied(&other,"snapshot");
 denied(&snapshot,"lighting");
 for(LLView* view:std::vector<LLView*>{&root,&hud,&drawer,&photoPage,&snapshot}){
     view->visible=false; denied(&snapshot,"snapshot"); view->visible=true;
     view->enabled=false; denied(&snapshot,"snapshot"); view->enabled=true;
 }
 gDisconnected=true; denied(&snapshot,"snapshot"); gDisconnected=false;
 LLStartUp::state=1; denied(&snapshot,"snapshot"); LLStartUp::state=STATE_STARTED;
 avatarValid=false; denied(&snapshot,"snapshot"); avatarValid=true;
 snapshot.root=nullptr; denied(&snapshot,"snapshot"); snapshot.root=&root;
 drawer.panels.clear(); denied(&snapshot,"snapshot"); drawer.panels["forme_hud_page_photo"]=&photoPage;
 openForMePhotoTool(&snapshot,LLSD{"snapshot"});
 assert(!drawer.visible && layouts==1);
 assert((LLFloaterReg::opened==std::vector<string>{"snapshot"}));
 for(S32 pageWidth=236;pageWidth<=500;++pageWidth){
     LLPanel* page=&drawer;
     std::map<string,std::pair<int,int>> placed;
     auto place=[&](LLView*,const char* name,int x,int width){placed[name]={x,width};};
     if(false){}
'''
scenarios_end = r'''
     const auto bounds=placed.at("forme_hud_photo_snapshot");
     assert(bounds.first==0 && bounds.second==pageWidth);
 }
 std::cout<<"Photo snapshot route guards and 265 responsive widths PASS\n";
}
'''
with tempfile.TemporaryDirectory() as directory:
    cpp = Path(directory) / 'photo_tool_test.cpp'
    exe = Path(directory) / 'photo_tool_test'
    cpp.write_text(fixture + actual + scenarios + actual_layout + scenarios_end)
    subprocess.run(['c++','-std=c++20','-Wall','-Wextra','-Werror',str(cpp),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
