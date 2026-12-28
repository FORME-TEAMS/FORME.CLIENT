#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Run the actual HUD map admission/update with explicit UI and region stand-ins."""
from pathlib import Path
import subprocess
import tempfile
import xml.etree.ElementTree as ET

ROOT=Path(__file__).resolve().parents[2]
VIEW=ROOT/'indra/newview'
src=(VIEW/'llviewerwindow.cpp').read_text()
xui=ET.parse(VIEW/'skins/default/xui/en/panel_forme_inworld_hud.xml').getroot()
page=xui.find(".//panel[@name='forme_hud_page_map']")
for name,action in [('forme_region_find','region_find'),('forme_region_go','region_go')]:
    node=page.find(f"button[@name='{name}']")
    assert node.get('enabled')=='false'
    assert node.find(f"button.commit_callback[@function='ForMe.HudAction'][@parameter='{action}']") is not None
assert page.find("line_editor[@name='forme_region_name']").get('max_length_bytes')=='254'
assert page.find("panel[@name='forme_region_card']").get('visible')=='false'
begin=src.index('enum class ForMeHudRegionState')
helpers=src[begin:src.index('static void refreshForMeMapPreview(',begin)]
begin=src.index('static void updateForMeMap(')
update=src[begin:src.index('// A personal animation/gesture inventory shortcut',begin)]
start=src.index('            if (action == "region_find" || action == "region_go")')
action=src[start:src.index('            if (action == "photo")',start)]
assert 'if (canInvokeForMeMapAction(ctrl, page, action))' in action
# Only the actual middle branch is executed; lookup of the caller's root/drawer
# is the recorder's fixed hierarchy, and platform rendering is not simulated.
action='static void invoke(LLUICtrl* ctrl, MainPanel* main_view, LLPanel* drawer, const std::string& action) {\n'+action+'}\n'
fixture=r'''
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "formeregionsearch.h"
#include "formehudlayout.h"
using U64=std::uint64_t;
struct LLRect{int width=500,height=122;int getWidth()const{return width;}int getHeight()const{return height;}};
struct LLView{
 virtual ~LLView()=default;
 LLView* parent=nullptr;bool visible=true,enabled=true;LLRect rect;
 std::map<std::string,std::unique_ptr<LLView>> children;
 bool getVisible()const{return visible;}
 bool isInVisibleChain()const{return visible&&(!parent||parent->isInVisibleChain());}
 bool isInEnabledChain()const{return enabled&&(!parent||parent->isInEnabledChain());}
 void setVisible(bool v){visible=v;}void setEnabled(bool v){enabled=v;}
 LLRect getRect()const{return rect;} LLRect getLocalRect()const{return rect;}
 LLView* findChildView(const char* name,bool){auto p=children.find(name);return p==children.end()?nullptr:p->second.get();}
 template<class T> T* findChild(const char* name,bool recurse){return dynamic_cast<T*>(findChildView(name,recurse));}
 template<class T> T* getChild(const char* name){auto* p=findChild<T>(name,false);assert(p);return p;}
 template<class T> T* add(const char* name){auto p=std::make_unique<T>();auto* v=p.get();v->parent=this;children[name]=std::move(p);return v;}
 void childSetEnabled(const char* name,bool v){auto* p=findChildView(name,false);if(p)p->setEnabled(v);}
};
struct LLUICtrl:LLView{};
struct LLPanel:LLUICtrl{};
struct MainPanel:LLPanel{};
struct LLTextBox:LLUICtrl {std::string value,tip;std::string getText()const{return value;}void setText(const std::string& s){value=s;}void setToolTip(const std::string& s){tip=s;}};
struct LLLineEditor:LLTextBox{};
struct LLNetMap:LLUICtrl{struct Params{std::string name;LLRect rect;bool tab_stop=true,enabled=true,independent_scale=false;};};
struct LLUICtrlFactory{template<class T>static T* create(const LLNetMap::Params& p,LLPanel* host){assert(!p.tab_stop&&!p.enabled&&p.independent_scale);return host->add<T>(p.name.c_str());}};
struct LLVector3{float mV[3];LLVector3(float x=1,float y=2,float z=3):mV{x,y,z}{}bool isFinite()const{return std::isfinite(mV[0])&&std::isfinite(mV[1])&&std::isfinite(mV[2]);}};
struct LLVector3d{double x,y,z;};
struct LLViewerRegion{std::string name="Origin";bool alive=true;U64 handle=7;
 bool isAlive()const{return alive;}const std::string& getName()const{return name;}U64 getHandle()const{return handle;}};
struct LLAgent{enum{TELEPORT_NONE,TELEPORT_MOVING};int teleport=TELEPORT_NONE,go=0;LLViewerRegion* region=nullptr;LLVector3 pos;LLVector3d destination{};
 int getTeleportState()const{return teleport;}LLViewerRegion* getRegion()const{return region;}LLVector3 getPositionAgent()const{return pos;}
 void teleportViaLocation(LLVector3d p){++go;destination=p;}
}gAgent;
bool gDisconnected=false;
enum{STATE_STARTED=2,RLV_BHVR_SHOWMINIMAP=3,RLV_BHVR_SHOWWORLDMAP=4};
struct LLStartUp{static inline int state=STATE_STARTED;static int getStartupState(){return state;}};
struct RlvActions{static inline bool location=true;static bool canShowLocation(){return location;}};
struct RlvHandler{bool mini=false,map=false;bool hasBehaviour(int x){return x==RLV_BHVR_SHOWMINIMAP?mini:map;}}gRlvHandler;
struct Focus{bool locked=false;bool focusLocked(){return locked;}}gFocusMgr;
struct LLViewerCamera{static LLViewerCamera* getInstance(){static LLViewerCamera v;return &v;}};
int menu=1;int* gMenuHolder=&menu;
struct LLWorld{bool allow=true;static inline bool exists=true;static bool instanceExists(){return exists;}static LLWorld* getInstance(){static LLWorld w;return &w;}bool getAllowMinimap()const{return allow;}};
struct Sim{std::string name="Destination";bool down=false;U64 handle=11;int x=512,y=1024;
 bool isDown()const{return down;}std::string getName()const{return name;}U64 getHandle()const{return handle;}int getSizeX()const{return x;}int getSizeY()const{return y;}
 LLVector3d getGlobalPos(LLVector3 local)const{return {1000+local.mV[0],2000+local.mV[1],local.mV[2]};}
}sim;
struct LLWorldMap{static LLWorldMap* getInstance(){static LLWorldMap map;return &map;}Sim* simInfoFromHandle(U64 h){return h==sim.handle?&sim:nullptr;}};
struct LLWorldMapMessage{int sends=0;std::string last;static LLWorldMapMessage* getInstance(){static LLWorldMapMessage w;return &w;}
 void sendNamedRegionRequest(const std::string& name){++sends;last=name;}
};
struct LLStringUtil{static void trim(std::string& s){auto a=s.find_first_not_of(' ');if(a==std::string::npos){s.clear();return;}s=s.substr(a,s.find_last_not_of(' ')-a+1);}};
std::wstring utf8str_to_wstring(const std::string& s){return {s.begin(),s.end()};} // ASCII query fixture only
template<class... A> std::string llformat(const char* fmt,A... values){char b[256];std::snprintf(b,sizeof(b),fmt,values...);return b;}
void updateForMeWorldFps(LLPanel*){}
void layoutWorldPanels(LLPanel*,int,int){}
static bool canShowForMeMapPreview(LLPanel*);
bool preview=false;
void refreshForMeMapPreview(LLPanel* p){preview=canShowForMeMapPreview(p);}
'''
scenarios=r'''
int main(){
 MainPanel root;auto* hud=root.add<LLPanel>("forme_inworld_hud");hud->rect={1300,800};
 auto* strip=hud->add<LLPanel>("forme_hud_region_strip");auto* title=strip->add<LLTextBox>("forme_hud_region_name");
 auto* mini=hud->add<LLPanel>("forme_hud_minimap_panel");mini->add<LLPanel>("forme_hud_minimap_host");
 auto* drawer=hud->add<LLPanel>("forme_hud_action_panel");
 auto* page=drawer->add<LLPanel>("forme_hud_page_map");
 auto* desc=page->add<LLTextBox>("forme_hud_page_description");
 auto* field=page->add<LLLineEditor>("forme_region_name");field->value=" Destination ";
 auto* result=page->add<LLTextBox>("forme_region_result");auto* find=page->add<LLUICtrl>("forme_region_find");
 auto* go=page->add<LLUICtrl>("forme_region_go");auto* catalog=page->add<LLUICtrl>("forme_hud_catalog");
 auto* card=page->add<LLPanel>("forme_region_card");card->add<LLTextBox>("region_title");card->add<LLTextBox>("region_size");
 LLViewerRegion origin;
 auto refresh=[&]{updateForMeMap(&root,{});};
 auto click=[&](LLUICtrl* c,const std::string& a){invoke(c,&root,drawer,a);};
 auto sends=[](){return LLWorldMapMessage::getInstance()->sends;};
 auto blocked=[&](const std::string& status,bool visible){refresh();assert(desc->value==status&&!preview&&!mini->visible);
   assert(field->visible==visible&&!field->enabled&&!find->enabled&&!go->enabled&&catalog->enabled&&!card->visible);
   assert(result->visible&&result->value=="Недоступно"&&field->value==" Destination "&&!formeRegionSearch().pending&&!formeRegionSearch().target);
   int n=sends(),g=gAgent.go;click(find,"region_find");click(go,"region_go");assert(sends()==n&&gAgent.go==g);
 };
 blocked("Ожидание региона",true);
 gAgent.region=&origin;refresh();assert(desc->value.find("Origin\nX 1    Y 2    Z 3 м")==0&&title->value=="Origin"&&find->enabled&&!go->enabled&&catalog->enabled&&preview);
 assert(result->value=="Нажмите «Найти»");
 // Match only the exact visible enabled button and action, not an arbitrary control.
 click(go,"region_find");click(find,"region_go");click(field,"region_find");assert(sends()==0);
 gFocusMgr.locked=true;click(find,"region_find");assert(sends()==0);gFocusMgr.locked=false;
 find->setVisible(false);click(find,"region_find");assert(sends()==0);find->setVisible(true);
 find->setEnabled(false);click(find,"region_find");assert(sends()==0);refresh();
 click(find,"region_find");assert(sends()==1&&formeRegionSearch().pending&&!find->enabled);
 assert(LLWorldMapMessage::getInstance()->last=="Destination");
 formeRegionSearch().block("Destination",sim.handle,false);formeRegionSearch().block("Destination",0,true);refresh();
 assert(go->enabled&&card->visible&&!result->visible&&card->getChild<LLTextBox>("region_size")->value=="512 × 1024 м");
 // State invalidated between UI refresh and user callback: no action and no stale location on next frame.
 gDisconnected=true;click(go,"region_go");assert(gAgent.go==0);blocked("Нет соединения",true);assert(title->value=="Нет соединения");
 gDisconnected=false;LLStartUp::state=0;blocked("Подключение…",true);LLStartUp::state=STATE_STARTED;
 gAgent.teleport=LLAgent::TELEPORT_MOVING;blocked("Переход…",true);gAgent.teleport=LLAgent::TELEPORT_NONE;
 origin.alive=false;blocked("Нет соединения",true);origin.alive=true;
 origin.name.clear();blocked("Ожидание региона",true);origin.name="Origin";
 RlvActions::location=false;blocked("Местоположение скрыто",false);assert(title->value=="ForMe.World");RlvActions::location=true;
 gRlvHandler.mini=true;blocked("Местоположение скрыто",false);assert(title->value=="Origin");gRlvHandler.mini=false;
 gRlvHandler.map=true;blocked("Местоположение скрыто",false);gRlvHandler.map=false;
 // Width and map policy retain prior native preview admission, independent of region name lookup.
 page->rect.width=459;refresh();assert(!preview&&find->enabled);
 page->rect.width=460;LLWorld::getInstance()->allow=false;refresh();assert(!preview&&find->enabled);
 LLWorld::getInstance()->allow=true;refresh();assert(preview);
 gAgent.pos.mV[0]=NAN;refresh();assert(desc->value=="Origin\nПозиция уточняется"&&find->enabled);gAgent.pos.mV[0]=1;
 // Visible chain, not only local visible flag.
 drawer->setVisible(false);click(find,"region_find");refresh();assert(sends()==1&&!preview&&mini->visible&&!formeRegionSearch().pending);
 drawer->setVisible(true);page->setVisible(false);refresh();click(find,"region_find");assert(sends()==1&&!preview);
 page->setVisible(true);refresh();click(find,"region_find");assert(sends()==2);
 formeRegionSearch().block("Destination",sim.handle,false);formeRegionSearch().block("Destination",0,true);refresh();assert(go->enabled);
 click(go,"region_go");assert(gAgent.go==1&&!drawer->visible&&gAgent.destination.x==1256&&gAgent.destination.y==2512&&gAgent.destination.z==25);
 std::cout<<"World HUD map actual bodies: status, permission, preview, input, exact callbacks, search/Go PASS\n";
}
'''
with tempfile.TemporaryDirectory() as d:
    cpp=Path(d)/'hud.cpp';exe=Path(d)/'hud'
    cpp.write_text(fixture+helpers+update+action+scenarios)
    subprocess.run(['c++','-std=c++20','-Wall','-Wextra','-Werror','-I',str(VIEW),'-I',str(ROOT/'indra/llcommon'),str(cpp),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
