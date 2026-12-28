#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Actual native gesture HUD helper with explicit list/inventory/manager stand-ins."""
from pathlib import Path
import subprocess
import tempfile
import xml.etree.ElementTree as ET

ROOT=Path(__file__).resolve().parents[2]
VIEW=ROOT/'indra/newview'
src=(VIEW/'llviewerwindow.cpp').read_text()
mgr=(VIEW/'llgesturemgr.cpp').read_text()
assert 'mActive[base_item_id] = NULL;' in mgr
assert 'if (!are_gestures_enabled()) return;' in mgr
assert 'if (!RlvActions::canPlayGestures())' in mgr
assert 'LLCachedControl<bool> gestures_enabled(gSavedPerAccountSettings, "FSGesturesEnabled", true)' in mgr
stop=mgr[mgr.index('void LLGestureMgr::stopGesture(const LLUUID& item_id)'):mgr.index('void LLGestureMgr::addObserver')]
assert 'stopGesture(gesture);' in stop and 'canPlayGestures' not in stop
list_src=(ROOT/'indra/llui/llscrolllistctrl.cpp').read_text()
clear=list_src[list_src.index('void LLScrollListCtrl::clearRows()'):list_src.index('LLScrollListItem* LLScrollListCtrl::getFirstSelected()')]
assert 'mScrollLines = 0;' in clear and 'mSortColumns' not in clear
assert 'return selectByValue( LLSD(id) );' in list_src
xui=ET.parse(VIEW/'skins/default/xui/en/panel_forme_inworld_hud.xml').getroot()
page=xui.find(".//panel[@name='forme_hud_page_emotes']")
assert page.find("button[@name='forme_hud_gesture_play']").get('enabled')=='false'
for name,action in [('forme_hud_gesture_play','toggle'),('forme_hud_gesture_refresh','refresh')]:
    assert page.find(f"button[@name='{name}']/button.commit_callback[@function='ForMe.GestureAction'][@parameter='{action}']") is not None
assert page.find("scroll_list[@name='forme_hud_gesture_list']").get('multi_select')=='false'
begin=src.index('static bool formeHudGesturesLive()')
actual=src[begin:src.index('// A personal animation/gesture inventory shortcut',begin)]
assert 'updateForMeGesturePage(this, false);' in src
assert 'updateForMeGesturePage(main_view, true);' in src
assert 'invokeForMeHudGestureAction(ctrl, root, param.asString());' in src
fixture=r'''
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>
using S32=int;using F32=float;
struct LLUUID{int id=0;bool operator==(const LLUUID&)const=default;bool operator<(const LLUUID& o)const{return id<o.id;}bool notNull()const{return id!=0;}};
struct LLSD{
 std::map<std::string,LLSD> fields;std::string value;LLUUID uuid;
 LLSD& operator[](const char* k){return fields[k];}LLSD& operator[](int k){return fields[std::to_string(k)];}
 LLSD& operator=(const LLUUID& u){uuid=u;return *this;}LLSD& operator=(const std::string& s){value=s;return *this;}
 LLSD& operator=(const char* s){value=s;return *this;}std::string asString()const{return value;}
};
template<class T>struct LLHandle{T* ptr=nullptr;T* get()const{return ptr;}};
struct LLView{
 virtual ~LLView()=default;
 LLView* parent=nullptr;bool visible=true,enabled=true,capture=false;
 std::map<std::string,std::unique_ptr<LLView>> children;
 bool getEnabled()const{return enabled;}void setEnabled(bool b){enabled=b;}
 bool isInVisibleChain()const{return visible&&(!parent||parent->isInVisibleChain());}
 bool isInEnabledChain()const{return enabled&&(!parent||parent->isInEnabledChain());}
 bool hasMouseCapture(){return capture;}LLHandle<LLView> getHandle(){return {this};}
 LLView* findChildView(const char* name,bool){auto p=children.find(name);return p==children.end()?nullptr:p->second.get();}
 template<class T>T* findChild(const char* name,bool recurse){return dynamic_cast<T*>(findChildView(name,recurse));}
 template<class T>T* add(const char* name){auto p=std::make_unique<T>();auto* v=p.get();v->parent=this;children[name]=std::move(p);return v;}
};
struct Focus{LLView* captor=nullptr;bool childHasMouseCapture(const LLView* parent)const{for(auto* p=captor;p;p=p->parent)if(p==parent)return true;return false;}}gFocusMgr;
struct LLUICtrl:LLView{};
struct LLPanel:LLUICtrl{};
struct MainPanel:LLPanel{};
struct LLButton:LLUICtrl{std::string label="Играть";std::string getLabelUnselected()const{return label;}void setLabel(const std::string& s){label=s;}};
struct Cell{LLSD value;LLSD getValue()const{return value;}};
struct LLScrollListItem{LLUUID id;Cell cells[2];LLUUID getUUID()const{return id;}Cell* getColumn(int i){return i>=0&&i<2?&cells[i]:nullptr;}};
enum{ADD_BOTTOM=0};
struct LLScrollListCtrl:LLUICtrl{
 std::vector<std::unique_ptr<LLScrollListItem>> rows;
 LLUUID selected;int scroll=0,clears=0,adds=0,maximum=100;bool reverse_sort=false;
 S32 getMaxItemCount()const{return maximum;}S32 getItemCount()const{return static_cast<S32>(rows.size());}
 LLUUID getCurrentID()const{return selected;}S32 getScrollPos()const{return scroll;}
 void setScrollPos(S32 p){scroll=std::clamp(p,0,std::max(0,getItemCount()-1));}
 std::vector<LLScrollListItem*> getAllData()const{std::vector<LLScrollListItem*> v;for(auto& i:rows)v.push_back(i.get());return v;}
 void deleteAllItems(){++clears;rows.clear();selected={};scroll=0;}
 bool selectByID(const LLUUID& id){for(auto& row:rows)if(row->id==id){selected=id;return true;}return false;}
 void addElement(LLSD row,int how){assert(how==ADD_BOTTOM&&getItemCount()<maximum);++adds;
   auto r=std::make_unique<LLScrollListItem>();r->id=row["id"].uuid;
   r->cells[0].value=row["columns"][0]["value"];r->cells[1].value=row["columns"][1]["value"];
   if(reverse_sort)rows.insert(rows.begin(),std::move(r));else rows.push_back(std::move(r));
 }
 std::string status(LLUUID id){for(auto& r:rows)if(r->id==id)return r->cells[1].value.asString();return {};}
 std::string name(LLUUID id){for(auto& r:rows)if(r->id==id)return r->cells[0].value.asString();return {};}
};
double now=0;
struct LLFrameTimer{double origin=now;F32 getElapsedTimeF32()const{return static_cast<F32>(now-origin);}void reset(){origin=now;}};
bool gDisconnected=false,avatar_valid=true;bool isAgentAvatarValid(){return avatar_valid;}
enum{STATE_STARTED=2};struct LLStartUp{static inline int state=STATE_STARTED;static int getStartupState(){return state;}};
struct Account{bool enabled=true;}gSavedPerAccountSettings;
template<class T>struct LLCachedControl{LLCachedControl(Account&,const char*,T){}operator T()const{return gSavedPerAccountSettings.enabled;}};
struct RlvActions{static inline bool allowed=true;static bool canPlayGestures(){return allowed;}};
struct LLInventoryItem{std::string name;const std::string& getName()const{return name;}};
struct Inventory{
 int reads=0;std::map<LLUUID,LLInventoryItem> items;
 LLInventoryItem* getItem(const LLUUID& id){++reads;auto p=items.find(id);return p==items.end()?nullptr:&p->second;}
}gInventory;
struct Gesture{bool playing=false;};
struct LLGestureMgr{
 using item_map_t=std::map<LLUUID,Gesture*>;
 item_map_t active;int reads=0,plays=0,stops=0;
 static LLGestureMgr& instance(){static LLGestureMgr m;return m;}
 const item_map_t& getActiveGestures(){++reads;return active;}
 bool isGesturePlaying(const LLUUID& id){auto it=active.find(id);return it!=active.end()&&it->second&&it->second->playing;}
 void playGesture(const LLUUID& id){assert(gSavedPerAccountSettings.enabled&&RlvActions::allowed&&active.at(id));++plays;active.at(id)->playing=true;}
 void stopGesture(const LLUUID& id){assert(active.at(id));++stops;active.at(id)->playing=false;}
};
'''
scenarios=r'''
int main(){
 MainPanel root;auto* hud=root.add<LLPanel>("forme_inworld_hud");auto* drawer=hud->add<LLPanel>("forme_hud_action_panel");
 auto* page=drawer->add<LLPanel>("forme_hud_page_emotes");auto* list=page->add<LLScrollListCtrl>("forme_hud_gesture_list");
 auto* play=page->add<LLButton>("forme_hud_gesture_play");auto* reload=page->add<LLButton>("forme_hud_gesture_refresh");
 auto& mgr=LLGestureMgr::instance();Gesture a,b,c;LLUUID one{1},two{2},three{3},missing{4};
 b.playing=true;mgr.active={{one,&a},{two,&b},{three,nullptr},{missing,&c}};
 gInventory.items={{one,{"A"}},{two,{"B"}},{three,{"Loading"}}};
 auto tick=[&](bool force=false){updateForMeGesturePage(&root,force);};auto later=[&]{now+=.3;tick();};
 auto invoke=[&](LLUICtrl* ctrl,const std::string& action){invokeForMeHudGestureAction(ctrl,&root,action);};
 page->visible=false;tick();tick(true);assert(mgr.reads==0&&gInventory.reads==0);
 page->visible=true;gDisconnected=true;tick();assert(!play->enabled&&!reload->enabled&&mgr.reads==0);
 gDisconnected=false;tick();assert(list->getItemCount()==3&&!play->enabled&&reload->enabled);
 assert(list->status(one)=="Готов"&&list->status(two)=="Играет"&&list->status(three)=="Загрузка…"&&list->status(missing).empty());
 int clears=list->clears,reads=mgr.reads;
 tick();now+=.1;tick();assert(mgr.reads==reads&&list->clears==clears);
 list->reverse_sort=true;std::reverse(list->rows.begin(),list->rows.end());
 assert(list->selectByID(two));list->setScrollPos(1);later();assert(list->clears==clears&&list->getCurrentID()==two&&list->getScrollPos()==1&&play->enabled&&play->label=="Стоп");
 // Rename changes content, but not selected ID, native sort configuration or numeric scroll.
 gInventory.items[one].name="Renamed";later();assert(list->clears==clears+1&&list->name(one)=="Renamed"&&list->reverse_sort&&list->getCurrentID()==two&&list->getScrollPos()==1);
 clears=list->clears;invoke(reload,"refresh");assert(list->clears==clears&&list->getCurrentID()==two);
 invoke(reload,"toggle");invoke(play,"refresh");assert(mgr.plays==0&&mgr.stops==0);
 // A running gesture can be stopped even when native play is disabled.
 RlvActions::allowed=false;gSavedPerAccountSettings.enabled=false;later();assert(play->enabled&&play->label=="Стоп");
 invoke(play,"toggle");assert(mgr.stops==1&&mgr.plays==0&&list->getCurrentID()==two&&!play->enabled&&play->label=="Играть");
 invoke(play,"toggle");assert(mgr.plays==0);
 // Enable play, but refuse stale visible Play/Stop command after an external state change.
 RlvActions::allowed=true;gSavedPerAccountSettings.enabled=true;later();assert(play->enabled);
 invoke(play,"toggle");assert(mgr.plays==1&&play->label=="Стоп");
 b.playing=false;invoke(play,"toggle");assert(mgr.plays==1&&mgr.stops==1&&play->label=="Играть");
 b.playing=true;invoke(play,"toggle");assert(mgr.plays==1&&mgr.stops==1&&play->label=="Стоп");
 // Loading is visible but cannot play, then becomes ready without losing selection.
 assert(list->selectByID(three));later();assert(!play->enabled&&play->label=="Играть");invoke(play,"toggle");assert(mgr.plays==1);
 mgr.active[three]=&c;later();assert(list->status(three)=="Готов"&&list->getCurrentID()==three&&play->enabled);
 // Row interaction owns capture; defer rebuild until released.
 gFocusMgr.captor=list;clears=list->clears;gInventory.items[three].name="Changed";later();assert(list->clears==clears);
 auto* scrollbar=list->add<LLView>("scrollbar");gFocusMgr.captor=scrollbar;later();assert(list->clears==clears);
 gFocusMgr.captor=reload;later();assert(list->name(three)=="Changed"&&list->clears==clears+1&&list->getCurrentID()==three);
 gFocusMgr.captor=nullptr;
 mgr.active.erase(three);invoke(play,"toggle");assert(mgr.plays==1&&list->getCurrentID().id==0&&!play->enabled);
 // Hidden page, stale callback and selection do not trigger commands/polling.
 page->visible=false;reads=mgr.reads;later();tick(true);invoke(reload,"refresh");assert(mgr.reads==reads);
 page->visible=true;tick();assert(mgr.reads>reads);
 // Use the native list maximum, and do not rebuild on identical truncated rows.
 list->maximum=1;later();assert(list->getItemCount()==1);clears=list->clears;later();assert(list->clears==clears);
 avatar_valid=false;later();assert(list->getItemCount()==0&&!play->enabled&&!reload->enabled);
 std::cout<<"Native gesture HUD source: differential refresh, selection/scroll, loading, play/stop, stale button and guards PASS\n";
}
'''
with tempfile.TemporaryDirectory() as d:
    cpp=Path(d)/'gestures.cpp';exe=Path(d)/'gestures'
    cpp.write_text(fixture+actual+scenarios)
    subprocess.run(['c++','-std=c++20','-Wall','-Wextra','-Werror',str(cpp),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
