#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Test actual Home places callback with a synthetic native floater recorder."""
from pathlib import Path
import tempfile
import subprocess
import xml.etree.ElementTree as ET
ROOT=Path(__file__).resolve().parents[2]
VIEW=ROOT/'indra/newview'
src=(VIEW/'llviewerwindow.cpp').read_text()
xml=ET.parse(VIEW/'skins/default/xui/en/panel_forme_home_page.xml').getroot()
card=xml.find(".//panel[@name='workspace_home_shortcuts']")
places=card.find("./button[@name='workspace_home_shortcut_places']")
settings=card.find("./button[@name='workspace_home_shortcut_settings']")
assert places.find("button.commit_callback[@function='ForMe.HomePlaces']") is not None
assert settings.get("top")==places.get("top") and settings.get("height")==places.get("height")
assert int(settings.get("left"))+int(settings.get("width"))<int(places.get("left"))
assert 'place(shortcuts, "workspace_home_shortcut_places", lower_height,' in src
assert 'workspace_home_shortcuts_note' not in src
start=src.index('[](LLUICtrl* ctrl, const LLSD&)',src.index('"ForMe.HomePlaces",'))
end=src.index('        });',start)
actual=src[start:end+9]
fixture=r"""
#include <cassert>
#include <iostream>
#include <map>
#include <string>
#include <vector>
using std::string;
struct LLSD {std::map<string,string> values;string& operator[](const string& key){return values[key];}};
struct LLPanel;struct MainPanel;
struct LLView {
 LLView* parent=nullptr;bool visible=true,enabled=true;
 bool isInVisibleChain()const{return visible&&(!parent||parent->isInVisibleChain());}
 bool isInEnabledChain()const{return enabled&&(!parent||parent->isInEnabledChain());}
};
struct LLUICtrl:LLView{MainPanel* root=nullptr;template<class T>T* getParentByType()const{return root;}};
struct LLPanel:LLView{
 std::map<string,LLPanel*> panels;std::map<string,LLView*> controls;
 template<class T>T* findChild(const char* name,bool){auto i=panels.find(name);return i==panels.end()?nullptr:i->second;}
 LLView* findChildView(const char* name,bool){auto i=controls.find(name);return i==controls.end()?nullptr:i->second;}
};
struct MainPanel:LLPanel{};
bool gDisconnected=false,avatar=true;bool isAgentAvatarValid(){return avatar;}
enum{STATE_STARTED=2};struct LLStartUp{static inline int state=STATE_STARTED;static int getStartupState(){return state;}};
struct RlvActions{static inline bool allowed=true;static bool canShowLocation(){return allowed;}};
struct LLFloaterSidePanelContainer{static inline int calls=0;static void showPanel(const char* name,const LLSD& key){assert(string(name)=="places"&&key.values.at("type")=="open_landmark_tab");++calls;}};
auto openPlaces=
""" + actual + ";" + r"""
int main(){
 MainPanel root; LLPanel host,home,shortcuts; LLUICtrl places,wrong;
 host.parent=&root;home.parent=&host;shortcuts.parent=&home;places.parent=wrong.parent=&shortcuts;
 places.root=wrong.root=&root;root.panels["workspace_content_host"]=&host;host.panels["workspace_home_page"]=&home;
 home.panels["workspace_home_shortcuts"]=&shortcuts;shortcuts.controls["workspace_home_shortcut_places"]=&places;
 auto denied=[&](LLUICtrl* c){auto n=LLFloaterSidePanelContainer::calls;openPlaces(c,LLSD{});assert(LLFloaterSidePanelContainer::calls==n);};
 denied(nullptr);denied(&wrong);
 for(auto* v:std::vector<LLView*>{&root,&host,&home,&shortcuts,&places}){
  v->visible=false;denied(&places);v->visible=true;v->enabled=false;denied(&places);v->enabled=true;
 }
 gDisconnected=true;denied(&places);gDisconnected=false;
 LLStartUp::state=0;denied(&places);LLStartUp::state=STATE_STARTED;
 avatar=false;denied(&places);avatar=true;
 RlvActions::allowed=false;denied(&places);RlvActions::allowed=true;
 home.panels.clear();denied(&places);home.panels["workspace_home_shortcuts"]=&shortcuts;
 places.root=nullptr;denied(&places);places.root=&root;
 openPlaces(&places,LLSD{});openPlaces(&places,LLSD{});assert(LLFloaterSidePanelContainer::calls==2);
 std::cout<<"Home saved places exact native route, control and privacy guards: PASS\n";
}
"""
with tempfile.TemporaryDirectory() as d:
    p=Path(d)/'places.cpp';exe=Path(d)/'places'
    p.write_text(fixture)
    subprocess.run(['c++','-std=c++20','-Wall','-Wextra','-Werror',str(p),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
