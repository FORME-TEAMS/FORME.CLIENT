#!/usr/bin/env python3
"""Check FORME.CLIENT social overlay geometry and native action eligibility."""
from pathlib import Path
import subprocess
import tempfile
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]
VIEW = ROOT / "indra/newview"
BASE = VIEW / "skins/default/xui"
source = (VIEW / "llpanelpeople.cpp").read_text()
window = (VIEW / "llviewerwindow.cpp").read_text()
route = window.split('if (route == "friends" || route == "nearby_people")', 1)[1].split('if (route == "locations")', 1)[0]
assert 'LLStartUp::getStartupState() == STATE_STARTED && !gDisconnected' in route
assert 'key["people_panel_tab_name"] = route == "friends" ? "friends_panel" : "nearby_panel"' in route
assert 'LLFloaterSidePanelContainer::showPanel("people", "panel_people", key);' in route
assert 'return;' in route
assert 'navigateTo(' not in route and 'setVisible(' not in route
native = (VIEW / "llfloatersidepanelcontainer.cpp").read_text()
native = native.split('void LLFloaterSidePanelContainer::showPanel(std::string_view floater_name, std::string_view panel_name', 1)[1].split('LLPanel* LLFloaterSidePanelContainer::getPanel', 1)[0]
assert 'LLFloaterReg::canShowInstance(floater_name, key)' in native
assert 'canShowPanel(floater_name, panel_name, key)' in native
assert 'openChildPanel(panel_name, key)' in native
hud = ET.parse(BASE / "en/panel_forme_inworld_hud.xml")
for name, action in (("forme_hud_people", "nearby_people"), ("forme_hud_nav_people", "friends")):
    cb = hud.find(f".//button[@name='{name}']/button.commit_callback")
    assert cb.get("function") == "ForMe.Navigate" and cb.get("parameter") == action

def rect(node):
    x, y, w, h = (int(node.get(key)) for key in ("left", "top", "width", "height"))
    return x, y, x + w, y + h

def nonoverlap(a, b):
    return a[2] <= b[0] or b[2] <= a[0] or a[3] <= b[1] or b[3] <= a[1]

def check_inner(parent, children):
    w, h = int(parent.get("width")), int(parent.get("height"))
    for i, el in enumerate(children):
        x1,y1,x2,y2 = rect(el)
        assert 0 <= x1 < x2 <= w and 0 <= y1 < y2 <= h, (parent.get("name"),el.get("name"))
        assert all(nonoverlap(rect(el), rect(other)) for other in children[i+1:])

people = ET.parse(BASE / "en/panel_people.xml").getroot()
friends = people.find(".//panel[@name='friends_panel']")
actions = friends.find("./panel[@name='forme_friends_actions']")
for el in actions:
    assert el.get("enabled") == "false" and el.get("follows") == "left|top"
    assert ET.parse(BASE / "ru/panel_people.xml").find(f".//button[@name='{el.get('name')}']") is not None
assert friends.find("./tab_container[@name='friends_accordion']").get("bottom") == "-44"
assert friends.find("./text[@name='no_friends_help_text']").get("bottom") == "-44"
assert int(actions.get("bottom")) - int(actions.get("height")) == -36
vintage = ET.parse(VIEW / "skins/vintage/xui/en/panel_people.xml").getroot()
for name in ("forme_friend_profile", "forme_friend_message"):
    assert vintage.find(f".//button[@name='{name}']").get("enabled") == "false"
assert vintage.find(".//tab_container[@name='friends_accordion']").get("bottom") == "-44"
assert vintage.find(".//text[@name='no_friends_help_text']").get("bottom") == "-44"
vintage_window = ET.parse(VIEW / "skins/vintage/xui/en/floater_people.xml").getroot()
check_inner(vintage_window, [vintage_window.find("./panel_container")])
assert int(vintage_window.find("./panel_container").get("top")) >= int(vintage_window.get("header_height"))
assert 'layoutForMePeopleActions(findChildView("nearby_panel")' in source
assert 'layoutForMePeopleActions(findChildView("forme_friends_actions")' in source
p = ET.parse(BASE / "en/floater_people.xml").getroot()
assert int(p.find("./panel_container").get("top")) >= int(p.get("header_height"))
check_inner(p, [p.find("./panel_container")])
profile = ET.parse(BASE / "en/floater_profile.xml").getroot()
view = profile.find("./panel[@name='panel_profile_view']")
assert int(view.get("top")) >= int(profile.get("header_height"))
check_inner(profile, [view])
check_inner(view, list(view))
assert view.find("./button[@name='forme_profile_details']").get("label") == "Details"
assert ET.parse(BASE / "ru/floater_profile.xml").find(".//button[@name='forme_profile_details']").get("label") == "Подробнее"
for skin in ("default","vintage"):
    im = ET.parse(VIEW / f"skins/{skin}/xui/en/floater_fs_im_container.xml").getroot()
    tabs = im.find("./tab_container")
    controls = [im.find(f"./*[@name='{name}']") for name in
                ("forme_conversation_search","forme_nearby_chat","forme_conversation_unread","forme_new_dialog")]
    for w in range(int(im.get("min_width")), int(im.get("width"))+1):
        rectangles = []
        for el in controls:
            x1,y1,x2,y2 = rect(el)
            if "right" in el.get("follows"): x1 += w-int(im.get("width")); x2 += w-int(im.get("width"))
            assert 0 <= x1 < x2 <= w and int(im.get("header_height")) <= y1 < y2 <= int(tabs.get("top"))
            assert all(nonoverlap((x1,y1,x2,y2), other) for other in rectangles)
            rectangles.append((x1,y1,x2,y2))
    assert int(tabs.get("top"))+int(tabs.get("height")) <= int(im.get("height"))

methods = source[source.index("LLUUID LLPanelPeople::formeFriendActionTarget() const"):
                 source.index("void LLPanelPeople::reshape(")]
binding = source[source.index('    if (auto* button = findChild<LLButton>("forme_friend_profile"))'):
                 source.index('    LLPanel* nearby_tab =', source.index('    if (auto* button = findChild<LLButton>("forme_friend_profile"))'))]
fixture = r"""
#include <cassert>
#include <functional>
#include <initializer_list>
#include <iostream>
#include <map>
#include <string>
#include <vector>
using S32=int;
struct LLUUID{int value=0;bool isNull()const{return !value;}bool notNull()const{return value!=0;}
 bool operator==(const LLUUID&)const=default;static const LLUUID null;};
const LLUUID LLUUID::null{};
struct LLSD{LLUUID id;LLSD()=default;LLSD(LLUUID id):id(id){}};
using uuid_vec_t=std::vector<LLUUID>;
struct LLRect{int mLeft=0,mTop=32,mRight=388,mBottom=0;
 int getWidth()const{return mRight-mLeft;}};
struct LLView{
 LLRect rect;bool visible=true,enabled=true;std::string name;std::map<std::string,LLView*> children;
 bool isInVisibleChain()const{return visible;} bool isInEnabledChain()const{return enabled;}
 LLRect getRect()const{return rect;}void setShape(LLRect r){rect=r;}
 LLView* findChildView(const std::string& n,bool=false){auto it=children.find(n);return it==children.end()?nullptr:it->second;}
 std::string getName()const{return name;}
};
struct LLUICtrl:LLView{};
struct LLButton:LLUICtrl{
 std::function<void(LLUICtrl*,const LLSD&)> callback;
 void setClickedCallback(decltype(callback) fn){callback=std::move(fn);}
 void setEnabled(bool v){enabled=v;}
 void fire(){assert(callback);callback(this,LLSD{});}
};
struct LLPanel:LLView{};
struct LLTabContainer{LLPanel* active=nullptr;LLPanel* getCurrentPanel()const{return active;}};
struct LLAvatarList:LLView{
 uuid_vec_t selected;bool in_model=true;LLPanel* row=nullptr;
 void getSelectedUUIDs(uuid_vec_t& ids)const{ids=selected;}
 bool contains(LLUUID)const{return in_model;}
 LLPanel* getItemByValue(const LLSD&){return row;}
};
constexpr int STATE_STARTED=1;
bool started=true,gDisconnected=false,buddy=true,allow_name=true;
namespace LLStartUp{int getStartupState(){return started?STATE_STARTED:0;}}
struct Agent{LLUUID getID()const{return {99};}}gAgent;
struct LLAvatarTracker{
 static LLAvatarTracker& instance(){static LLAvatarTracker t;return t;}
 bool isBuddy(LLUUID)const{return buddy;}
};
namespace RlvActions{enum{SNC_DEFAULT};bool canShowName(int,LLUUID){return allow_name;}}
namespace LLAvatarActions{
 std::vector<std::pair<std::string,int>> calls;
 void showProfile(LLUUID id){calls.push_back({"profile",id.value});}
 void startIM(LLUUID id){calls.push_back({"message",id.value});}
}
const std::string FRIENDS_TAB_NAME="friends_panel";
struct LLPanelPeople:LLPanel{
 LLTabContainer* mTabContainer=nullptr;
 LLTabContainer* mFriendsTabContainer=nullptr;
 LLAvatarList* mOnlineFriendList=nullptr;
 LLAvatarList* mAllFriendList=nullptr;
 std::string getActiveTabName()const{return mTabContainer->active->name;}
 template<class T>T* findChild(const std::string& n){return static_cast<T*>(findChildView(n));}
 LLUUID formeFriendActionTarget()const;
 void updateForMeFriendActions();
 void bind();
};
"""
scenarios = r"""
int main(){
 LLPanelPeople p;LLButton pb,mb;LLPanel friends,groups,online,all,row;
 friends.name="friends_panel";groups.name="groups_panel";online.name="tab_online";all.name="tab_all";
 LLTabContainer root{&friends},sub{&online};
 LLAvatarList online_list,all_list;
 p.mTabContainer=&root;p.mFriendsTabContainer=&sub;p.mOnlineFriendList=&online_list;p.mAllFriendList=&all_list;
 p.children["forme_friend_profile"]=&pb;p.children["forme_friend_message"]=&mb;p.bind();
 online_list.row=&row;all_list.row=&row;
 int cases=0;
 for(unsigned flags=0;flags<512;++flags){
  for(int mode=0;mode<2;++mode){
   for(int selection=0;selection<5;++selection){
    p.visible=flags&1;started=flags&2;gDisconnected=flags&4;root.active=(flags&8)?&friends:&groups;
    sub.active=mode?&all:&online;auto& list=mode?all_list:online_list;auto& hidden=mode?online_list:all_list;
    list.visible=flags&16;hidden.visible=false;list.in_model=flags&32;row.visible=flags&64;
    buddy=flags&128;allow_name=flags&256;
    hidden.selected={{55}}; // stale hidden tab must never win
    list.selected=selection==0?uuid_vec_t{}:selection==1?uuid_vec_t{{0}}:selection==2?uuid_vec_t{{99}}:
                  selection==3?uuid_vec_t{{42}}:uuid_vec_t{{42},{43}};
    bool ready=p.visible&&started&&!gDisconnected&&root.active==&friends&&list.visible&&list.in_model&&row.visible&&buddy&&allow_name&&selection==3;
    assert(p.formeFriendActionTarget().value==(ready?42:0));
    p.updateForMeFriendActions();assert(pb.enabled==ready&&mb.enabled==ready);
    LLAvatarActions::calls.clear();pb.fire();mb.fire();
    assert(LLAvatarActions::calls.size()==(ready?2:0));
    if(ready){assert(LLAvatarActions::calls[0].second==42&&LLAvatarActions::calls[1].second==42);
      // A stale event delivered after the selected row disappears must not act.
      row.visible=false;pb.fire();mb.fire();assert(LLAvatarActions::calls.size()==2);}
    ++cases;
   }
  }
 }
 p.visible=started=buddy=allow_name=true;gDisconnected=false;root.active=&friends;
 sub.active=&online;online_list.visible=online_list.in_model=row.visible=true;online_list.selected={{42}};
 p.updateForMeFriendActions();LLAvatarActions::calls.clear();
 pb.callback(&mb,LLSD{});pb.visible=false;pb.fire();assert(LLAvatarActions::calls.empty());pb.visible=true;
 p.mFriendsTabContainer=nullptr;assert(p.formeFriendActionTarget().isNull());p.mFriendsTabContainer=&sub;
 sub.active=nullptr;assert(p.formeFriendActionTarget().isNull());
 LLView parent,a,b,c;parent.children={{"a",&a},{"b",&b},{"c",&c}};
 int layouts=0;
 for(int w=236;w<=1000;++w){
   parent.rect.mRight=w;
   layoutForMePeopleActions(&parent,{"a","b","c"});
   assert(a.rect.mLeft==0&&a.rect.mRight+4==b.rect.mLeft&&b.rect.mRight+4==c.rect.mLeft&&c.rect.mRight==w);
   assert(a.rect.getWidth()>0&&b.rect.getWidth()>0&&c.rect.getWidth()>0);
   layoutForMePeopleActions(&parent,{"a","b"});
   assert(a.rect.mLeft==0&&a.rect.mRight+4==b.rect.mLeft&&b.rect.mRight==w);
   ++layouts;
 }
 std::cout<<"Social windows: "<<cases<<" action states, "<<layouts*2<<" adaptive rows, native profile/IM routes passed\n";
}
"""
with tempfile.TemporaryDirectory() as temp:
    file = Path(temp) / "social.cpp"
    binary = Path(temp) / "social"
    file.write_text(fixture + methods + "\nvoid LLPanelPeople::bind(){\n" + binding + "\n}\n" + scenarios)
    subprocess.run(["c++", "-std=c++20", "-Wall", "-Wextra", "-Werror", str(file), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
print("PASS social window geometry, both friend-list routes, and existing profile/conversation surfaces")
