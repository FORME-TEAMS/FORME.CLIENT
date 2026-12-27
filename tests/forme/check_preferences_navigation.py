#!/usr/bin/env python3
"""Check FORME.CLIENT preference shell and compile the actual native navigation methods."""
from pathlib import Path
import hashlib
import json
import subprocess
import tempfile
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]
VIEW = ROOT / 'indra/newview'
primary = ('general', 'display', 'audio', 'controls', 'forme_interface', 'chat', 'msgs', 'im')
extras = ('input', 'move', 'advanced1', 'ui', 'skins', 'crashreports', 'firestorm', 'backup')
native_order = ('forme_interface', 'general', 'chat', 'display', 'audio', 'input', 'move', 'controls',
                'msgs', 'im', 'advanced1', 'ui', 'skins', 'crashreports', 'firestorm', 'backup')
textures = ET.parse(VIEW / 'skins/default/textures/textures.xml').getroot()
known_textures = {item.get('name') for item in textures.findall('texture')}
ru = ET.parse(VIEW / 'skins/default/xui/ru/floater_preferences.xml').getroot()
source = (VIEW / 'llfloaterpreference.cpp').read_text()
header = (VIEW / 'llfloaterpreference.h').read_text()

def child(node, name):
    item = node.find(f"./*[@name='{name}']")
    assert item is not None, name
    return item

def rect(el):
    x, y = int(el.get('left')), int(el.get('top'))
    return (x, y, x + int(el.get('width')), y + int(el.get('height')))

def check_geometry(parent, elements, top=0):
    width, height = int(parent.get('width')), int(parent.get('height'))
    seen = []
    for el in elements:
        a, b, c, d = rect(el)
        assert 0 <= a < c <= width and top <= b < d <= height, (el.get('name'), rect(el))
        assert all(c <= x or a >= z or d <= y or b >= w for x,y,z,w in seen), (el.get('name'), rect(el))
        seen.append((a,b,c,d))

for skin in ('default', 'vintage', 'starlightcui'):
    x = ET.parse(VIEW / f'skins/{skin}/xui/en/floater_preferences.xml').getroot()
    search, tabs, nav = [child(x, n) for n in ('search_panel', 'pref core', 'forme_preferences_nav')]
    buttons = [child(x, n) for n in ('OK', 'Cancel', 'forme_apply')]
    check_geometry(x, [search, tabs, nav, *buttons], int(x.get('header_height')))
    check_geometry(search, list(search))
    check_geometry(nav, list(nav))
    assert x.get('min_width') == x.get('width') and x.get('min_height') == x.get('height')
    assert x.get('rect_control_suffix') == '_forme_preferences_v5'
    assert tabs.get('hide_tabs') == 'true' and (tabs.get('width'), tabs.get('height')) == ('620', '432')
    assert tuple(p.get('name') for p in tabs.findall('panel')) == native_order
    assert all(p.get('filename') and p.get('class') for p in tabs.findall('panel') if p.get('name') != 'forme_interface')
    panel = child(tabs, 'forme_interface')
    assert x.get('bg_opaque_image') == x.get('bg_alpha_image') == 'Forme_Polish_Surface'
    assert child(panel, 'forme_retina').get('control_name') == 'RenderHiDPI'
    assert child(child(child(ru, 'pref core'), 'forme_interface'), 'forme_retina').get('label')
    check_geometry(panel, [c for c in panel if c.get('visible') != 'false'])
    for name,binding in [('forme_scale','UIScaleFactor'),('forme_font','FSFontSizeAdjustment'),
                         ('forme_tooltips','ShowHoverTips'),('forme_full_menu_binding','ForMeShowFullMenu')]:
        assert child(panel, name).get('control_name') == binding
    font = child(panel, 'forme_font')
    delay = child(panel, 'forme_tooltip_delay')
    ru_panel = child(child(ru, 'pref core'), 'forme_interface')
    assert font.tag == child(ru_panel, 'forme_font').tag == 'spinner' and not list(font)
    assert delay.tag == child(ru_panel, 'forme_tooltip_delay').tag == 'slider'
    assert delay.get('control_name') == 'ToolTipDelay'
    assert delay.get('show_text') == 'true' and delay.get('tool_tip')
    assert [float(font.get(k)) for k in ('min_val','max_val','increment','decimal_digits','initial_value')] == [-1,2,0.1,1,0]
    assert [float(delay.get(k)) for k in ('min_val','max_val','increment','decimal_digits','initial_value')] == [0,6,0.025,3,0.7]
    assert 'restart required' in child(panel, 'forme_font_restart').get('value')
    assert 'перезапуск' in child(ru_panel, 'forme_font_restart').get('value')
    assert child(ru_panel, 'forme_tooltip_delay_label').get('value') and child(ru_panel, 'forme_tooltip_delay').get('tool_tip')
    assert child(panel, 'forme_tooltips').get('label') == 'Show world hover tips'
    assert child(ru_panel, 'forme_tooltips').get('label') == 'Показывать подсказки в мире'
    stock = ET.parse(VIEW / 'skins/default/xui/en/panel_preferences_UI.xml').getroot()
    for control in (font, delay):
        native = stock.find(f".//{control.tag}[@control_name='{control.get('control_name')}']")
        assert native is not None
        for key in ('min_val','max_val','increment','decimal_digits','initial_value'):
            assert float(control.get(key)) == float(native.get(key)), (skin, control.get('name'), key)
    for button, name in zip(buttons, ('Pref.OK','Pref.Cancel','Pref.Apply')):
        assert button.find('button.commit_callback').get('function') == name
    assert buttons[-1].get('image_unselected') == 'Forme_Polish_Primary'
    for b, route in zip(nav.findall('button'), primary):
        assert b.get('name') == 'forme_preferences_' + route
        assert b.find('button.commit_callback').attrib == {'function':'ForMe.PreferencesPanel','parameter':route}
        # Native LLButton adds overlay width to label inset automatically.
        assert int(b.get('pad_left')) + int(b.get('image_overlay_max_size')) + 100 <= int(b.get('width'))
        assert child(child(ru,'forme_preferences_nav'),b.get('name')).get('label')
    more = child(nav,'forme_preferences_more')
    assert tuple(i.get('value') for i in more.findall('combo_box.item')) == ('__more', *extras)
    assert more.find('combo_box.commit_callback').get('function') == 'ForMe.PreferencesOther'
    assert {i.get('value') for i in child(child(ru,'forme_preferences_nav'),'forme_preferences_more').findall('combo_box.item')} == {'__more', *extras}
    assert set(primary) | set(extras) == set(native_order)
    for e in [x, *buttons, *nav.findall('button')]:
        for key in ('header_icon','bg_opaque_image','bg_alpha_image','image_unselected','image_selected','image_pressed','image_overlay'):
            if e.get(key): assert e.get(key) in known_textures, (skin, key, e.get(key))
    assert search.find(".//search_editor.commit_callback").get('function') == 'UpdateFilter'

# Confirm both existing preference values are persistent F32 controls.
settings = ET.parse(VIEW / 'app_settings/settings.xml').getroot().find('map')
pairs = list(settings)
for name, default in [('FSFontSizeAdjustment', 0), ('ToolTipDelay', 0.7)]:
    at = next(i for i, el in enumerate(pairs) if el.tag == 'key' and el.text == name)
    children = list(pairs[at+1])
    fields = {children[i].text: children[i+1].text for i in range(0,len(children),2)}
    assert fields['Type'] == 'F32' and fields['Persist'] == '1'
    assert abs(float(fields['Value']) - default) < 1e-6

# Verify the existing semantic contract for the main native settings resource.
contract = json.loads((ROOT / "tests/forme/ui_functions_contract.json").read_text())
def semantic_nodes(node):
    if node.get("name", "").startswith("workspace_"):
        return []
    children = [row for c in node for row in semantic_nodes(c)]
    if node.get("name") == "item_scroll_container" or node.get("name", "").startswith("forme_layout_"):
        return children
    if node.get("name", "").startswith("forme_"):
        return []
    return [(node.tag, {k:v for k,v in node.attrib.items() if k in contract["attributes"]})] + children
rows = semantic_nodes(ET.parse(VIEW / "skins/default/xui/en/floater_preferences.xml").getroot())
rows.sort(key=lambda row: json.dumps(row, sort_keys=True, ensure_ascii=False))
digest = hashlib.sha256(json.dumps(rows, sort_keys=True, ensure_ascii=False).encode()).hexdigest()
assert digest == contract["resources"]["floater_preferences.xml"]

assert 'void selectForMePreferencesCategory(const std::string& name);' in header
assert 'void syncForMePreferencesNavigation();' in header
assert 'selectForMePreferencesCategory(name.asString());' in source
assert 'selectForMePreferencesCategory(ctrl->getValue().asString());' in source
assert 'setCommitCallback([this](LLUICtrl*, const LLSD&) {\n        syncForMePreferencesNavigation();' in source
nav_code = source[source.index('void LLFloaterPreference::syncForMePreferencesNavigation()'):
                  source.index('void LLFloaterPreference::selectPanel(')]
filter_code = source[source.index('void LLFloaterPreference::onUpdateFilterTerm(bool force)'):
                     source.index('// <FS:Ansariel> Using different solution\n//void LLFloaterPreference::filterIgnorableNotifications()')]
fixture = r'''
#include <algorithm>
#include <cassert>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <type_traits>
#include <vector>
using S32=int;
using LLWString=std::string;
using LLStringExplicit=std::string;
LLWString utf8str_to_wstring(const std::string& s){return s;}
struct LLWStringUtil{static void toLower(LLWString&){}};
struct LLSD{std::string s; LLSD(std::string v):s(v){} LLSD(const char* v):s(v){}};
struct LLPanel{std::string name;bool visible=true,enabled=true;std::string getName()const{return name;}};
struct LLButton{bool selected=false;void setToggleState(bool s){selected=s;}};
struct LLComboBox{
 std::string value="__more";std::map<std::string,bool> items;
 void setValue(LLSD v){assert(items.count(v.s));value=v.s;}
 void setEnabledByValue(LLSD v,bool e){if(items.count(v.s))items[v.s]=e;}
 bool getItemByValue(LLSD v){return items.count(v.s);}
};
struct LLSearchEditor{
 std::string text;const std::string& getText(){return text;}
 std::string getValue(){return text;}void setText(std::string s){text=s;}
};
struct LLTabContainer{
 std::vector<LLPanel> panels;int current=-1,selects=0;
 LLPanel* getCurrentPanel(){return getPanelByIndex(current);}
 LLPanel* getPanelByIndex(int i){return i>=0&&i<(int)panels.size()?&panels[i]:nullptr;}
 int getTabCount(){return int(panels.size());}
 bool getTabVisibility(LLPanel* p){return p&&p->visible;}
 LLPanel* getPanelByName(const std::string& s){for(auto& p:panels)if(p.name==s)return &p;return nullptr;}
 bool selectTab(int i){auto*p=getPanelByIndex(i);if(!p||!p->visible||!p->enabled)return false;current=i;++selects;return true;}
 bool selectTabByName(const std::string&s){for(int i=0;i<getTabCount();i++)if(panels[i].name==s)return selectTab(i);return false;}
};
struct SearchRoot{
 LLTabContainer* tabs;
 unsigned mask=0;
 void hightlightAndHide(const std::string&s){
   for(int i=0;i<tabs->getTabCount();++i)tabs->panels[i].visible=s.empty()||((mask>>i)&1);
 }
};
struct SearchData{LLWString mLastFilter;SearchRoot* mRootTab;};
class LLFloaterPreference{
public:
 LLTabContainer tabs;std::map<std::string,LLButton> buttons;LLComboBox more;LLSearchEditor search;SearchRoot root{&tabs};
 SearchData data{"",&root};SearchData* mSearchData=&data;bool mSearchDataDirty=false;LLSearchEditor* mFilterEdit=&search;
 template<class T>T* getChild(const std::string&){return static_cast<T*>(&tabs);}
 template<class T>T* findChild(const std::string&name){
   if constexpr(std::is_same_v<T,LLButton>){auto it=buttons.find(name);return it==buttons.end()?nullptr:&it->second;}
   else return &more;
 }
 void collectSearchableItems(){mSearchDataDirty=false;}
 void onUpdateFilterTerm(bool force);
 void syncForMePreferencesNavigation();
 void selectForMePreferencesCategory(const std::string&);
};
'''
main = r'''
const std::vector<std::string> mainNames{"general","display","audio","controls","forme_interface","chat","msgs","im"};
const std::vector<std::string> extraNames{"input","move","advanced1","ui","skins","crashreports","firestorm","backup"};
const std::vector<std::string> order{"forme_interface","general","chat","display","audio","input","move","controls","msgs","im","advanced1","ui","skins","crashreports","firestorm","backup"};
void setup(LLFloaterPreference& f,bool crash){
 for(auto&n:order)if(crash||n!="crashreports")f.tabs.panels.push_back({n});
 for(auto&n:mainNames)f.buttons["forme_preferences_"+n]={};
 for(auto&n:extraNames)f.more.items[n]=true;
 f.more.items["__more"]=true; f.tabs.current=0;
}
void verify(LLFloaterPreference& f,std::string active){
 bool primary=false;
 for(auto&n:mainNames){
   assert(f.buttons["forme_preferences_"+n].selected==(active==n));
   primary|=active==n;
 }
 assert(f.more.value==(active.empty()||primary||!f.more.items.count(active)?"__more":active));
 assert(f.more.items["crashreports"]==(f.tabs.getPanelByName("crashreports")!=nullptr));
}
int main(){
 unsigned filterStates=0,routeStates=0;
 for(bool crash:{false,true}){
  LLFloaterPreference f; setup(f,crash);
  // Every possible search-result subset in the native top-level tab order.
  for(unsigned mask=0;mask<(1u<<f.tabs.getTabCount());++mask){
   f.root.mask=mask; f.search.text="search"; f.data.mLastFilter="";
   f.onUpdateFilterTerm(true);
   std::string active;
   for(int i=0;i<f.tabs.getTabCount();++i)if((mask>>i)&1){active=f.tabs.panels[i].name;break;}
   if(!active.empty())assert(f.tabs.getCurrentPanel()->name==active);
   verify(f,active);
   ++filterStates;
  }
  std::vector<std::string> routes=order;routes.push_back("__more");routes.push_back("unknown");
  for(auto& route:routes)for(unsigned mask:{0u,1u,0x5555u,0xffffu})for(bool blocked:{false,true}){
    for(auto&p:f.tabs.panels)p.enabled=true;
    f.tabs.current=0;f.root.mask=mask;f.search.text="search";f.onUpdateFilterTerm(true);
    LLPanel* target=f.tabs.getPanelByName(route);
    if(target&&blocked)target->enabled=false;
    const auto previous=f.tabs.current;
    f.selectForMePreferencesCategory(route);
    if(target){
      assert(f.search.text.empty());
      if(!blocked)assert(f.tabs.getCurrentPanel()==target);
    }else{
      assert(f.search.text=="search"&&f.tabs.current==previous);
    }
    LLPanel* p=f.tabs.getCurrentPanel();
    verify(f,p&&p->visible?p->name:"");
    ++routeStates;
  }
 }
 std::cout<<"Preferences navigation: "<<filterStates<<" search masks, "<<routeStates<<" manual routes passed\n";
}
'''
with tempfile.TemporaryDirectory() as td:
    path=Path(td)/'test.cpp'
    path.write_text(fixture+nav_code+filter_code+main)
    exe=Path(td)/'test'
    subprocess.run(['c++','-std=c++17','-Wall','-Wextra','-Werror',str(path),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
print('PASS preference shell geometry, three skins, Russian labels and native controls')
