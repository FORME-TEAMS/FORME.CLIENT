#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Compile the exact personal animation inventory callback with synthetic visibility and tool recorder."""
from pathlib import Path
import subprocess
import tempfile
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]
VIEW = ROOT / 'indra/newview'
source = (VIEW / 'llviewerwindow.cpp').read_text()
xml = ET.parse(VIEW / 'skins/default/xui/en/panel_forme_inworld_hud.xml').getroot()

inventory_source = (VIEW / 'fsformeinventory.cpp').read_text()
registration = (VIEW / 'llviewerfloaterreg.cpp').read_text()
assert 'LLFloaterReg::add("forme_inventory", "floater_forme_inventory.xml", (LLFloaterBuildFunc)&LLFloaterReg::build<FSForMeInventoryBrowser>);' in registration
assert '"ForMe.AnimationInventory", openForMeAnimationInventory);' in source
for key, button_name in [('poses', 'forme_hud_pose_inventory'), ('dances', 'forme_hud_dance_inventory')]:
    page = xml.find(f".//panel[@name='forme_hud_page_{key}']")
    assert page is not None and page.get('visible') == 'false'
    button = page.find(f"./button[@name='{button_name}']")
    assert button is not None and button.get('label') == 'Мои анимации'
    assert button.find(f"button.commit_callback[@function='ForMe.AnimationInventory'][@parameter='{key}']") is not None
    description = page.find("./text[@name='forme_hud_page_description']")
    assert 'анимаций и жестов, без запуска' in description.text
    assert int(description.get('top')) + int(description.get('height')) <= int(button.get('top'))
    assert int(button.get('top')) + int(button.get('height')) <= int(page.get('height'))
    assert int(button.get('left')) + int(button.get('width')) <= int(page.get('width'))
for locale in ('en', 'ru'):
    inv_xml = ET.parse(VIEW / f'skins/default/xui/{locale}/floater_forme_inventory.xml').getroot()
    assert inv_xml.find(".//combo_box[@name='category_filter']//*[@value='animations']") is not None
assert 'mCategory == "animations" && type != LLAssetType::AT_ANIMATION && type != LLAssetType::AT_GESTURE' in inventory_source
on_open = inventory_source.split('void FSForMeInventoryBrowser::onOpen(', 1)[1].split('void FSForMeInventoryBrowser::clearSelectionDetails()', 1)[0]
assert 'clearSelectionDetails();' in on_open and 'mFolder = gInventory.getRootFolderID();' in on_open
assert 'if (mDirty) return;' in inventory_source
assert 'showTypedInstance<FSForMeInventoryBrowser>("forme_inventory")' in source
actual = source[source.index('static void openForMeAnimationInventory('):source.index('// Only open existing native controls')]
assert 'gInventory' not in actual and 'sendAnimation' not in actual and 'applySelected' not in actual
method = inventory_source[inventory_source.index('void FSForMeInventoryBrowser::showAnimationCategory()'):inventory_source.index('void FSForMeInventoryBrowser::onOpen(')]
layout = source[source.index('else if (page->getName() == "forme_hud_page_poses")'):source.index('else if (page->getName() == "forme_hud_page_emotes")')]
fixture = r'''
#include <cassert>
#include <iostream>
#include <map>
#include <string>
#include <vector>
#include <type_traits>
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
    string name; string getName()const{return name;}
};
struct MainPanel : LLPanel {};
enum{STATE_STARTED=2}; bool gDisconnected=false;
struct LLStartUp {static inline int state=STATE_STARTED;static int getStartupState(){return state;}};
struct LLSearchEditor {LLSD value; void setValue(const LLSD& v){value=v;}};
struct LLComboBox {string value; void setValue(const string& v){value=v;}};
struct FSForMeInventoryBrowser {
 string mCategory="clothing",mQuery="old"; S32 mPage=5; bool mDirty=false,selected=true;
 LLSearchEditor query{{"old"}}; LLComboBox combo{"clothing"};
 template<class T>T* getChild(const char*) {
   if constexpr (std::is_same_v<T,LLSearchEditor>) return &query;
   else return &combo;
 }
 void clearSelectionDetails(){selected=false;}
 void showAnimationCategory();
};
struct LLFloaterReg {
 static inline std::vector<string> opened;
 static inline FSForMeInventoryBrowser inventory;
 static inline bool allowed=true;
 template<class T> static T* showTypedInstance(const char* key){
   if(!allowed)return nullptr;
   opened.emplace_back(key);return &inventory;
 }
};
'''

scenarios = r"""
int main(){
 MainPanel root; LLPanel hud, drawer, poses, dances; LLUICtrl pose, dance, other;
 hud.parent=&root; drawer.parent=&hud; poses.parent=dances.parent=&drawer;
 pose.parent=other.parent=&poses; dance.parent=&dances;
 pose.root=dance.root=other.root=&root;
 root.panels["forme_inworld_hud"]=&hud; hud.panels["forme_hud_action_panel"]=&drawer;
 drawer.panels["forme_hud_page_poses"]=&poses; drawer.panels["forme_hud_page_dances"]=&dances;
 poses.controls["forme_hud_pose_inventory"]=&pose; dances.controls["forme_hud_dance_inventory"]=&dance;
 auto& inv=LLFloaterReg::inventory;
 auto denied=[&](LLUICtrl* c,const char* key){
   auto n=LLFloaterReg::opened.size();openForMeAnimationInventory(c,LLSD{key});
   assert(LLFloaterReg::opened.size()==n && inv.mCategory=="clothing" && inv.selected);
 };
 denied(nullptr,"poses"); denied(&other,"poses"); denied(&pose,"dances"); denied(&dance,"poses"); denied(&pose,"invalid");
 for(auto* v:std::vector<LLView*>{&root,&hud,&drawer,&poses,&pose}){
    v->visible=false; denied(&pose,"poses"); v->visible=true;
    v->enabled=false; denied(&pose,"poses"); v->enabled=true;
 }
 gDisconnected=true; denied(&pose,"poses"); gDisconnected=false;
 LLStartUp::state=1; denied(&pose,"poses"); LLStartUp::state=STATE_STARTED;
 LLFloaterReg::allowed=false;denied(&pose,"poses");LLFloaterReg::allowed=true;
 for(auto* c:std::vector<LLUICtrl*>{&pose,&dance}){
   inv.mCategory="clothing";inv.mQuery="old";inv.mPage=5;inv.mDirty=false;inv.selected=true;
   openForMeAnimationInventory(c,LLSD{c==&pose?"poses":"dances"});
   assert(inv.mCategory=="animations"&&inv.mQuery.empty()&&inv.mPage==0&&inv.mDirty&&!inv.selected);
   assert(inv.query.value.value.empty()&&inv.combo.value=="animations");
 }
 assert((LLFloaterReg::opened==std::vector<string>{"forme_inventory","forme_inventory"}));
 for(S32 pageWidth=236;pageWidth<=500;++pageWidth){
   for(auto* page:std::vector<LLPanel*>{&poses,&dances}){
     page->name=page==&poses?"forme_hud_page_poses":"forme_hud_page_dances";
     std::map<string,std::pair<int,int>> placed;
     auto place=[&](LLView*,const char* n,int x,int w){placed[n]={x,w};};
     {
     if(false){}
"""
end = r"""
     }
     assert(placed.size()==1);
     auto p=placed.at(page==&poses?"forme_hud_pose_inventory":"forme_hud_dance_inventory");
     assert(p.first==0&&p.second==pageWidth);
   }
 }
 std::cout<<"World animation inventory: eligibility/reset and 530 layout widths passed\n";
}
"""
with tempfile.TemporaryDirectory() as d:
    cpp=Path(d)/'tool.cpp';exe=Path(d)/'tool'
    cpp.write_text(fixture+actual+method+scenarios+layout+end)
    subprocess.run(['c++','-std=c++20','-Wall','-Wextra','-Werror',str(cpp),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
