#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Run the real weather lifecycle/source bodies with explicit HTTP/audio/timer stand-ins."""
from pathlib import Path
import subprocess
import tempfile

ROOT=Path(__file__).resolve().parents[2]
VIEW=ROOT/'indra/newview'
src=(VIEW/'llstatusbar.cpp').read_text()
header=(VIEW/'llstatusbar.h').read_text()
agent=(VIEW/'llagent.cpp').read_text()
agent_header=(VIEW/'llagent.h').read_text()
region=(VIEW/'llviewerregion.cpp').read_text()
assert 'const LLUUID&   getSessionID() const' in agent_header
assert 'LLCoreHttpUtil::HttpCoroutineAdapter::callbackHttpGet(url, gAgent.getAgentPolicy(), cbSuccess, cbFailure);' in region
assert 'url = getCapability(capName);' in region
assert 'static void invalidateRegionWeather();' in header
assert 'static RegionWeatherEffects updateRegionWeatherEffects();' in header
assert 'static std::string regionWeatherCondition(const LLUUID& region_id);' in header
start=src.index('namespace\n{\n    struct WeatherIdentity')
state=src[start:src.index('S32 STATUS_BAR_HEIGHT',start)]
begin=src.index('void LLStatusBar::buildLocationString(')
bodies=src[begin:src.index('void LLStatusBar::setParcelInfoText(',begin)]
decl=header[header.index('    struct RegionWeatherEffects'):header.index('    LLStatusBar(const LLRect& rect )')]
# Execute the actual region/teleport change snippets around the state assignments;
# legacy unrelated coordinate, inventory, UI and transport work are not simulated.
region_start=agent.index('void LLAgent::setRegion(')
region_end=agent.index('LLViewerRegion *LLAgent::getRegion()',region_start)
region_body=agent[region_start:region_end]
region_decl=region_body[region_body.index('    const bool region_changed'):region_body.index('    if (region_changed)')]
region_commit=region_body[region_body.index('    mRegionp = regionp;'):region_body.index('    // TODO - most')]
assert region_body.index('LLStatusBar::invalidateRegionWeather();') < region_body.index('mRegionChangedSignal();')
tele_start=agent.index('void LLAgent::setTeleportState(')
tele_end=agent.index('// <FS:Ansariel> FIRE-12148:',tele_start)
tele_body=agent[tele_start:tele_end]
tele_decl=tele_body[tele_body.index('    const bool teleport_changed'):tele_body.index('    if (teleport_changed)')]
tele_commit=tele_body[tele_body.index('    mTeleportState = state;'):tele_body.index('    // <FS:PP> Speed optimisation')]
hooks='void LLAgent::setRegion(LLViewerRegion* regionp) {\n'+region_decl+region_commit+'}\n'
hooks+='void LLAgent::setTeleportState(ETeleportState state) {\n'+tele_decl+tele_commit+'}\n'
fixture=r'''
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <functional>
#include <iostream>
#include <map>
#include <string>
#include <utility>
#include <vector>
using U64=std::uint64_t;
using F32=float;using F64=double;
template<class T> T llclamp(T x,T a,T b){return std::clamp(x,a,b);}
struct LLUUID{std::string value;bool operator==(const LLUUID&)const=default;
 bool notNull()const{return !value.empty();}bool isNull()const{return value.empty();}void setNull(){value.clear();}};
struct LLSD{
 std::map<std::string,LLSD> fields;std::string str;F64 real=0.;
 bool has(const char* key)const{return fields.count(key)!=0;}
 LLSD operator[](const char* key)const{auto p=fields.find(key);return p==fields.end()?LLSD{}:p->second;}
 LLSD& operator[](const char* key){return fields[key];}
 std::string asString()const{return str;}F64 asReal()const{return real;}LLUUID asUUID()const{return {str};}
};
double now=0;
struct LLFrameTimer{double origin=now;F32 getElapsedTimeF32()const{return static_cast<F32>(now-origin);}void reset(){origin=now;}};
using Callback=std::function<void(const LLSD&)>;
struct Pending{Callback success,failure;LLUUID region;};
std::vector<Pending> pending;
int attempts=0;
struct LLViewerRegion{
 LLUUID id;std::string cap;bool alive=true,dispatch=true,caps_ready=true;
 bool isAlive()const{return alive;}bool capabilitiesReceived()const{return caps_ready;}const LLUUID& getRegionID()const{return id;}
 std::string getCapability(const std::string& name)const{assert(caps_ready&&name=="ForMeWeather");return cap;}
 bool requestGetCapability(const std::string& name,Callback ok,Callback fail){
   assert(name=="ForMeWeather");++attempts;
   if(!dispatch)return false;
   pending.push_back({std::move(ok),std::move(fail),id});return true;
 }
};
struct LLAgent{
 enum ETeleportState{TELEPORT_NONE,TELEPORT_MOVING};
 LLViewerRegion* mRegionp=nullptr;ETeleportState mTeleportState=TELEPORT_NONE;LLUUID session{"session-1"},id{"agent"};
 LLViewerRegion* getRegion()const{return mRegionp;}const LLUUID& getSessionID()const{return session;}
 const LLUUID& getID()const{return id;}ETeleportState getTeleportState()const{return mTeleportState;}
 void setRegion(LLViewerRegion*);void setTeleportState(ETeleportState);
}gAgent;
bool gDisconnected=false;
struct LLAgentUI{enum ELocationFormat{LOCATION_FORMAT_V1,LOCATION_FORMAT_V1_NO_COORDS};
 static bool buildLocationString(std::string& out,ELocationFormat){out="position";return true;}};
struct LLAudioEngine{enum{AUDIO_TYPE_SFX};int preloads=0,triggers=0;LLUUID last;
 void preloadSound(const LLUUID& id){assert(id.notNull());++preloads;}
 void triggerSound(const LLUUID& id,const LLUUID&,float gain,int type){assert(gain==.6f&&type==AUDIO_TYPE_SFX);last=id;++triggers;}
}audio,*gAudiop=&audio;
class LLStatusBar{public:void buildLocationString(std::string&,bool);
 std::string getString(const std::string& key){return key;}
'''
scenarios=r'''
int main(){
 LLStatusBar status;LLViewerRegion a{{"A"},"shared"},b{{"B"},"shared"};std::string label;
 auto poll=[](){return LLStatusBar::updateRegionWeatherEffects();};
 auto cond=[](const LLUUID& id){return LLStatusBar::regionWeatherCondition(id);};
 auto zero=[](const LLStatusBar::RegionWeatherEffects& v){return v.rain==0&&v.snow==0&&v.fog==0&&v.cloud==0&&v.lightning==0;};
 auto latest=[](){assert(!pending.empty());return pending.size()-1;};
 auto payload=[](const std::string& condition){LLSD d;d["condition"].str=condition;d["rain"].real=.9;d["fog"].real=.3;d["cloud"].real=.6;d["lightning_delay"].real=1.5;d["lightning_event"].str="e";d["thunder_sound"].str="thunder";return d;};
 auto rain=payload("rain"),snow=payload("snow");snow["rain"].real=0.;snow["snow"].real=.8;
 auto read_label=[&]{status.buildLocationString(label,false);return label;};
 assert(zero(poll())&&attempts==0);
 gAgent.setRegion(&a);a.caps_ready=false;
 assert(zero(poll())&&attempts==0&&cond(a.id).empty()&&read_label().find("forme_weather_")==std::string::npos);
 a.caps_ready=true;assert(zero(poll())&&attempts==1);auto a0=latest();
 pending[a0].success(rain);assert(cond(a.id)=="rain"&&audio.preloads==1);
 assert(read_label().find("forme_weather_rain")!=std::string::npos);
 now+=1.5;auto half=poll();assert(std::abs(half.rain-.45f)<1e-6&&half.lightning>.13f);
 now+=1.3;poll();assert(audio.triggers==1);poll();assert(audio.triggers==1);
 now+=1;assert(std::abs(poll().rain-.9f)<1e-6&&attempts==1);
 // Same pointer duplicate is not an invalidation. Same URL, different region is.
 gAgent.setRegion(&a);assert(cond(a.id)=="rain");poll();assert(attempts==1);
 gAgent.setRegion(&b);assert(cond(b.id).empty()&&cond(a.id).empty());
 assert(read_label().find("forme_weather_")==std::string::npos);
 int loads=audio.preloads;
 pending[a0].success(rain);pending[a0].failure(LLSD{});assert(audio.preloads==loads);
 assert(zero(poll())&&attempts==2);auto b0=latest();
 pending[b0].success(snow);assert(cond(b.id)=="snow");
 pending[a0].failure(LLSD{});assert(cond(b.id)=="snow");
 now+=3;assert(std::abs(poll().snow-.8f)<1e-6&&poll().rain==0);
 // A -> B -> A without a rendering poll still retires all earlier tokens.
 gAgent.setRegion(&a);assert(zero(poll())&&attempts==3);auto a1=latest();
 gAgent.setRegion(&b);gAgent.setRegion(&a);
 loads=audio.preloads;pending[a1].success(rain);pending[a1].failure(LLSD{});
 assert(cond(a.id).empty()&&audio.preloads==loads&&zero(poll())&&attempts==4);
 auto a2=latest();pending[a2].success(rain);assert(cond(a.id)=="rain");
 // Capability replacement and session change are checked before any poll.
 a.cap="new";loads=audio.preloads;pending[a2].success(snow);assert(cond(a.id).empty()&&audio.preloads==loads);
 assert(zero(poll())&&attempts==5);auto cap=latest();pending[cap].success(snow);assert(cond(a.id)=="snow");
 gAgent.session={"session-2"};pending[cap].failure(LLSD{});assert(cond(a.id).empty());
 assert(zero(poll())&&attempts==6);auto session=latest();pending[session].success(rain);
 // Teleport begins and ends before rendering. No weather poll while moving.
 gAgent.setTeleportState(LLAgent::TELEPORT_MOVING);loads=audio.preloads;
 pending[session].success(snow);assert(cond(a.id).empty()&&zero(poll())&&attempts==6&&audio.preloads==loads);
 gAgent.setTeleportState(LLAgent::TELEPORT_NONE);assert(zero(poll())&&attempts==7);auto tp=latest();
 pending[session].failure(LLSD{});pending[tp].success(rain);assert(cond(a.id)=="rain");
 // Failed transport dispatch clears current data once and does not retry per frame.
 now+=15;a.dispatch=false;assert(zero(poll())&&attempts==8&&cond(a.id).empty());
 poll();assert(attempts==8);now+=14.9;poll();assert(attempts==8);
 now+=.2;a.dispatch=true;poll();assert(attempts==9);auto req=latest();
 pending[tp].success(snow);assert(cond(a.id).empty());
 pending[req].success(rain);assert(cond(a.id)=="rain");
 // Current failure clears; older completion can't change the state.
 now+=15;poll();assert(attempts==10);auto fail=latest();pending[fail].failure(LLSD{});
 pending[req].success(rain);assert(zero(poll())&&cond(a.id).empty()&&attempts==10);
 now+=15;poll();assert(attempts==11);auto disconnected=latest();pending[disconnected].success(rain);
 gDisconnected=true;loads=audio.preloads;pending[disconnected].success(snow);
 assert(cond(a.id).empty()&&zero(poll())&&attempts==11&&audio.preloads==loads);
 gDisconnected=false;a.alive=false;assert(zero(poll())&&attempts==11);
 a.alive=true;a.cap.clear();assert(zero(poll())&&attempts==11);
 a.cap="restored";assert(zero(poll())&&attempts==12);
 auto restored=latest();pending[restored].success(rain);assert(cond(a.id)=="rain");
 a.caps_ready=false;loads=audio.preloads;pending[restored].success(snow);
 assert(cond(a.id).empty()&&zero(poll())&&attempts==12&&audio.preloads==loads);
 gAgent.mRegionp=nullptr;assert(cond(a.id).empty()&&zero(poll())&&attempts==12);
 std::cout<<"Native weather source: region/session/cap/teleport/disconnect, stale callbacks, cadence, interpolation/audio PASS\n";
}
'''
with tempfile.TemporaryDirectory() as d:
    cpp=Path(d)/'weather.cpp';exe=Path(d)/'weather'
    cpp.write_text(fixture+decl+'};\n'+state+bodies+hooks+scenarios)
    subprocess.run(['c++','-std=c++20','-Wall','-Wextra','-Werror',str(cpp),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
