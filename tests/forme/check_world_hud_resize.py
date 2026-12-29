#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Compile the actual World HUD layout against a synthetic view tree."""
from pathlib import Path
import subprocess
import tempfile
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]
VIEW = ROOT / 'indra/newview'
source = (VIEW / 'llviewerwindow.cpp').read_text()
start = source.index('static void layoutWorldPanels(')
# Keep this fixture limited to the HUD layout function. Region admission
# helpers live later in the same translation unit and have separate tests.
end = source.index('enum class ForMeHudRegionState', start)
actual = source[start:end]
xml = ET.parse(VIEW / 'skins/default/xui/en/panel_forme_inworld_hud.xml').getroot()
expected = {'forme_hud_action_panel', 'forme_hud_action_dock', 'forme_hud_navigation',
            'forme_hud_minimap_panel', 'forme_hud_chat', 'forme_hud_region_strip', 'forme_hud_tools'}
assert {n.get('name') for n in xml} == expected
for name in ('forme_hud_action_dock', 'forme_hud_tools'):
    assert xml.find(f"./panel[@name='{name}']").get('visible', 'true') == 'true'
for name in ('forme_hud_action_panel', 'forme_hud_minimap_panel', 'forme_hud_navigation'):
    assert xml.find(f"./panel[@name='{name}']").get('visible') == 'false'
fixture = r'''
#include "formehudlayout.h"
#include <cassert>
#include <iostream>
#include <map>
#include <string>
#include <string_view>
#include <vector>
using S32=int;
struct LLRect {
    S32 mLeft=0,mTop=0,mRight=0,mBottom=0;
    LLRect()=default;
    LLRect(S32 l,S32 t,S32 r,S32 b):mLeft(l),mTop(t),mRight(r),mBottom(b){}
    bool operator==(const LLRect&) const=default;
};
struct LLView {
    std::string name; LLView* parent=nullptr; bool visible=true;
    LLRect rect; int shapes=0;
    std::map<std::string,LLView*,std::less<>> children;
    virtual ~LLView()=default;
    LLView* findChildView(std::string_view n,bool recurse)const{
        assert(!recurse);auto i=children.find(n);return i==children.end()?nullptr:i->second;
    }
    template<class T>T* findChild(std::string_view n,bool recurse)const{return dynamic_cast<T*>(findChildView(n,recurse));}
    void attach(LLView* child,const char* n){child->name=n;child->parent=this;children[n]=child;}
    std::string getName()const{return name;}
    LLRect getRect()const{return rect;}
    bool getVisible()const{return visible;}
    bool isInVisibleChain()const{return visible&&(!parent||parent->isInVisibleChain());}
    void setVisible(bool v){visible=v;}
    void setShape(const LLRect& r){rect=r;++shapes;}
};
struct LLPanel:LLView{};
'''
scenarios = r'''
int main(){
    LLPanel root,hud,drawer,dock,nav,mini,chat,strip,tools,page;
    LLView content;
    root.attach(&hud,"hud");root.attach(&content,"unrelated_content");
    hud.attach(&drawer,"forme_hud_action_panel");hud.attach(&dock,"forme_hud_action_dock");
    hud.attach(&nav,"forme_hud_navigation");hud.attach(&mini,"forme_hud_minimap_panel");
    hud.attach(&chat,"forme_hud_chat");hud.attach(&strip,"forme_hud_region_strip");hud.attach(&tools,"forme_hud_tools");
    drawer.attach(&page,"forme_hud_page_map");
    std::vector<LLView*> surfaces={&drawer,&dock,&nav,&mini,&chat,&strip,&tools};
    auto wide=[&](){
        // Simulate previously admitted surfaces; separate privacy refresh is not called by layout.
        drawer.visible=true;mini.visible=true;
        layoutWorldPanels(&hud,1280,720);
        assert(nav.visible&&dock.visible&&tools.visible&&chat.visible&&strip.visible);
        const auto a=ForMeHUD::approvedWorldDock(1280,720);
        assert(a.wide&&nav.rect==LLRect(a.navLeft,82,a.navLeft+a.navWidth,12));
        assert(dock.rect==LLRect(a.railLeft,a.railTop,a.railLeft+a.railWidth,a.railTop-a.railHeight));
        assert(tools.rect==LLRect(1100,708,1268,662));
    };
    wide();
    // Old exact function fails at this resize: visible nav retains wide rectangle.
    std::cout<<"Wide nav visible="<<nav.visible<<std::endl;
    layoutWorldPanels(&hud,319,720);
    std::cout<<"After width319 nav visible="<<nav.visible<<std::endl;
    assert(!nav.visible);
    int cases=0;
    for (auto [w,h]:std::vector<std::pair<int,int>>{{319,720},{1280,299},{319,299},{0,0},{-1,720},{1280,-1},{1,1}}){
        wide();
        std::vector<LLRect> rects;std::vector<int> shapes;
        for(auto* v:surfaces){rects.push_back(v->rect);shapes.push_back(v->shapes);}
        layoutWorldPanels(&hud,w,h);layoutWorldPanels(&hud,w,h);
        for(std::size_t i=0;i<surfaces.size();++i){auto* v=surfaces[i];assert(!v->visible&&v->rect==rects[i]&&v->shapes==shapes[i]);}
        assert(content.visible&&hud.visible&&!page.isInVisibleChain());
        layoutWorldPanels(&hud,320,300);
        auto l=ForMeHUD::world(320,300,false);
        assert(!drawer.visible&&!nav.visible&&!mini.visible&&dock.visible&&tools.visible);
        assert(chat.visible==l.showChat&&strip.visible==(l.stripWidth>=120));
        assert(dock.rect==LLRect(l.dockLeft,82,l.dockLeft+l.dockWidth,12));
        assert(tools.rect==LLRect(140,288,308,242));
        layoutWorldPanels(&hud,1280,720);
        assert(!drawer.visible&&nav.visible&&!mini.visible&&dock.visible&&tools.visible&&chat.visible&&strip.visible);
        assert(!page.isInVisibleChain());++cases;
    }
    hud.visible=false;layoutWorldPanels(&hud,319,720);layoutWorldPanels(&hud,1280,720);
    assert(!hud.visible&&!nav.isInVisibleChain()&&!dock.isInVisibleChain()&&!tools.isInVisibleChain());
    assert(root.visible&&content.visible);++cases;
    LLPanel empty;layoutWorldPanels(&empty,319,720);layoutWorldPanels(&empty,1280,720);
    layoutWorldPanels(nullptr,319,720);layoutWorldPanels(nullptr,1280,720);
    assert(empty.children.empty());++cases;
    std::cout<<"World HUD tiny resize: "<<cases<<" shrink/recovery/lifecycle cases passed\n";
}
'''
with tempfile.TemporaryDirectory() as d:
    cpp=Path(d)/'resize.cpp'; exe=Path(d)/'resize'
    cpp.write_text(fixture+actual+scenarios)
    subprocess.run(['c++','-std=c++20','-Wall','-Wextra','-Werror','-I',str(ROOT/'indra/llcommon'),str(cpp),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
