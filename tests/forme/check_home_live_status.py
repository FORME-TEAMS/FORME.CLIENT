#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Compile the actual Home status refresh with synthetic local viewer states."""
from pathlib import Path
import subprocess
import tempfile
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]
VIEW = ROOT / 'indra/newview'
source = (VIEW / 'llviewerwindow.cpp').read_text()
xml = ET.parse(VIEW / 'skins/default/xui/en/panel_forme_home_page.xml').getroot()
strings = {node.get('name'): node.text for node in xml.findall('panel.string')}
assert strings == {'home_region_unknown': 'Регион: —', 'home_region_named': 'Регион: [REGION]',
                   'home_connection_transition': 'Связь: переход', 'home_connection_region_alive': 'Связь: регион доступен',
                   'home_connection_unknown': 'Связь: —'}
assert xml.find(".//*[@name='workspace_home_online']").text == '●  Онлайн: —'
for name, key in [('workspace_home_regions', 'home_region_unknown'), ('workspace_home_account', 'home_connection_unknown')]:
    node = xml.find(f".//*[@name='{name}']")
    assert node.text == strings[key] and node.get('use_ellipses') == 'true'
start = source.index('static void updateForMeHomeStatus(')
end = source.index('void MainPanel::reshape(', start)
actual = source[start:end]
fixture = r'''
#include <cassert>
#include <iostream>
#include <map>
#include <string>
#include <type_traits>
using std::string;
struct LLStringUtil { using format_map_t = std::map<string,string>; };
struct LLTextBox { string text; int writes=0; const string& getText() const { return text; }
    void setText(const string& value) {text=value; ++writes;} };
struct LLView {
    LLView* parent=nullptr; bool visible=true;
    bool isInVisibleChain() const {return visible && (!parent || parent->isInVisibleChain());}
    bool getVisible() const {return visible;}
    void setVisible(bool value){visible=value;}
};
struct LLPanel : LLView {
    LLPanel* child=nullptr; LLTextBox *region=nullptr,*connection=nullptr;
    std::map<string,LLView*> views;
    LLView* findChildView(const char* name,bool){auto i=views.find(name);return i==views.end()?nullptr:i->second;}
    template<class T> T* findChild(const char* name, bool) {
        if constexpr(std::is_same_v<T,LLPanel>) return child;
        else return string(name)=="workspace_home_regions" ? region : connection;
    }
    string getString(const string& key) const {return key;}
    string getString(const string& key,const LLStringUtil::format_map_t& args) const {return key+":"+args.at("[REGION]");}
    void draw() {++draws;} int draws=0;
};
struct MainPanel : LLPanel {void draw();};
enum {STATE_WORLD_INIT=1,STATE_STARTED=2};
bool gDisconnected=false;
struct LLStartUp {static inline int state=0; static int getStartupState(){return state;}};
struct FakeRegion {bool alive=true; string name="Synthetic A"; mutable int nameReads=0;
    bool isAlive()const{return alive;} const string& getName() const {++nameReads;return name;}};
struct LLAgent {enum {TELEPORT_NONE=0}; int teleport=0; FakeRegion* region=nullptr; int reads=0;
    int getTeleportState() const{return teleport;} FakeRegion* getRegion(){++reads;return region;}} gAgent;
struct RlvActions { static inline bool allowed=true; static bool canShowLocation(){return allowed;} };
static void updateForMeMap(MainPanel*,const string&) {}
'''
scenarios = r'''
int main(){
 MainPanel root; LLPanel home,strip; LLTextBox name,status;
 LLView host,topbar,sidebar,hud; home.parent=&host; strip.parent=&home;
 root.views={{"workspace_content_host",&host},{"forme_workspace_topbar",&topbar},{"forme_workspace_sidebar",&sidebar},{"forme_inworld_hud",&hud}};
 FakeRegion first,second{true,"Synthetic B"};
 root.draw(); assert(root.draws==1);
 assert(!host.visible&&!topbar.visible&&!sidebar.visible&&!hud.visible);
 root.child=&home; root.draw();
 home.child=&strip; strip.region=&name; strip.connection=&status;
 auto expect=[&](const string& a,const string& b){root.draw();assert(name.text==a&&status.text==b);};
 gAgent.region=&first;
 expect("home_region_unknown","home_connection_unknown"); assert(gAgent.reads==0);
 LLStartUp::state=STATE_WORLD_INIT; host.setVisible(true);
 expect("home_region_unknown","home_connection_unknown"); assert(host.visible&&gAgent.reads==0);
 LLStartUp::state=STATE_STARTED;
 expect("home_region_named:Synthetic A","home_connection_region_alive");
 const int writes=name.writes; root.draw(); assert(name.writes==writes);
 RlvActions::allowed=false; const int reads=first.nameReads;
 expect("home_region_unknown","home_connection_region_alive"); assert(first.nameReads==reads);
 RlvActions::allowed=true; first.alive=false;
 expect("home_region_unknown","home_connection_unknown"); assert(first.nameReads==reads);
 first.alive=true; gAgent.teleport=1; int calls=gAgent.reads;
 expect("home_region_unknown","home_connection_transition"); assert(gAgent.reads==calls);
 gAgent.teleport=0; gAgent.region=&second;
 expect("home_region_named:Synthetic B","home_connection_region_alive");
 strip.visible=false; calls=gAgent.reads;
 expect("home_region_unknown","home_connection_unknown"); assert(gAgent.reads==calls);
 strip.visible=true; expect("home_region_named:Synthetic B","home_connection_region_alive");
 gDisconnected=true; calls=gAgent.reads;
 expect("home_region_unknown","home_connection_unknown"); assert(gAgent.reads==calls);
 gDisconnected=false; expect("home_region_named:Synthetic B","home_connection_region_alive");
 second.name.clear(); expect("home_region_unknown","home_connection_region_alive");
 gAgent.region=nullptr; expect("home_region_unknown","home_connection_unknown");
 LLStartUp::state=0; gAgent.region=&first;
 expect("home_region_unknown","home_connection_unknown"); assert(!host.visible);
 strip.region=nullptr; strip.connection=nullptr; root.draw();
 std::cout<<"Home local status: startup, live, privacy, dead region, crossing, hidden/reopen and logout passed\n";
}
'''
with tempfile.TemporaryDirectory() as directory:
    cpp = Path(directory) / 'status.cpp'; exe = Path(directory) / 'status'
    cpp.write_text(fixture + actual + scenarios)
    subprocess.run(['c++', '-std=c++20', '-Wall', '-Wextra', '-Werror', str(cpp), '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
