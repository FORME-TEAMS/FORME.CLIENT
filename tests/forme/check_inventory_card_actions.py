#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Exercise the actual independent inventory card callbacks with fake item IDs."""
from pathlib import Path
import subprocess
import tempfile
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]
NEWVIEW = ROOT / "indra/newview"
cpp = (NEWVIEW / "fsformeinventory.cpp").read_text()
registry = (NEWVIEW / "llviewerfloaterreg.cpp").read_text()
assert 'LLFloaterReg::add("forme_inventory", "floater_forme_inventory.xml"' in registry
assert 'LLFloaterReg::showInstance("forme_inventory");' in (NEWVIEW / "fsforme_fittingroom.cpp").read_text()
for locale in ("en", "ru"):
    root = ET.parse(NEWVIEW / f"skins/default/xui/{locale}/floater_forme_inventory.xml").getroot()
    for i in range(20):
        for kind in ("item_card", "item_favorite", "item_select"):
            assert root.find(f".//*[@name='{kind}_{i}']") is not None

assert "constexpr S32 CARD_COUNT = 20;" in cpp
draw = cpp[cpp.index("void FSForMeInventoryBrowser::draw()"):cpp.index("bool FSForMeInventoryBrowser::matches(")]
rebuild = cpp[cpp.index("void FSForMeInventoryBrowser::rebuild()"):cpp.index("void FSForMeInventoryBrowser::selectItem(")]
assert "if (mDirty) rebuild();" in draw
assert draw.index("if (mDirty) rebuild();") < draw.index("LLFloater::draw();")
assert "mDirty = false;" in rebuild and "mVisibleItems.clear();" in rebuild
assert "mPage = llclamp(mPage, 0, pages - 1);" in rebuild
assert "const S32 index = mPage * CARD_COUNT + i;" in rebuild
observer = cpp[cpp.index("void FSForMeInventoryBrowser::changed("):cpp.index("void FSForMeInventoryBrowser::cancelPreviewDrag()")]
assert "mDirty = true;" in observer
# Extract actual callback registrations, including query/category/page transition
# lambdas. The synthetic model below records IDs only; no native inventory calls.
query_start = cpp.index('    getChild<LLSearchEditor>("query")->setCommitCallback')
query_end = cpp.index('    getChild<LLButton>("avatar_reset")', query_start)
query = cpp[query_start:query_end]
actions_start = cpp.index('    getChild<LLButton>("all_items_tab")->setClickedCallback')
actions_end = cpp.index('    getChild<LLButton>("detail_favorite")->setClickedCallback', actions_start)
actions = cpp[actions_start:actions_end]
source = r"""
#include <algorithm>
#include <cassert>
#include <functional>
#include <iostream>
#include <map>
#include <string>
#include <utility>
#include <vector>
using S32=int;
constexpr S32 CARD_COUNT=20;
struct LLSD {
    std::string value;
    std::string asString() const { return value; }
};
struct LLUICtrl {
    LLSD value;
    std::function<void(LLUICtrl*,const LLSD&)> callback;
    LLSD getValue() const { return value; }
    void setCommitCallback(std::function<void(LLUICtrl*,const LLSD&)> fn) { callback=std::move(fn); }
    void setClickedCallback(std::function<void(LLUICtrl*,const LLSD&)> fn) { callback=std::move(fn); }
    void fire() { assert(callback); callback(this,value); }
};
using LLButton=LLUICtrl;
using LLComboBox=LLUICtrl;
using LLSearchEditor=LLUICtrl;
std::string lowercaseInventoryText(const std::string& value) { return value; }
struct Browser {
    std::map<std::string,LLUICtrl> controls;
    template<class T> T* getChild(const std::string& name) { return &controls[name]; }
    bool mDirty=true;
    S32 mPage=0;
    std::string mCategory="all",mQuery;
    std::vector<int> mVisibleItems,favorites,selected;
    void toggle_favorite(int id) { favorites.push_back(id); }
    void selectItem(int id) { selected.push_back(id); }
    void init() {
""" + query + actions + r"""
    }
    // A fake model supplies unique IDs at the redraw boundary. The native
    // rebuild itself is not simulated; its dirty/page contract is checked above.
    void redraw(std::vector<int> ids) {
        mVisibleItems=std::move(ids);
        int pages=std::max(1,(static_cast<int>(mVisibleItems.size())+CARD_COUNT-1)/CARD_COUNT);
        mPage=std::clamp(mPage,0,pages-1);
        mDirty=false;
    }
    void click(const std::string& id) { controls.at(id).fire(); }
    void card(int slot) {
        click("item_favorite_"+std::to_string(slot));
        click("item_select_"+std::to_string(slot));
    }
    void noAction(int slot) {
        auto fav=favorites, sel=selected;
        card(slot);
        assert(favorites==fav && selected==sel);
    }
    void action(int slot,int id) {
        auto fav=favorites, sel=selected;
        card(slot);
        fav.push_back(id);sel.push_back(id);
        assert(favorites==fav && selected==sel);
    }
};
int main(){
    Browser b;b.init();
    std::vector<int> ids;
    for(int i=1;i<=45;++i) ids.push_back(i);
    b.noAction(0);                         // before first rebuild
    b.redraw(ids);b.action(0,1);
    b.click("next");assert(b.mDirty&&b.mPage==1);
    b.noAction(0);                         // old UI still shows 1, new index is 21
    b.redraw(ids);b.action(0,21);
    b.click("previous");assert(b.mDirty&&b.mPage==0);
    b.noAction(19);b.redraw(ids);b.action(19,20);
    b.click("next");b.redraw(ids);
    b.controls.at("query").value={"needle"};b.click("query");
    assert(b.mDirty&&b.mPage==0&&b.mQuery=="needle");
    b.noAction(0);b.redraw({91,92});b.action(0,91);b.noAction(2);
    b.controls.at("category_filter").value={"hair"};b.click("category_filter");
    assert(b.mDirty&&b.mPage==0&&b.mCategory=="hair");
    b.noAction(0);b.redraw({101});b.action(0,101);b.noAction(1);
    b.click("category_favorites");assert(b.mDirty&&b.mCategory=="favorites");
    b.noAction(0);b.redraw({201,202});b.action(1,202);
    b.click("purchased_tab");assert(b.mDirty&&b.mCategory=="recent");
    b.noAction(0);b.redraw({301});b.action(0,301);
    b.mDirty=true; b.noAction(0);b.redraw({});b.noAction(0);
    std::cout << "Inventory card action guard: actual callback transitions passed\n";
}
"""
with tempfile.TemporaryDirectory() as temp:
    file = Path(temp) / "inventory.cpp"
    binary = Path(temp) / "inventory"
    file.write_text(source)
    subprocess.run(["c++", "-std=c++20", "-Wall", "-Wextra", "-Werror",
                    str(file), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
