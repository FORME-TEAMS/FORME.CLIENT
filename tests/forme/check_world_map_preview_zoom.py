#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Test isolated native map scale and authorized preview zoom using fake UI only."""
from pathlib import Path
import subprocess
import tempfile
import xml.etree.ElementTree as ET

ROOT=Path(__file__).resolve().parents[2]
VIEW=ROOT/'indra/newview'
net=(VIEW/'llnetmap.cpp').read_text()
header=(VIEW/'llnetmap.h').read_text()
window=(VIEW/'llviewerwindow.cpp').read_text()
assert 'independent_scale("independent_scale", false)' in header
assert 'mIndependentScale(p.independent_scale())' in net
assert '"ForMe.MapPreviewZoom", adjustForMeMapPreview);' in window
preview=window.split('static void refreshForMeMapPreview(',1)[1].split('static void adjustForMeMapPreview(',1)[0]
updater=window.split('static void updateForMeMap(',1)[1].split('static void openForMeAnimationInventory(',1)[0]
mini=updater.split('if (auto* mini = hud ?',1)[1].split('auto& search = formeRegionSearch();',1)[0]
for block,name in ((preview,'forme_local_map'),(mini,'forme_hud_minimap_live')):
    for token in ('params.name = "'+name+'";', 'params.independent_scale = true;',
                  'params.enabled = false;', 'params.tab_stop = false;',
                  'LLUICtrlFactory::create<LLNetMap>(params, host);'):
        assert block.count(token)==1
assert window.count('params.independent_scale = true;') == 2
assert updater.count('LLUICtrlFactory::create<LLNetMap>') == 1
assert updater.index('refreshForMeMapPreview(page);') < updater.index('auto& search = formeRegionSearch();')
# Region admission is centralized so the HUD strip, preview and minimap
# share one ordered connection/teleport/location-privacy decision.
context=window.split('static ForMeHudRegionContext formeHudRegionContext(',1)[1].split(
    'static const char* formeHudRegionStatus(',1)[0]
context_tokens = (
    'if (!show_location)', 'if (gDisconnected)',
    'LLStartUp::getStartupState() != STATE_STARTED',
    'gAgent.getTeleportState() != LLAgent::TELEPORT_NONE',
    'auto* region = gAgent.getRegion()',
    'if (region && !region->isAlive())',
    'if (!region || region->getName().empty())',
    'ForMeHudRegionState::Ready, region')
for earlier, later in zip(context_tokens, context_tokens[1:]):
    assert context.index(earlier) < context.index(later), (earlier, later)
assert 'formeHudRegionContext(canShowForMeMapLocation()).region' in mini
for token in ('hud->isInVisibleChain()', 'approved.wide',
              '(!drawer || !drawer->getVisible())',
              'LLWorld::instanceExists()', 'getAllowMinimap()',
              'LLViewerCamera::getInstance()', 'gMenuHolder'):
    assert token in mini
assert 'const bool ready = hud->isInVisibleChain() && approved.wide' in mini

xml=ET.parse(VIEW/'skins/default/xui/en/panel_forme_inworld_hud.xml').getroot()
cover=xml.find(".//panel[@name='forme_map_cover']")
assert cover.get('visible')=='false' and cover.get('mouse_opaque')=='true'
previous=0
for key in ('out','reset','in'):
    item=cover.find(f"./button[@name='forme_map_zoom_{key}']")
    assert item.find(f"button.commit_callback[@function='ForMe.MapPreviewZoom'][@parameter='{key}']") is not None
    left,width,top,height=map(int,(item.get('left'),item.get('width'),item.get('top'),item.get('height')))
    assert previous<=left and left+width<=120 and top+height<=120
    previous=left+width
constructor=net.split('LLNetMap::LLNetMap',1)[1].split('LLNetMap::~LLNetMap',1)[0].split('{',1)[1].rsplit('}',1)[0]
destructor=net.split('LLNetMap::~LLNetMap',1)[1].split('bool LLNetMap::postBuild',1)[0]
persist=next(s for s in destructor.splitlines() if 'gSavedSettings.setF32("MiniMapScale"' in s)
scale=net[net.index('void LLNetMap::setScale('):net.index('///////////////////////////////////////////////////////////////////////////////////',net.index('void LLNetMap::adjustPreviewScale('))]
sync=net[net.index('    if (!mIndependentScale && mScale != sScale)'):net.index('    // </FS:Ansariel>: Synchronize netmap scale',net.index('    if (!mIndependentScale && mScale != sScale)'))]
recreate=net[net.index('\nvoid LLNetMap::createObjectImage()'):net.index('void LLNetMap::createParcelImage()')]
region_context=window[window.index('enum class ForMeHudRegionState'):window.index('static const char* formeHudRegionStatus(')]
location_policy=window[window.index('static bool canShowForMeMapLocation('):window.index('static bool canInvokeForMeMapAction(')]
route=(window[window.index('static bool canShowForMeMapPreview('):window.index('static bool canInvokeForMeMapAction(')]
       + window[window.index('static void refreshForMeMapPreview('):window.index('// Local renderer recordings only;')])
for token in ('teleportVia','sendNamedRegionRequest','setBOOL','setF32'):
    assert token not in route
for token in ('setScale(mIndependentScale ? mScale : sScale);','if (!mIndependentScale) sScale = scale;','if (!mIndependentScale) gSavedSettings.setF32("MiniMapScale", sScale);'):
    assert token in net
fixture=r"""
#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>
#include <map>
#include <string>
using S32=int;using F32=float;
template<class T>T llclamp(T a,T lo,T hi){return std::clamp(a,lo,hi);}
template<class T>T llmax(T a,T b){return std::max(a,b);}
constexpr F32 REGION_WIDTH_METERS=256.f,DOT_SCALE=.75f,MIN_DOT_RADIUS=3.5f;
struct Rect{int width=500,height=122;int getWidth()const{return width;}int getHeight()const{return height;}};
struct LLView {
 LLView* parent=nullptr;bool visible=true,enabled=true;Rect rect;
 virtual ~LLView()=default;
 bool isInVisibleChain()const{return visible&&(!parent||parent->isInVisibleChain());}
 bool isInEnabledChain()const{return enabled&&(!parent||parent->isInEnabledChain());}
 Rect getRect()const{return rect;}
 Rect getLocalRect()const{return rect;}
 void setVisible(bool b){visible=b;}
};
struct MainPanel;
struct LLUICtrl:LLView{MainPanel* root=nullptr;template<class T>T* getParentByType(){return root;}};
struct LLPanel:LLView{
 std::map<std::string,LLView*> children;
 template<class T>T* findChild(const char* n,bool){auto i=children.find(n);return i==children.end()?nullptr:dynamic_cast<T*>(i->second);}
 LLView* findChildView(const char* n,bool){auto i=children.find(n);return i==children.end()?nullptr:i->second;}
};
struct MainPanel:LLPanel{};
struct Settings{
 int reads=0,writes=0;float saved=256;
 float getF32(const char*){++reads;return saved;}
 void setF32(const char*,float f){++writes;saved=f;}
 void setBOOL(const char*,bool){++writes;}
}gSavedSettings;
struct Region{bool alive=true;std::string name="fixture";bool isAlive()const{return alive;}const std::string& getName()const{return name;}};
using LLViewerRegion=Region;
struct LLAgent{enum{TELEPORT_NONE=0};int travel=0,reads=0;bool first=true;Region region;
 bool isFirstLogin(){return first;}int getTeleportState(){return travel;}Region* getRegion(){++reads;return &region;}}gAgent;
struct Image{int getWidth(){return 128;}};
struct ImagePtr{Image data;bool present=false;bool notNull(){return present;}Image* operator->(){return &data;}};
struct LLViewerTextureManager{static ImagePtr getLocalTexture(int,bool){return {};}};
struct LLNetMap:LLView{
 struct Params {std::string name;Rect rect;bool tab_stop=true,enabled=true,independent_scale=false;};
 static constexpr F32 MAP_SCALE_MIN=32,MAP_SCALE_FAR=32,MAP_SCALE_MEDIUM=128,MAP_SCALE_CLOSE=256,MAP_SCALE_MAX=4096;
 static inline F32 sScale=0;F32 mScale=MAP_SCALE_MEDIUM;bool mIndependentScale;
 F32 mCurPan=0,mObjectMapTPM=0,mObjectMapPixels=0,mPixelsPerMeter=0,mDotRadius=0;
 bool mUpdateObjectImage=false,mUpdateParcelImage=false;ImagePtr mObjectImagep;struct Raw{int get(){return 0;}} mObjectRawImagep;
 LLNetMap(bool independent):mIndependentScale(independent){initialize();}
 void initialize();void persist();void setScale(F32);void adjustPreviewScale(S32);void syncDraw();void createObjectImage();
 bool createImage(Raw&){return false;}
};
struct LLViewerCamera{static inline bool ready=true;static bool getInstance(){return ready;}};
bool gMenuHolder=true;
struct LLUICtrlFactory{
 static inline LLNetMap* instance=nullptr;static inline int creates=0;
 template<class T>static void create(const LLNetMap::Params& p,LLPanel* host){
   ++creates;assert(p.name=="forme_local_map"&&!p.tab_stop&&!p.enabled&&p.independent_scale);
   if(instance){instance->parent=host;instance->enabled=p.enabled;host->children[p.name]=instance;}
 }
};
struct LLSD{std::string s;std::string asString()const{return s;}};
struct Focus{bool locked=false;bool focusLocked(){return locked;}}gFocusMgr;
bool gDisconnected=false;enum{STATE_STARTED=2};struct LLStartUp{static inline int state=STATE_STARTED;static int getStartupState(){return state;}};
struct RlvActions{static inline bool allowed=true;static bool canShowLocation(){return allowed;}};
enum{RLV_BHVR_SHOWMINIMAP,RLV_BHVR_SHOWWORLDMAP};
struct Rlv{bool mini=false,world=false;bool hasBehaviour(int n){return n==RLV_BHVR_SHOWMINIMAP?mini:world;}}gRlvHandler;
struct LLWorld{static inline bool exists=true;bool allowed=true;static bool instanceExists(){return exists;}static LLWorld* getInstance(){static LLWorld w;return &w;}bool getAllowMinimap(){return allowed;}};
"""
scenarios=r"""
int main(){
 LLNetMap standard(false);assert(standard.mScale==256&&LLNetMap::sScale==256&&gSavedSettings.reads==1&&gSavedSettings.writes==1);
 LLNetMap preview(true);assert(preview.mScale==128&&LLNetMap::sScale==256&&gSavedSettings.reads==1&&gSavedSettings.writes==1);
 preview.adjustPreviewScale(-1);assert(preview.mScale==32&&LLNetMap::sScale==256);
 preview.adjustPreviewScale(-1);assert(preview.mScale==32);
 preview.adjustPreviewScale(1);assert(preview.mScale==128);
 preview.adjustPreviewScale(1);assert(preview.mScale==256);
 preview.adjustPreviewScale(1);assert(preview.mScale==256);
 preview.adjustPreviewScale(7);assert(preview.mScale==256);
 preview.adjustPreviewScale(0);assert(preview.mScale==128);
 standard.adjustPreviewScale(-1);assert(standard.mScale==256);
 standard.setScale(512);assert(LLNetMap::sScale==512);
 preview.syncDraw();preview.createObjectImage();assert(preview.mScale==128&&LLNetMap::sScale==512);
 preview.persist();assert(gSavedSettings.writes==1);
 standard.persist();assert(gSavedSettings.writes==2&&gSavedSettings.saved==512);
 LLNetMap normal2(false);standard.setScale(700);normal2.syncDraw();normal2.createObjectImage();assert(normal2.mScale==700&&LLNetMap::sScale==700);
 MainPanel root;LLPanel hud,drawer,page,cover,host;LLUICtrl out,reset,in,other;
 root.children["forme_inworld_hud"]=&hud;hud.parent=&root;hud.children["forme_hud_action_panel"]=&drawer;drawer.parent=&hud;
 drawer.children["forme_hud_page_map"]=&page;page.parent=&drawer;
 page.children["forme_map_cover"]=&cover;page.children["forme_local_map_host"]=&host;cover.parent=host.parent=&page;
 cover.children["forme_map_zoom_out"]=&out;cover.children["forme_map_zoom_reset"]=&reset;cover.children["forme_map_zoom_in"]=&in;
 out.parent=reset.parent=in.parent=other.parent=&cover;out.root=reset.root=in.root=other.root=&root;
 host.children["forme_local_map"]=&preview;preview.parent=&host;preview.enabled=false;
 auto deny=[&](LLUICtrl* c,const char* key){auto old=preview.mScale;adjustForMeMapPreview(c,LLSD{key});assert(preview.mScale==old);};
 deny(nullptr,"out");deny(&other,"out");deny(&out,"in");deny(&out,"bad");
 for(auto* v:std::vector<LLView*>{&root,&hud,&drawer,&page,&cover,&out}){
   v->visible=false;deny(&out,"out");v->visible=true;v->enabled=false;deny(&out,"out");v->enabled=true;
 }
 host.visible=false;deny(&out,"out");host.visible=true;
 preview.visible=false;deny(&out,"out");preview.visible=true;
 page.rect.width=459;deny(&out,"out");page.rect.width=460;
 gFocusMgr.locked=true;deny(&out,"out");gFocusMgr.locked=false;
 gDisconnected=true;deny(&out,"out");gDisconnected=false;
 LLStartUp::state=0;deny(&out,"out");LLStartUp::state=STATE_STARTED;
 gAgent.travel=1;deny(&out,"out");gAgent.travel=0;
 auto reads=gAgent.reads;RlvActions::allowed=false;deny(&out,"out");RlvActions::allowed=true;
 gRlvHandler.mini=true;deny(&out,"out");gRlvHandler.mini=false;gRlvHandler.world=true;deny(&out,"out");gRlvHandler.world=false;
 LLWorld::getInstance()->allowed=false;deny(&out,"out");LLWorld::getInstance()->allowed=true;assert(gAgent.reads==reads);
 gAgent.region.alive=false;deny(&out,"out");gAgent.region.alive=true;
 host.children.clear();deny(&out,"out");host.children["forme_local_map"]=&preview;
 adjustForMeMapPreview(&out,LLSD{"out"});assert(preview.mScale==32);
 adjustForMeMapPreview(&in,LLSD{"in"});assert(preview.mScale==128);
 adjustForMeMapPreview(&in,LLSD{"in"});assert(preview.mScale==256);
 adjustForMeMapPreview(&reset,LLSD{"reset"});assert(preview.mScale==128&&LLNetMap::sScale==700);
 // Actual view lifecycle: missing map, refusal, successful creation, reuse,
 // unavailable transition and restoration. Legacy location/query are not called.
 host.children.clear();LLUICtrlFactory::instance=nullptr;
 refreshForMeMapPreview(&page);assert(!host.visible&&!cover.visible&&LLUICtrlFactory::creates==1);
 LLUICtrlFactory::instance=&preview;
 auto denyRefresh=[&](){auto r=gAgent.reads,n=LLUICtrlFactory::creates;refreshForMeMapPreview(&page);
   assert(!host.visible&&!cover.visible&&gAgent.reads==r&&LLUICtrlFactory::creates==n);};
 gDisconnected=true;denyRefresh();gDisconnected=false;
 LLStartUp::state=0;denyRefresh();LLStartUp::state=STATE_STARTED;
 gAgent.travel=1;denyRefresh();gAgent.travel=0;
 RlvActions::allowed=false;denyRefresh();RlvActions::allowed=true;
 gRlvHandler.mini=true;denyRefresh();gRlvHandler.mini=false;
 gRlvHandler.world=true;denyRefresh();gRlvHandler.world=false;
 LLWorld::getInstance()->allowed=false;denyRefresh();LLWorld::getInstance()->allowed=true;
 LLWorld::exists=false;denyRefresh();LLWorld::exists=true;
 page.rect.width=459;denyRefresh();page.rect.width=460;
 hud.visible=false;denyRefresh();hud.visible=true;
 gAgent.region.alive=false;refreshForMeMapPreview(&page);assert(!host.visible&&!cover.visible&&LLUICtrlFactory::creates==1);gAgent.region.alive=true;
 LLViewerCamera::ready=false;refreshForMeMapPreview(&page);assert(!host.visible&&!cover.visible&&LLUICtrlFactory::creates==1);LLViewerCamera::ready=true;
 gMenuHolder=false;refreshForMeMapPreview(&page);assert(!host.visible&&!cover.visible&&LLUICtrlFactory::creates==1);gMenuHolder=true;
 refreshForMeMapPreview(&page);assert(host.visible&&cover.visible&&LLUICtrlFactory::creates==2);
 refreshForMeMapPreview(&page);assert(host.visible&&cover.visible&&LLUICtrlFactory::creates==2);
 gDisconnected=true;denyRefresh();gDisconnected=false;
 refreshForMeMapPreview(&page);assert(host.visible&&cover.visible&&LLUICtrlFactory::creates==2);
 page.children.erase("forme_map_cover");refreshForMeMapPreview(&page);assert(!host.visible);
 std::cout<<"World map preview zoom: native default parity, isolation, three bounded levels and route admission passed\n";
}
"""
fixture=fixture.replace('#include <string>','#include <string>\n#include <vector>')
with tempfile.TemporaryDirectory() as d:
    cpp=Path(d)/'map.cpp';exe=Path(d)/'map'
    cpp.write_text(fixture+'\nvoid LLNetMap::initialize(){'+constructor+'}\nvoid LLNetMap::persist(){'+persist+'}\nvoid LLNetMap::syncDraw(){'+sync+'}\n'+scale+recreate+region_context+location_policy+route+scenarios)
    subprocess.run(['c++','-std=c++20','-Wall','-Wextra','-Werror',str(cpp),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)

# Actual native object-layer admission/reset with a fake frame clock and upload
# counter. No GL, viewer, map content or user data is accessed.
import re
member=re.search(r'^    LLFrameTimer\s+mObjectMapTimer;[^\n]*$',header,re.M)
assert member and '#include "llframetimer.h"' in header
live=[line.strip() for line in net.splitlines() if not line.lstrip().startswith('//')]
assert 'static LLFrameTimer map_timer;' not in live
condition=next(line for line in live if 'if ( (s_fShowObjects) && ((mUpdateObjectImage)' in line)
reset=next(line for line in live if 'mObjectMapTimer.reset();' in line)
assert condition=='if ( (s_fShowObjects) && ((mUpdateObjectImage) || (mObjectMapTimer.getElapsedTimeF32() > 0.5f)) )'
assert net.index(condition)<net.index('gObjectList.renderObjectsForMap(*this);')<net.index(reset)
clock=r"""
#include <cassert>
#include <iostream>
struct LLFrameTimer {
 static inline float now=0;float start=now;
 float getElapsedTimeF32() const{return now-start;}
 void reset(){start=now;}
};
struct Map {
 bool mUpdateObjectImage=true,s_fShowObjects=true;int uploads=0;
"""+member.group(0)+r"""
 void draw(){
"""+condition+r""" {
 mUpdateObjectImage=false;++uploads;
"""+reset+r"""
 }}
};
int main(){
 Map a,b;a.draw();b.draw();assert(a.uploads==1&&b.uploads==1);
 for(int i=1;i<=5;++i){LLFrameTimer::now=float(i);a.draw();b.draw();}
 assert(a.uploads==6&&b.uploads==6);
 LLFrameTimer::now=5.5f;a.draw();b.draw();assert(a.uploads==6&&b.uploads==6);
 LLFrameTimer::now=5.75f;b.draw();a.draw();assert(a.uploads==7&&b.uploads==7);
 a.mUpdateObjectImage=true;a.draw();b.draw();assert(a.uploads==8&&b.uploads==7);
 b.s_fShowObjects=false;b.mUpdateObjectImage=true;LLFrameTimer::now=9;b.draw();
 assert(b.uploads==7&&b.mUpdateObjectImage);b.s_fShowObjects=true;b.draw();
 assert(b.uploads==8&&!b.mUpdateObjectImage);
 Map c;c.draw();assert(c.uploads==1);a.draw();assert(a.uploads==9);
 std::cout<<"World minimap object-layer per-instance clock: independent cadence, dirty, disabled and fresh map passed\n";
}
"""
with tempfile.TemporaryDirectory() as d:
    cpp=Path(d)/'clock.cpp';exe=Path(d)/'clock';cpp.write_text(clock)
    subprocess.run(['c++','-std=c++20','-Wall','-Wextra','-Werror',str(cpp),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
