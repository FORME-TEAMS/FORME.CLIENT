#!/usr/bin/env python3
#  * @file
#  * @brief
#  *
#  * $LicenseInfo:firstyear=2026&license=viewerlgpl$
#  * Phoenix Firestorm Viewer Source Code
#  * Copyright (C) 2026, ForMe.World contributors.
#  *
#  * This library is free software; you can redistribute it and/or
#  * modify it under the terms of the GNU Lesser General Public
#  * License as published by the Free Software Foundation;
#  * version 2.1 of the License only.
#  *
#  * This library is distributed in the hope that it will be useful,
#  * but WITHOUT ANY WARRANTY; without even the implied warranty of
#  * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
#  * Lesser General Public License for more details.
#  *
#  * You should have received a copy of the GNU Lesser General Public
#  * License along with this library; if not, write to the Free Software
#  * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
#  *
#  * The Phoenix Firestorm Project, Inc., 1831 Oakwood Drive, Fairmont, Minnesota 56031-3225 USA
#  * http://www.firestormviewer.org
#  * $/LicenseInfo$
#
"""Check the shipped native map UI and the controls accessed by its C++ code."""
from pathlib import Path
import re
import struct
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]
BASE = ROOT / 'indra/newview/skins/default'
# Startup XML creates hidden controls before camera initialization.
netmap = (ROOT / 'indra/newview/llnetmap.cpp').read_text()
constructor = netmap.split('LLNetMap::LLNetMap', 1)[1].split('LLNetMap::~LLNetMap', 1)[0]
assert 'getCameraPositionGlobal' not in constructor and 'LLViewerCamera::' not in constructor
draw = netmap.split('void LLNetMap::draw()', 1)[1]
assert draw.index('!LLViewerCamera::instanceExists()') < draw.index('LLViewerCamera::getInstance()')
hud = ET.parse(BASE / 'xui/en/panel_forme_inworld_hud.xml')
assert hud.find('.//net_map') is None
assert hud.find(".//panel[@name='forme_local_map_host']").get('visible') == 'false'
window = (ROOT / 'indra/newview/llviewerwindow.cpp').read_text()
preview = window.split('static void refreshForMeMapPreview(', 1)[1].split('LLUICtrlFactory::create<LLNetMap>(params, host)', 1)
assert len(preview) == 2
assert 'const bool show = canShowForMeMapPreview(page)' in preview[0]
assert 'refreshForMeMapPreview(page);' in window.split('static void updateForMeMap(', 1)[1]
assert 'LLViewerCamera::getInstance() && gMenuHolder' in preview[0]
assert 'if (show && !host->findChildView("forme_local_map", false))' in preview[0]
source = (ROOT / 'indra/newview/llfloaterworldmap.cpp').read_text()
source = re.sub(r'/\*[\s\S]*?\*/|//[^\n]*', '', source)
request_cards = source.split('void LLFloaterWorldMap::loadRegionCards(', 1)[1].split(
    'void LLFloaterWorldMap::showRegionCards(', 1)[0]
assert 'LLURI::escape(mRegionCardQuery)' in request_cards, 'Region card requests must use the committed query'
assert re.search(r'mRegionCardQuery = value\.asString\(\);\s*loadRegionCards\(0\);', source), (
    'Committing a query must start it from the first page')
new_page = request_cards.split('if (!refresh)', 1)[1].split('const std::string url', 1)[0]
assert 'mRegionCardsHaveMore = false;' in new_page, 'A pending page must discard the previous page\'s continuation'
assert 'mRegionCardsPagePending = true;' in new_page
assert 'bind("forme_region_previous", [this] { changeRegionCardsPage(-1); });' in source
assert 'bind("forme_region_next", [this] { changeRegionCardsPage(1); });' in source
response = source.split('void LLFloaterWorldMap::showRegionCards(', 1)[1].split('void LLFloaterWorldMap::selectRegionCard(', 1)[0]
assert response.index('if (request_id != mRegionCardRequest)') < response.index('mRegionCardsPagePending = false;')
assert response.count('updateRegionCardPaging();') == 2
assert 'if (mRegionCardsMode && !mRegionCardsPagePending && mRegionCardRequest != 0' in source
wheel = source.split('bool LLFloaterWorldMap::handleScrollWheel(', 1)[1].split('void LLFloaterWorldMap::reshape(', 1)[0]
assert 'if (clicks > 0) changeRegionCardsPage(1);' in wheel
assert 'else if (clicks < 0) changeRegionCardsPage(-1);' in wheel
nav = hud.find(".//button[@name='forme_hud_nav_world']/button.commit_callback")
assert nav.get('function') == 'ForMe.Navigate' and nav.get('parameter') == 'locations'
catalog = hud.find(".//button[@name='forme_hud_catalog']/button.commit_callback")
assert catalog.get('function') == 'ForMe.Navigate' and catalog.get('parameter') == 'locations'
assert 'place(page, "forme_hud_catalog", pageWidth - 100, 100);' in window
assert 'place(page, "forme_hud_page_title", start, pageWidth - start - 110);' in window
for width in range(236, 501):
    start = 136 if width >= 460 else 0
    title_width = width - start - 110
    assert title_width > 0 and start + title_width < width - 100

route = window.split('if (route == "locations")', 1)[1].split('if (route == "messages")', 1)[0]
assert 'LLStartUp::getStartupState() == STATE_STARTED && !gDisconnected' in route
assert 'RlvActions::canShowLocation()' in route and 'RLV_BHVR_SHOWWORLDMAP' in route
assert 'LLFloaterReg::showInstance("world_map");' in route


textures = {el.get('name'): el.get('file_name') for el in ET.parse(BASE/'textures/textures.xml').getroot()}
expected_buttons = {
    'forme_region_close', 'forme_region_map', 'forme_region_cards',
    'forme_region_previous', 'forme_region_next',
    'forme_region_zoom_in', 'forme_region_zoom_out',
    'forme_region_detail_tp', 'forme_region_detail_copy',
    *(f'forme_region_details_{i}' for i in range(3))}

for skin in ('default', 'starlight', 'starlightcui'):
    root = ET.parse(ROOT/f'indra/newview/skins/{skin}/xui/en/floater_world_map.xml').getroot()
    names = {el.get('name') for el in root.iter()}
    assert root.get('width') == '746' and root.get('height') == '450'
    assert root.get('can_resize') == 'false'
    assert root.get('bg_opaque_image') == 'Forme_Round_Window'
    paging = root.find(".//*[@name='forme_region_paging']")
    assert paging is not None
    def rect(node):
        x, y, w, h = (int(node.get(key)) for key in ('left','top','width','height'))
        return x, y, x + w, y + h
    def nonoverlap(a, b):
        return a[2] <= b[0] or b[2] <= a[0] or a[3] <= b[1] or b[3] <= a[1]
    header = [root.find(f".//*[@name='{name}']") for name in
              ('forme_map_title', 'forme_region_paging', 'forme_region_close', 'forme_region_query')]
    for i, el in enumerate(header):
        x1, y1, x2, y2 = rect(el)
        assert 0 <= x1 < x2 <= int(root.get('width')) and 0 <= y1 < y2 <= int(root.get('height'))
        assert all(nonoverlap(rect(el), rect(other)) for other in header[i+1:])
    for i, control in enumerate(paging):
        x1, y1, x2, y2 = rect(control)
        assert 0 <= x1 < x2 <= int(paging.get('width')) and 0 <= y1 < y2 <= int(paging.get('height'))
        assert all(nonoverlap(rect(control), rect(other)) for other in list(paging)[i+1:])
        if control.tag == 'button':
            assert control.get('enabled') == 'false'

    assert root.find(".//*[@name='forme_legacy_controls']").get('visible') == 'false'
    def visible_controls(el):
        if el.get('visible') == 'false' and el.get('name') == 'forme_legacy_controls': return set()
        result = {el.get('name')} if el.tag == 'button' else set()
        for child in el: result |= visible_controls(child)
        return result
    assert visible_controls(root) == expected_buttons, (skin, visible_controls(root) ^ expected_buttons)
    # Literal C++ lookups must exist even if retained only as hidden native machinery.
    for control in re.findall(r'getChild(?:View|<[^>]+>)\("([^"\n]+)"\)', source):
        if control == 'hide_beacon_btn': continue  # Separate LLPanelHideBeacon widget.
        assert control in names, (skin, 'missing C++ control', control)
    for i in range(3):
        card = root.find(f".//*[@name='forme_region_card_{i}']")
        assert card.get('width') == '225' and card.get('height') == '305'
        selection = card.find(f".//*[@name='forme_region_selection_{i}']")
        assert int(selection.get('top')) >= 0 and int(selection.get('left')) >= 0, 'negative XUI anchors move the selection outside its card'
        for key in ('photo', 'name', 'weather', 'weather_label', 'visitors', 'selection', 'details'):
            assert card.find(f".//*[@name='forme_region_{key}_{i}']") is not None
    detail = root.find(".//*[@name='forme_region_detail_panel']")
    assert {el.get('name') for el in detail if el.tag == 'text'} == {
        'forme_region_detail_title', 'forme_region_detail_weather_label', 'forme_region_detail_visitors'}
    for el in root.iter():
        for key in ('image_name', 'image_overlay', 'image_unselected', 'image_selected', 'bg_opaque_image', 'bg_alpha_image', 'background_image'):
            asset = el.get(key, '')
            if asset.startswith('Forme_'):
                assert asset in textures and (BASE/'textures'/textures[asset]).is_file(), (skin, asset)

ru = ET.parse(BASE/'xui/ru/floater_world_map.xml').getroot()
assert ru.find("string[@name='forme_region_visitors']").text == '[COUNT] в регионе'
assert ru.find("string[@name='forme_region_page']").text == 'Страница [PAGE]'
for name, label in (('forme_region_previous', 'Назад'), ('forme_region_next', 'Далее')):
    assert ru.find(f".//button[@name='{name}']").get('label') == label

for condition in ('clear', 'cloudy', 'fog', 'rain', 'storm', 'snow'):
    assert ru.find(f"string[@name='forme_weather_{condition}']") is not None
for name, size in {'Window': (746,450), 'Card': (225,305), 'Selected': (233,313), 'Pin': (48,60)}.items():
    data = (BASE/'textures'/textures['Forme_WMap_'+name]).read_bytes()
    assert data[:8] == b'\x89PNG\r\n\x1a\n' and struct.unpack('>II', data[16:24]) == size
print('PASS native world-map layout, complete C++ controls, Russian metadata, all skins and assets')

# Compile the exact native paging methods against a synthetic UI. The test
# deliberately does not connect to a region or issue any network request.
import subprocess
import tempfile

paging_methods = source.split('void LLFloaterWorldMap::updateRegionCardPaging()', 1)[1].split(
    'void LLFloaterWorldMap::loadRegionCards(', 1)[0]
fixture = r"""
#include <algorithm>
#include <cassert>
#include <iostream>
#include <limits>
#include <map>
#include <string>
using S32=int;
constexpr int STATE_STARTED=1, RLV_BHVR_SHOWWORLDMAP=42;
bool gDisconnected=false, started=true, allow_location=true, restrict_map=false;
namespace LLStartUp { int getStartupState(){ return started ? STATE_STARTED : 0; } }
namespace RlvActions { bool canShowLocation(){ return allow_location; } }
struct Handler { bool hasBehaviour(int behavior){ assert(behavior==RLV_BHVR_SHOWWORLDMAP); return restrict_map; } } gRlvHandler;
int llmax(int a,int b){return std::max(a,b);}
namespace LLStringUtil { using format_map_t=std::map<std::string,std::string>; }
struct Control { bool visible=true, enabled=true; std::string text;
 void setVisible(bool b){visible=b;} void setEnabled(bool b){enabled=b;}
 void setText(const std::string& value){text=value;}
};
using LLPanel=Control; using LLButton=Control; using LLTextBox=Control;
struct LLFloaterWorldMap{
 bool mRegionCardsMode=true,mRegionCardsPagePending=false,mRegionCardsHaveMore=true,visible=true,minimized=false,has_paging=true;
 S32 mRegionCardOffset=0,requests=0;
 std::map<std::string,Control> widgets;
 template<class T>T* findChild(const std::string& name){return has_paging?&widgets[name]:nullptr;}
 template<class T>T* getChild(const std::string& name){return &widgets[name];}
 std::string getString(const std::string& name, const LLStringUtil::format_map_t& args){
  assert(name=="forme_region_page");return "Page "+args.at("[PAGE]");
 }
 bool isInVisibleChain(){return visible;} bool isMinimized(){return minimized;}
 void loadRegionCards(S32 offset){mRegionCardOffset=offset;mRegionCardsPagePending=true;mRegionCardsHaveMore=false;++requests;updateRegionCardPaging();}
 void updateRegionCardPaging();
 void changeRegionCardsPage(S32 direction);
};
"""
scenarios = r"""
int main(){
 const S32 maximum=std::numeric_limits<S32>::max();
 int cases=0;
 for(unsigned flags=0;flags<512;++flags){
  for(S32 offset: {0,3,6,maximum-3,maximum}){
   for(S32 direction: {-2,-1,0,1,2}){
    LLFloaterWorldMap f;
    f.mRegionCardsMode=flags&1;f.mRegionCardsPagePending=flags&2;f.mRegionCardsHaveMore=flags&4;
    f.visible=flags&8;f.minimized=flags&16;started=flags&32;gDisconnected=flags&64;
    allow_location=flags&128;restrict_map=flags&256;f.mRegionCardOffset=offset;
    f.updateRegionCardPaging();
    bool ready=f.mRegionCardsMode&&!f.mRegionCardsPagePending;
    assert(f.widgets["forme_region_paging"].visible==f.mRegionCardsMode);
    assert(f.widgets["forme_region_previous"].enabled==(ready&&offset>0));
    assert(f.widgets["forme_region_next"].enabled==(ready&&f.mRegionCardsHaveMore&&offset<=maximum-3));
    assert(f.widgets["forme_region_page_label"].text=="Page "+std::to_string(offset/3+1));
    bool admitted=ready&&f.visible&&!f.minimized&&started&&!gDisconnected&&allow_location&&!restrict_map;
    bool expected=admitted&&((direction==1&&f.mRegionCardsHaveMore&&offset<=maximum-3)||(direction==-1&&offset>0));
    f.changeRegionCardsPage(direction);
    assert(f.requests==(expected?1:0));
    assert(f.mRegionCardOffset==(expected? (direction>0?offset+3:std::max(0,offset-3)):offset));
    if(expected){
     assert(f.mRegionCardsPagePending);
     assert(!f.widgets["forme_region_previous"].enabled&&!f.widgets["forme_region_next"].enabled);
     f.changeRegionCardsPage(direction);
     assert(f.requests==1);
    }
    ++cases;
   }
  }
 }
 LLFloaterWorldMap no_pager;no_pager.has_paging=false;no_pager.updateRegionCardPaging();assert(no_pager.widgets.empty());
 std::cout<<"World catalog paging: "<<cases<<" states/directions, overflow and queued-input guards passed\n";
}
"""
with tempfile.TemporaryDirectory() as temp:
    cpp = Path(temp) / 'paging.cpp'
    exe = Path(temp) / 'paging'
    cpp.write_text(fixture + '\nvoid LLFloaterWorldMap::updateRegionCardPaging()' + paging_methods + scenarios)
    subprocess.run(['c++', '-std=c++20', '-Wall', '-Wextra', '-Werror', str(cpp), '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
