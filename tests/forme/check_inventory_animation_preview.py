#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Exercise the actual animation preview dispatch with fake native controls/items."""
from pathlib import Path
import subprocess
import tempfile
import xml.etree.ElementTree as ET
ROOT = Path(__file__).resolve().parents[2]
NEWVIEW = ROOT / "indra/newview"
cpp = (NEWVIEW / "fsformeinventory.cpp").read_text()
assert 'previewSelectedAnimation(control);' in cpp
method = cpp[cpp.index("void FSForMeInventoryBrowser::previewSelectedAnimation("):]
for locale in ("en", "ru"):
    root = ET.parse(NEWVIEW / f"skins/default/xui/{locale}/floater_forme_inventory.xml").getroot()
    apply = root.find(".//button[@name='apply']")
    preview = root.find(".//button[@name='preview_animation']")
    assert apply is not None and preview is not None
    assert preview.get("enabled") == "false"
    assert int(apply.get("left")) + int(apply.get("width")) + 6 == int(preview.get("left"))
    assert int(preview.get("left")) + int(preview.get("width")) == 226
    assert apply.get("top") == preview.get("top") == "432"
    assert apply.get("height") == preview.get("height") == "36"
source = r"""
#include <algorithm>
#include <cassert>
#include <iostream>
#include <optional>
#include <vector>
struct LLUUID {
    int id=0;
    bool isNull() const { return id==0; }
    bool operator==(const LLUUID&) const=default;
};
struct LLUICtrl {};
struct LLButton : LLUICtrl {
    bool visible=true,enabled=true;
    bool isInVisibleChain() const { return visible; }
    bool isInEnabledChain() const { return enabled; }
};
struct LLAssetType { enum Type {AT_ANIMATION,AT_GESTURE,AT_LINK,AT_OBJECT}; };
struct Item {
    LLAssetType::Type actual=LLAssetType::AT_ANIMATION,type=LLAssetType::AT_ANIMATION;
    LLUUID id{1},parent{5};
    auto getActualType() const { return actual; }
    auto getType() const { return type; }
    auto getParentUUID() const { return parent; }
    const LLUUID& getUUID() const { return id; }
};
struct Inventory {
    Item item;
    bool available=true;
    int lookups=0;
    Item* getItem(LLUUID id) { ++lookups; return available && id==item.id?&item:nullptr; }
    LLUUID getRootFolderID() const { return {5}; }
} gInventory;
std::optional<int> inventoryFolderPath(LLUUID root, LLUUID parent) {
    return root==parent ? std::optional<int>{1} : std::nullopt;
}
constexpr int STATE_STARTED=2;
struct LLStartUp {
    static int state;
    static int getStartupState(){return state;}
};
int LLStartUp::state=STATE_STARTED;
bool gDisconnected=false, avatarValid=true;
bool isAgentAvatarValid(){return avatarValid;}
struct LLInvFVBridgeAction {
    static int calls;
    static void doAction(LLAssetType::Type type,const LLUUID& id,Inventory* model){
        assert(type==LLAssetType::AT_ANIMATION&&id.id==1&&model==&gInventory);++calls;
    }
};
int LLInvFVBridgeAction::calls=0;
struct FSForMeInventoryBrowser {
    bool mDirty=false,minimized=false;
    LLUUID mSelectedItem{1};
    std::vector<LLUUID> mVisibleItems{{1}};
    LLButton button;
    template<class T> T* getChild(const char*){return &button;}
    bool isMinimized() const {return minimized;}
    void previewSelectedAnimation(LLUICtrl*);
};
""" + method + r"""
int main() {
    FSForMeInventoryBrowser f;
    LLUICtrl wrong;
    auto run=[&](bool success,LLUICtrl* control){
        auto calls=LLInvFVBridgeAction::calls;
        f.previewSelectedAnimation(control);
        assert(LLInvFVBridgeAction::calls==calls+(success?1:0));
    };
    run(true,&f.button);
    for(int mask=0;mask<256;++mask){
        f.mDirty=mask&1;f.minimized=mask&2;f.button.visible=!(mask&4);
        f.button.enabled=!(mask&8);LLStartUp::state=(mask&16)?0:STATE_STARTED;
        gDisconnected=mask&32;avatarValid=!(mask&64);
        f.mVisibleItems=(mask&128)?std::vector<LLUUID>{}:std::vector<LLUUID>{{1}};
        gInventory.lookups=0;run(mask==0,&f.button);assert(gInventory.lookups==(mask==0?1:0));
    }
    f=FSForMeInventoryBrowser{};LLStartUp::state=STATE_STARTED;gDisconnected=false;avatarValid=true;
    run(false,&wrong);run(false,nullptr);
    f.mSelectedItem={};run(false,&f.button);f.mSelectedItem={1};
    gInventory.available=false;run(false,&f.button);gInventory.available=true;
    gInventory.item.parent={9};run(false,&f.button);gInventory.item.parent={5};
    for(auto type:{LLAssetType::AT_GESTURE,LLAssetType::AT_OBJECT,LLAssetType::AT_LINK}){
        gInventory.item.actual=type;run(false,&f.button);
    }
    gInventory.item.actual=LLAssetType::AT_ANIMATION;gInventory.item.type=LLAssetType::AT_OBJECT;
    run(false,&f.button);gInventory.item.type=LLAssetType::AT_ANIMATION;
    run(true,&f.button);
    std::cout<<"Native animation preview route: 256 state combinations and type/root/recovery checks passed\n";
}
"""
with tempfile.TemporaryDirectory() as temp:
    file, binary = Path(temp)/"preview.cpp", Path(temp)/"preview"
    file.write_text(source)
    subprocess.run(["c++","-std=c++20","-Wall","-Wextra","-Werror",str(file),"-o",str(binary)],check=True)
    subprocess.run([str(binary)],check=True)
