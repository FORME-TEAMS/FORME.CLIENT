#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Exercise the actual compact Nearby action eligibility against synthetic IDs."""
from pathlib import Path
import subprocess
import tempfile
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]
NEWVIEW = ROOT / "indra/newview"
cpp = (NEWVIEW / "llpanelpeople.cpp").read_text()
xui = NEWVIEW / "skins/default/xui"
base = ET.parse(xui / "en/panel_people.xml")
nearby = base.find(".//panel[@name='nearby_panel']")
assert nearby.find("./panel[@name='panel_radar']").get("visible") == "false"
assert nearby.find("./avatar_list[@name='forme_nearby_list']").get("allow_select") == "true"
for name in ("forme_nearby_profile", "forme_nearby_message", "forme_nearby_friend", "forme_radar_toggle"):
    assert nearby.find(f"./button[@name='{name}']") is not None
    assert ET.parse(xui / "ru/panel_people.xml").find(f".//button[@name='{name}']") is not None
avatar = (NEWVIEW / "llavatarlist.cpp").read_text()
visibility = avatar[avatar.index("void LLAvatarList::setVisible("):avatar.index("void LLAvatarList::computeDifference(")]
assert "LLFlatListViewEx::setVisible(visible);" in visibility and "resetSelection" not in visibility
view = (ROOT / "indra/llui/llview.cpp").read_text()
chain = view[view.index("bool LLView::isInVisibleChain() const"):view.index("bool LLView::isInEnabledChain() const")]
assert "viewp->getVisible()" in chain and "viewp = viewp->getParent();" in chain
flat = (ROOT / "indra/llui/llflatlistview.cpp").read_text()
selected = flat[flat.index("LLUUID LLFlatListView::getSelectedUUID() const"):flat.index("void LLFlatListView::getSelectedUUIDs(")]
assert "getSelectedValue()" in selected and "getVisible()" not in selected

helper_start = cpp.index("static LLUUID formeNearbyActionTarget(")
helper_end = cpp.index("bool LLPanelPeople::postBuild()", helper_start)
helpers = cpp[helper_start:helper_end]
callback_start = cpp.index('        getChild<LLButton>("forme_nearby_profile")->setClickedCallback', helper_end)
callback_end = cpp.index('        getChild<LLButton>("forme_people_find")->setClickedCallback',callback_start)
callbacks = cpp[callback_start:callback_end]
draw_start = cpp.index("void LLPanelPeople::draw()")
draw = cpp[draw_start:]
enable_start = draw.index("        updateForMeNearbyActions(*this, list);")
enable_end = draw.index("    }\n    LLPanel::draw();", enable_start)
enable = draw[enable_start:enable_end]
# Native callback registrations and eligibility helpers are compiled with fake
# controls. LLAvatarActions here only records a synthetic numeric ID; no
# profile, friendship, communication, account or network action occurs.
source = r"""
#include <cassert>
#include <functional>
#include <iostream>
#include <map>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>
struct LLUUID {
    int id=0;
    bool notNull() const { return id!=0; }
    bool operator==(const LLUUID&)const=default;
    static const LLUUID null;
};
const LLUUID LLUUID::null{};
struct LLSD {};
struct LLUICtrl {};
struct LLRect { int value=5; };
struct LLButton {
    bool enabled=true;
    std::function<void(LLUICtrl*,const LLSD&)> callback;
    void setEnabled(bool value) { enabled=value; }
    void setClickedCallback(std::function<void(LLUICtrl*,const LLSD&)> fn) {callback=std::move(fn);}
    // Invoke a queued event directly, even before the next draw updates enablement.
    void fire() {assert(callback);callback(nullptr,LLSD{});}
};
struct LLAvatarList {
    bool visible=true,ancestor=true;
    LLUUID selected;
    LLRect rect;
    bool getVisible()const{return visible;}
    bool isInVisibleChain()const{return visible&&ancestor;}
    LLUUID getSelectedUUID()const{return selected;}
    void setVisible(bool value){visible=value;}
    LLRect getRect()const{return rect;}
};
struct LLPanel {
    std::map<std::string,LLButton> buttons;
    LLPanel* radar=nullptr;
    bool visible=false;
    LLRect shape;
    template<class T> T* getChild(const std::string& id) {
        if constexpr(std::is_same_v<T,LLPanel>) { assert(id=="panel_radar");return radar; }
        else return &buttons[id];
    }
    bool getVisible()const{return visible;}
    void setVisible(bool value){visible=value;}
    void setShape(LLRect value){shape=value;}
};
struct LLAvatarActions {
    static inline std::vector<std::pair<int,int>> actions;
    static void showProfile(LLUUID id){actions.emplace_back(0,id.id);}
    static void startIM(LLUUID id){actions.emplace_back(1,id.id);}
    static void requestFriendshipDialog(LLUUID id){actions.emplace_back(2,id.id);}
};
""" + helpers + r"""
struct People : LLPanel {
    LLAvatarList compact;
    LLPanel detailed;
    People(){radar=&detailed;}
    void init(){
        auto* list=&compact;
""" + callbacks + r"""
    }
    void drawActions(){
        auto* list=&compact;
""" + enable + r"""
    }
    void fireActions(){
        buttons.at("forme_nearby_profile").fire();
        buttons.at("forme_nearby_message").fire();
        buttons.at("forme_nearby_friend").fire();
    }
    bool enabled(bool expected) {
        for(const auto& id:{"forme_nearby_profile","forme_nearby_message","forme_nearby_friend"})
            if(buttons.at(id).enabled!=expected)return false;
        return true;
    }
};
int main(){
    People p;p.init();
    assert(p.enabled(false));p.fireActions();assert(LLAvatarActions::actions.empty());
    p.compact.selected={42};p.drawActions();
    assert(p.enabled(true));p.fireActions();
    assert((LLAvatarActions::actions==std::vector<std::pair<int,int>>{{0,42},{1,42},{2,42}}));
    // Detailed radar hides the compact list but retains selection. No draw
    // occurs between the toggle and a synthetic queued action.
    p.buttons.at("forme_radar_toggle").fire();
    assert(p.detailed.visible&&!p.compact.visible&&p.compact.selected.id==42);
    assert(p.detailed.shape.value==p.compact.rect.value&&p.enabled(false));
    p.fireActions();assert(LLAvatarActions::actions.size()==3);
    p.drawActions();assert(p.enabled(false));
    p.buttons.at("forme_radar_toggle").fire();
    assert(!p.detailed.visible&&p.compact.visible&&p.compact.selected.id==42&&p.enabled(true));
    p.fireActions();assert(LLAvatarActions::actions.size()==6);
    // A hidden ancestor disallows the action even if local visibility stays true.
    p.compact.ancestor=false;p.fireActions();assert(LLAvatarActions::actions.size()==6);
    p.drawActions();assert(p.enabled(false));
    p.compact.ancestor=true;p.drawActions();assert(p.enabled(true)&&p.compact.selected.id==42);
    p.compact.selected={};p.drawActions();assert(p.enabled(false));
    p.fireActions();assert(LLAvatarActions::actions.size()==6);
    p.compact.selected={77};p.drawActions();p.fireActions();
    assert((LLAvatarActions::actions.back()==std::pair<int,int>{2,77}));
    std::cout << "Compact Nearby action target: visibility, radar switch, selection recovery and queued-event cases passed\n";
}
"""
with tempfile.TemporaryDirectory() as temp:
    file = Path(temp) / "nearby_action.cpp"
    binary = Path(temp) / "nearby_action"
    file.write_text(source)
    subprocess.run(["c++", "-std=c++20", "-Wall", "-Wextra", "-Werror",
                    str(file), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
