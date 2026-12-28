#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Actual workspace chrome layout and native shape application, no XUI renderer."""
from pathlib import Path
import subprocess
import tempfile
import xml.etree.ElementTree as ET

ROOT=Path(__file__).resolve().parents[2]
VIEW=ROOT/'indra/newview'
src=(VIEW/'llviewerwindow.cpp').read_text()
xui=ET.parse(VIEW/'skins/default/xui/en/main_view.xml').getroot()
top=xui.find(".//panel[@name='forme_workspace_topbar']")
assert top.get('top')=='38' and top.get('height')=='54' and top.get('follows')=='left|top|right'
brand=top.find("text[@name='forme_workspace_brand']")
assert (brand.get('left'),brand.get('top'),brand.get('width'),brand.get('height'))==('24','13','220','28')
assert top.find("button[@name='forme_workspace_world']/button.commit_callback[@parameter='world'][@function='ForMe.Navigate']") is not None
side=ET.parse(VIEW/'skins/default/xui/en/panel_forme_sidebar.xml').getroot()
assert side.get('width')=='76'
for name,route in [('world','world'),('people','people'),('inventory','inventory'),('fitting_room','style'),('community','community'),('market','market'),('preferences','settings')]:
    node=side.find(f"button[@name='forme_sidebar_{name}']")
    assert node.get('tool_tip') and node.get('image_overlay_max_size')=='26'
    assert node.find(f"button.commit_callback[@parameter='{route}'][@function='ForMe.Navigate']") is not None
assert side.find("button[@name='forme_sidebar_world']/button.enable_callback[@function='RLV.EnableIfNot'][@parameter='showworldmap']") is not None
begin=src.index('static void layoutForMeWorkspaceChrome(')
actual=src[begin:src.index('void MainPanel::reshape(',begin)]
reshape_begin=src.index('void MainPanel::reshape(')
reshape=src[reshape_begin:src.index('void MainPanel::navigateTo(',reshape_begin)]
assert 'layoutForMeWorkspaceChrome(this, width, height);' in reshape
assert 'const auto viewport = ForMeHUD::workspaceViewport(width, height);' in reshape
fixture=r'''
#include <algorithm>
#include <array>
#include <cassert>
#include <climits>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "formehudlayout.h"
using S32=int;
struct LLRect{
 int mLeft=0,mTop=0,mRight=0,mBottom=0;
 bool operator==(const LLRect&)const=default;
 int getWidth()const{return mRight-mLeft;}int getHeight()const{return mTop-mBottom;}
};
struct LLView{
 virtual ~LLView()=default;
 LLRect rect;bool visible=true,enabled=true,toggled=false;
 std::map<std::string,std::unique_ptr<LLView>> children;
 void setShape(const LLRect& r){assert(r.getWidth()>=0&&r.getHeight()>=0);rect=r;}
 void setVisible(bool b){visible=b;}
 LLRect getLocalRect()const{return {0,rect.getHeight(),rect.getWidth(),0};}
 LLView* findChildView(const std::string& n,bool){auto p=children.find(n);return p==children.end()?nullptr:p->second.get();}
 template<class T>T* findChild(const std::string& n,bool b){return dynamic_cast<T*>(findChildView(n,b));}
 template<class T>T* add(const std::string& n){auto p=std::make_unique<T>();auto* v=p.get();children[n]=std::move(p);return v;}
};
struct LLPanel:LLView{};
struct MainPanel:LLPanel{};
'''
scenarios=r'''
using Rect=ForMeHUD::WorkspaceChromeRect;
static bool equal(Rect a,Rect b){return a.left==b.left&&a.bottom==b.bottom&&a.right==b.right&&a.top==b.top&&a.visible==b.visible;}
static void valid(Rect r,int w,int h){
 assert(r.left>=0&&r.bottom>=0&&r.right>=r.left&&r.top>=r.bottom&&r.right<=w&&r.top<=h);
 if(r.visible)assert(r.right>r.left&&r.top>r.bottom);
}
static bool intersects(Rect a,Rect b){return a.visible&&b.visible&&std::max(a.left,b.left)<std::min(a.right,b.right)&&std::max(a.bottom,b.bottom)<std::min(a.top,b.top);}
static void disjoint(const std::vector<Rect>& v){for(size_t i=0;i<v.size();++i)for(size_t j=0;j<i;++j)assert(!intersects(v[i],v[j]));}
static void check(int w,int h,int& grid,int& standard,int& unsupported){
 auto l=ForMeHUD::workspaceChrome(w,h);
 w=std::max(0,w);h=std::max(0,h);
 valid(l.topbar,w,h);valid(l.rail,w,h);
 int rw=l.rail.right-l.rail.left,rh=l.rail.top-l.rail.bottom;
 int tw=l.topbar.right-l.topbar.left,th=l.topbar.top-l.topbar.bottom;
 valid(l.topBrand,tw,th);valid(l.worldButton,tw,th);assert(!intersects(l.topBrand,l.worldButton));
 std::vector<Rect> items{l.railBrand,l.divider,l.bottomDivider,l.settings};
 items.insert(items.end(),l.routes.begin(),l.routes.end());items.insert(items.end(),l.labels.begin(),l.labels.end());
 for(auto r:items)valid(r,rw,rh);
 disjoint(items);
 if(w<320||h<300){
   ++unsupported;assert(!l.supported&&!l.compactGrid&&!l.topbar.visible&&!l.rail.visible&&!l.topBrand.visible&&!l.worldButton.visible);
   for(auto r:items)assert(!r.visible);
   return;
 }
 assert(l.supported&&l.topbar.visible&&l.rail.visible&&l.worldButton.visible&&l.settings.visible);
 auto viewport=ForMeHUD::workspaceViewport(w,h);
 assert(l.rail.right<=viewport.left&&l.topbar.bottom>=viewport.top);
 assert(equal(l.topbar,{0,h-92,w,h-38,true})&&equal(l.rail,{12,12,88,h-100,true}));
 int left=w<600?16:260,nav=w<600?std::min(116,std::max(64,(w-48)/2)):116;
 assert(equal(l.worldButton,{left,7,left+nav,47,true}));
 assert(l.topBrand.visible==(w>=600));
 bool branded=rh>=520;int start=branded?60:4,step=std::min(70,(rh-start-4)/8);
 bool labels=w>=720&&step>=56;int button=std::min(44,step-(labels?18:4));
 auto at=[&](int x,int top,int width,int height){return Rect{x,rh-top-height,x+width,rh-top,true};};
 if(button<32){
   ++grid;assert(l.compactGrid&&!l.railBrand.visible&&!l.divider.visible);
   for(int i=0;i<6;++i){assert(equal(l.routes[i],at(4+36*(i%2),4+40*(i/2),32,36)));assert(!l.labels[i].visible);}
   assert(equal(l.settings,at(10,rh-40,56,36)));
 }else{
   ++standard;assert(!l.compactGrid&&l.railBrand.visible==branded&&l.divider.visible==branded);
   if(branded)assert(equal(l.railBrand,at(0,12,76,26))&&equal(l.divider,at(18,48,40,1)));
   for(int i=0;i<6;++i){assert(equal(l.routes[i],at(10,start+i*step,56,button)));assert(l.labels[i].visible==labels);
      if(labels)assert(equal(l.labels[i],at(0,start+i*step+button,76,16)));}
   assert(equal(l.settings,at(10,rh-step,56,std::min(44,step-4))));
 }
}
int main(){
 int grid=0,standard=0,unsupported=0;
 for(int w=-16;w<=1600;w+=7)for(int h=-16;h<=1500;h+=3)check(w,h,grid,standard,unsupported);
 for(int w:{INT_MIN,0,319,320,559,560,599,600,719,720,1920,INT_MAX})
   for(int h:{INT_MIN,0,299,300,403,404,631,632,1080,INT_MAX})check(w,h,grid,standard,unsupported);
 assert(grid&&standard&&unsupported);
 // Actual native shape application: two root layouts (nested and flattened
 // sidebar, as in XUI factory), preserving parent route visibility and button state.
 for(bool nested:{false,true}){
   MainPanel root;auto* top=root.add<LLPanel>("forme_workspace_topbar");
   auto* brand=top->add<LLView>("forme_workspace_brand");auto* world=top->add<LLView>("forme_workspace_world");
   auto* rail=root.add<LLPanel>("forme_workspace_sidebar");
   auto* nav=nested?rail->add<LLPanel>("forme_sidebar"):rail;
   nav->add<LLView>("forme_sidebar_brand");nav->add<LLView>("forme_sidebar_divider");nav->add<LLView>("forme_sidebar_bottom_divider");
   auto* settings=nav->add<LLView>("forme_sidebar_preferences");
   const char* names[]={"world","people","inventory","fitting_room","community","market"};
   std::array<LLView*,6> routes,labels;
   for(int i=0;i<6;++i){std::string n=std::string("forme_sidebar_")+names[i];routes[i]=nav->add<LLView>(n);labels[i]=nav->add<LLView>(n+"_label");}
   routes[0]->enabled=false;routes[2]->toggled=true;
   auto shape=[&](int w,int h){layoutForMeWorkspaceChrome(&root,w,h);};
   shape(1024,768);assert(top->visible&&rail->visible&&brand->visible&&world->visible&&settings->visible);
   LLRect standardWorld=world->rect,standardRoute=routes[0]->rect;
   shape(320,300);assert(top->visible&&rail->visible&&!brand->visible&&world->visible&&settings->visible);
   for(int i=0;i<6;++i){assert(routes[i]->visible&&routes[i]->rect.getWidth()==32&&routes[i]->rect.getHeight()==36&&!labels[i]->visible);}
   shape(200,100);assert(top->visible&&rail->visible&&top->rect==LLRect{}&&rail->rect==LLRect{});
   assert(!world->visible&&!settings->visible);
   for(int i=0;i<6;++i)assert(!routes[i]->visible&&!labels[i]->visible&&routes[i]->rect==LLRect{});
   shape(1024,768);assert(top->visible&&rail->visible&&brand->visible&&world->visible&&settings->visible);
   assert(world->rect==standardWorld&&routes[0]->rect==standardRoute&&!routes[0]->enabled&&routes[2]->toggled);
   for(int i=0;i<6;++i)assert(routes[i]->visible&&labels[i]->visible);
   top->visible=false;rail->visible=false;shape(0,0);shape(1920,1080);
   assert(!top->visible&&!rail->visible&&!routes[0]->enabled&&routes[2]->toggled);
 }
 std::cout<<"Workspace chrome geometry: "<<grid<<" compact, "<<standard<<" standard, "<<unsupported<<" unsupported; actual reshape helper PASS\n";
}
'''
with tempfile.TemporaryDirectory() as d:
    cpp=Path(d)/'chrome.cpp';exe=Path(d)/'chrome'
    cpp.write_text(fixture+actual+scenarios)
    subprocess.run(['c++','-std=c++20','-Wall','-Wextra','-Werror','-I',str(ROOT/'indra/llcommon'),str(cpp),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
