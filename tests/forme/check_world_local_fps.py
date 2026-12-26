#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Exercise the actual local FPS aggregation and World HUD refresh with fake trace periods."""
from pathlib import Path
import subprocess
import tempfile
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]
VIEW = ROOT / 'indra/newview'
source = (VIEW / 'llviewerwindow.cpp').read_text()
hud = ET.parse(VIEW / 'skins/default/xui/en/panel_forme_inworld_hud.xml').getroot()
strip = hud.find(".//panel[@name='forme_hud_region_strip']")
fps = strip.find("./text[@name='forme_hud_local_fps']")
assert fps is not None and fps.text == 'FPS: —' and fps.get('visible') == 'false'
assert fps.get('use_ellipses') == 'true' and 'не FPS сервера' in fps.get('tool_tip')
assert hud.find(".//*[@name='forme_hud_region_presence']") is None
settings = ET.parse(VIEW / 'app_settings/settings.xml').getroot()
assert any(x.text == 'FSStatusBarShowFPS' for x in settings.iter('key'))
actual = source[source.index('static F64 sampleForMeWorldFps('):source.index('static void updateForMeMap(')]
assert 'updateForMeWorldFps(hud);' in source.split('static void updateForMeMap(',1)[1]
for secret in ('gInventory', 'getRegion(', 'send', 'setBOOL', 'SIM_FPS', 'getPeriodMedianPerSec'):
    assert secret not in actual
trace_header = (ROOT / 'indra/llcommon/lltracerecording.h').read_text()
assert 'auto getNumRecordedPeriods()' in trace_header
assert 'Recording& getPrevRecording(size_t offset);' in trace_header
assert 'getSum(const CountStatHandle<T>& stat)' in trace_header
assert 'LLTrace::get_frame_recording().nextPeriod();' in (VIEW / 'llappviewer.cpp').read_text()
assert 'add(LLStatViewer::FPS, 1);' in (VIEW / 'llviewerstats.cpp').read_text()
fixture = r"""
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <limits>
#include <map>
#include <memory>
#include <string>
#include <type_traits>
#include <vector>
using F64=double; using S32=int;
struct LLRect {
 int l,t,r,b;
 int getWidth() const{return r-l;}
 bool operator==(const LLRect&)const=default;
};
template<class T> struct LLHandle {
 std::weak_ptr<T*> token;
 T* get() const {auto owner=token.lock();return owner?*owner:nullptr;}
};
struct LLView {
 std::shared_ptr<LLView*> token=std::make_shared<LLView*>(this);
 LLHandle<LLView> getHandle(){return {token};}
 LLView* parent=nullptr; bool visible=true; LLRect rect{0,46,420,0};
 bool isInVisibleChain()const{return visible&&(!parent||parent->isInVisibleChain());}
 LLRect getRect()const{return rect;}
 void setShape(const LLRect& a){rect=a;}
 void setVisible(bool s){visible=s;}
 bool getVisible()const{return visible;}
};
struct LLTextBox:LLView {
 std::string text="FPS: —"; int writes=0;
 const std::string& getText()const{return text;}
 void setText(const std::string& s){text=s;++writes;}
};
struct LLPanel:LLView {
 std::map<std::string,LLView*> children;
 template<class T>T* findChild(const char* name,bool){auto i=children.find(name);return i==children.end()?nullptr:static_cast<T*>(i->second);}
 LLView* findChildView(const char* name,bool){auto i=children.find(name);return i==children.end()?nullptr:i->second;}
};
struct LLFrameTimer { static inline double now=0.;double start=now;void reset(){start=now;}float getElapsedTimeF32(){return static_cast<float>(now-start);} };
struct Settings {bool enabled=true;bool getBOOL(const char* s){assert(std::string(s)=="FSStatusBarShowFPS");return enabled;}}gSavedSettings;
bool gDisconnected=false;
enum{STATE_STARTED=2};struct LLStartUp {static inline int state=STATE_STARTED;static int getStartupState(){return state;}};
struct LLAgent {enum{TELEPORT_NONE=0};int state=0;int getTeleportState(){return state;}}gAgent;
struct LLStatViewer {static constexpr int FPS=42;};
struct Seconds {double v;double value()const{return v;}};
struct Period {double time,count;Seconds getDuration(){return {time};}double getSum(int s){assert(s==42);return count;}};
struct Recording {
 std::vector<Period> periods;int reads=0;
 size_t getNumRecordedPeriods(){return periods.size();}
 Period& getPrevRecording(size_t i){++reads;return periods.at(i-1);}
};
namespace LLTrace {Recording recorder;int calls=0;Recording& get_frame_recording(){++calls;return recorder;}}
std::string llformat(const char* fmt,double v){char buf[64];std::snprintf(buf,sizeof(buf),fmt,v);return buf;}
"""
scenarios = r"""
int main(){
 auto& r=LLTrace::recorder; const auto nan=std::numeric_limits<double>::quiet_NaN(), inf=std::numeric_limits<double>::infinity();
 assert(sampleForMeWorldFps(1)==0.);
 auto calls=LLTrace::calls;assert(sampleForMeWorldFps(nan)==0.&&sampleForMeWorldFps(inf)==0.&&sampleForMeWorldFps(0)==0.&&LLTrace::calls==calls);
 r.periods={{.25,10},{.5,20},{.5,1000}};assert(sampleForMeWorldFps(1)==40.);
 r.periods={{.25,5},{.5,25}};assert(sampleForMeWorldFps(1)==40.);
 r.periods={{0,5},{.5,1000}};assert(sampleForMeWorldFps(1)==0.);
 r.periods={{nan,5}};assert(sampleForMeWorldFps(1)==0.);
 r.periods={{.25,inf}};assert(sampleForMeWorldFps(1)==0.);
 r.periods={{.25,-1}};assert(sampleForMeWorldFps(1)==0.);
 r.periods={{.25,0}};assert(sampleForMeWorldFps(1)==0.);
 r.periods.assign(60,{.01,1});r.reads=0;assert(std::abs(sampleForMeWorldFps(1)-100.)<1e-8&&r.reads==50);
 r.periods={{.25,15},{.25,15}};
 LLPanel hud,strip; LLTextBox title,fps;strip.parent=&hud;title.parent=fps.parent=&strip;
 hud.children["forme_hud_region_strip"]=&strip;strip.children["forme_hud_region_name"]=&title;strip.children["forme_hud_local_fps"]=&fps;
 auto tick=[&](double dt){LLFrameTimer::now+=dt;updateForMeWorldFps(&hud);};
 calls=LLTrace::calls;
 tick(0);assert(fps.visible&&fps.text=="FPS: —"&&LLTrace::calls==calls);
 tick(.5);assert(LLTrace::calls==calls);
 tick(.5);assert(fps.text=="FPS: 60"&&LLTrace::calls==calls+1);
 tick(.5);assert(LLTrace::calls==calls+1);
 auto hidden=[&](){auto n=LLTrace::calls;tick(2);assert(!fps.visible&&fps.text=="FPS: —"&&LLTrace::calls==n);};
 auto restore=[&](){auto n=LLTrace::calls;tick(0);assert(fps.visible&&fps.text=="FPS: —"&&LLTrace::calls==n);tick(1);assert(fps.text=="FPS: 60"&&LLTrace::calls==n+1);};
 gSavedSettings.enabled=false;hidden();gSavedSettings.enabled=true;restore();
 gDisconnected=true;hidden();gDisconnected=false;restore();
 gAgent.state=1;hidden();gAgent.state=0;restore();
 LLStartUp::state=1;hidden();LLStartUp::state=STATE_STARTED;restore();
 hud.visible=false;hidden();hud.visible=true;restore();
 strip.visible=false;hidden();strip.visible=true;restore();
 for(int w=120;w<=420;++w){
   strip.rect.r=w;tick(0);
   assert(title.rect.l==14&&title.rect.r<=w-14);
   if(w>=280){assert(fps.visible&&fps.rect.r==w-14&&fps.rect.l-title.rect.r==12);}
   else{assert(!fps.visible&&title.rect.r==w-14);}
 }
 tick(1);assert(fps.text=="FPS: 60");
 r.periods.clear();tick(1);assert(fps.text=="FPS: —");
 r.periods={{.01,1000}};tick(1);assert(fps.text=="FPS: 9999+");
 // Replacing a HUD or its label resets the first-result wait, even if the
 // previous hierarchy was active at the last refresh.
 LLPanel new_hud,new_strip;LLTextBox new_title,new_fps;
 new_strip.parent=&new_hud;new_title.parent=new_fps.parent=&new_strip;
 new_hud.children["forme_hud_region_strip"]=&new_strip;
 new_strip.children["forme_hud_region_name"]=&new_title;
 new_strip.children["forme_hud_local_fps"]=&new_fps;
 new_fps.text="FPS: 123";
 calls=LLTrace::calls; updateForMeWorldFps(&new_hud);
 assert(new_fps.text=="FPS: —"&&LLTrace::calls==calls);
 LLFrameTimer::now+=1;updateForMeWorldFps(&new_hud);assert(new_fps.text=="FPS: 9999+");
 { LLTextBox replacement; replacement.parent=&new_strip; replacement.text="FPS: 777";
   new_strip.children["forme_hud_local_fps"]=&replacement;
   calls=LLTrace::calls;updateForMeWorldFps(&new_hud);
   assert(replacement.text=="FPS: —"&&LLTrace::calls==calls);
 }
 new_strip.children["forme_hud_local_fps"]=&new_fps;
 calls=LLTrace::calls;updateForMeWorldFps(&new_hud);
 assert(new_fps.text=="FPS: —"&&LLTrace::calls==calls);
 std::cout<<"World local FPS: bounded recorded periods, unavailable/stale states, throttle and 301 widths passed\n";
}
"""
with tempfile.TemporaryDirectory() as d:
    cpp=Path(d)/'fps.cpp';exe=Path(d)/'fps'
    cpp.write_text(fixture+actual+scenarios)
    subprocess.run(['c++','-std=c++20','-Wall','-Wextra','-Werror',str(cpp),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
