#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Exercise the actual independent inventory detail reset with synthetic items."""
from pathlib import Path
import subprocess
import tempfile
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]
NEWVIEW = ROOT / "indra/newview"
cpp = (NEWVIEW / "fsformeinventory.cpp").read_text()
header = (NEWVIEW / "fsformeinventory.h").read_text()
assert "void clearSelectionDetails();" in header
for locale in ("en", "ru"):
    root = ET.parse(NEWVIEW / f"skins/default/xui/{locale}/floater_forme_inventory.xml").getroot()
    thumbnail = root.find(".//thumbnail[@name='detail_thumbnail']")
    assert thumbnail is not None and thumbnail.get("image_name") is None
    assert root.find(".//text[@name='detail_name']").text == "Выберите предмет"
    favorite = root.find(".//button[@name='detail_favorite']")
    assert favorite.get("label") == "В избранное" and favorite.get("enabled") == "false"
    assert favorite.get("control_name") is None
    assert root.find(".//button[@name='apply']").get("enabled") == "false"
    assert root.find(".//button[@name='preview_animation']").get("enabled") == "false"
    assert root.find(".//button[@name='open_folder']").get("enabled") == "false"
native = (NEWVIEW / "llthumbnailctrl.cpp").read_text()
assert "setValue(LLSD());" in native[native.index("void LLThumbnailCtrl::clearTexture()"):native.index("void LLThumbnailCtrl::setValue(")]
assert "unloadImage();" in native[native.index("void LLThumbnailCtrl::setValue("):native.index("bool LLThumbnailCtrl::handleHover(")]
unload = native[native.index("void LLThumbnailCtrl::unloadImage()"):]
for statement in ("mImageAssetID = LLUUID::null;", "mTexturep = nullptr;", "mImagep = nullptr;"):
    assert statement in unload
native_control = (ROOT / "indra/llui/lluictrl.cpp").read_text()
assert "if (mControlVariable)" in native_control[native_control.index("bool LLUICtrl::setControlValue("):native_control.index("void LLUICtrl::setControlVariable(")]
reopen_start = cpp.index("void FSForMeInventoryBrowser::onOpen(")
reopen_end = cpp.index("void FSForMeInventoryBrowser::changed(", reopen_start)
reopen = cpp[reopen_start:reopen_end]
assert "clearSelectionDetails();" in reopen
filter_start = cpp.index("    if (mSelectedItem.notNull() && std::find(mVisibleItems.begin()", cpp.index("void FSForMeInventoryBrowser::rebuild()"))
filter_end = cpp.index("    const S32 pages", filter_start)
invalidation = cpp[filter_start:filter_end]
select_start = cpp.index("void FSForMeInventoryBrowser::selectItem(")
select_end = cpp.index("void FSForMeInventoryBrowser::applySelected()", select_start)
select = cpp[select_start:select_end]
folder_start = cpp.index("using InventoryFolderPath =")
folder_end = cpp.index("std::string inventoryFolderHeading", folder_start)
folder_path = cpp[folder_start:folder_end]
# Actual native methods operate on fake controls and item IDs only; no
# inventory mutation, image fetch or real viewer execution occurs.
source = r"""
#include "formeinventoryfolder.h"
#include <algorithm>
#include <cassert>
#include <iostream>
#include <map>
#include <string>
#include <vector>
using S32=int;
using F64=double;
using LLStringExplicit=std::string;
constexpr S32 CARD_COUNT=20;
struct LLUUID {
    int id=0;
    bool notNull() const { return id!=0; }
    bool isNull() const { return id==0; }
    void setNull() { id=0; }
    std::string asString() const { return std::to_string(id); }
    bool operator==(const LLUUID&)const=default;
    bool operator<(const LLUUID& b)const{return id<b.id;}
};
struct LLSD {
    std::string value;
    LLSD()=default;
    LLSD(LLUUID id):value(id.asString()){}
    LLSD(std::string text):value(std::move(text)){}
};
struct Control {
    std::string text,label,thumbnail;
    bool enabled=true,toggle=false;
    void setText(const std::string& value) { text=value; }
    void setLabel(const std::string& value) { label=value; }
    void setEnabled(bool value) { enabled=value; }
    void setToggleState(bool value) { toggle=value; }
    void setValue(const LLSD& value) { thumbnail=value.value; }
    void clearTexture() { thumbnail.clear(); }
};
using LLThumbnailCtrl=Control;
using LLTextBox=Control;
using LLButton=Control;
struct LLAssetType { enum Type {AT_CLOTHING,AT_BODYPART,AT_OBJECT,AT_ANIMATION}; };
struct Item {
    LLUUID id;
    LLAssetType::Type type=LLAssetType::AT_OBJECT;
    LLAssetType::Type getType() const { return type; }
    LLAssetType::Type getActualType() const { return type; }
    int getInventoryType() const { return 1; }
    int getFlags() const { return 0; }
    LLUUID getThumbnailUUID() const { return {id.id+100}; }
    std::string getName() const { return "item "+id.asString(); }
    LLUUID getParentUUID() const { return {5}; }
    LLUUID getCreatorUUID() const { return {6}; }
    int getCreationDate() const { return 1; }
    std::string getDescription() const { return "description "+id.asString(); }
};
struct Category { std::string getName() const { return "folder"; } LLUUID getParentUUID() const { return {}; } };
struct Inventory {
    Item first{{1}},second{{2}};Category folder;
    Item* getItem(const LLUUID& id) { if(id.id==1)return &first;if(id.id==2)return &second;return nullptr; }
    Category* getCategory(const LLUUID& id) { return id.id==5?&folder:nullptr; }
    LLUUID getRootFolderID() const { return {5}; }
} gInventory;
std::string utf8str_truncate(const std::string& value, S32 limit) { return value.substr(0, static_cast<size_t>(limit)); }
bool get_is_favorite(const LLUUID& id) { return id.id==1; }
struct LLInventoryIcon { static std::string getIconName(int,int,int) { return "icon"; } };
struct LLDate { explicit LLDate(F64){} std::string asString() const { return "date"; } };
struct Preview { void reset(){} void setPreviewActive(bool){} };
struct FSForMeInventoryBrowser {
    std::map<std::string,Control> controls;
    template<class T> T* getChild(const std::string& key) { return &controls[key]; }
    LLUUID mSelectedItem,mFolder;
    bool mDirty=true;
    std::string mCategory="all";
    int mPage=0;
    std::vector<LLUUID> mVisibleItems,mRecentItems;
    Preview* mAvatarPreview=nullptr;
    void onOpen(const LLSD&);
    void clearSelectionDetails();
    void selectItem(const LLUUID&);
    void invalidateOutsideFilter();
    void assertCleared() {
        assert(mSelectedItem.isNull());
        assert(controls.at("detail_name").text=="Выберите предмет");
        assert(controls.at("detail_thumbnail").thumbnail.empty());
        assert(controls.at("detail_type").text.empty()&&controls.at("detail_folder").text.empty());
        assert(controls.at("detail_creator").text.empty()&&controls.at("detail_created").text.empty());
        assert(controls.at("detail_description").text=="Информация о выбранном предмете появится здесь.");
        const auto& favorite=controls.at("detail_favorite");
        assert(favorite.label=="В избранное"&&!favorite.toggle&&!favorite.enabled);
        assert(!controls.at("apply").enabled&&!controls.at("open_folder").enabled&&!controls.at("preview_animation").enabled);
    }
};
""" + folder_path + reopen + select + "void FSForMeInventoryBrowser::invalidateOutsideFilter(){\n" + invalidation + r"""
}
int main() {
    FSForMeInventoryBrowser f;
    f.mVisibleItems={{1},{2}};
    f.selectItem({1});
    assert(f.mSelectedItem.id==1&&f.controls.at("detail_thumbnail").thumbnail=="101");
    assert(f.controls.at("detail_favorite").toggle&&f.controls.at("detail_favorite").enabled);
    assert(f.controls.at("apply").enabled&&f.controls.at("open_folder").enabled);
    f.mCategory="recent";f.selectItem({1});assert(!f.controls.at("open_folder").enabled);
    f.mCategory="all";f.selectItem({1});assert(f.controls.at("open_folder").enabled);
    f.onOpen(LLSD{});f.assertCleared(); // same instance reopened
    f.selectItem({1});f.mVisibleItems={{1},{2}};f.invalidateOutsideFilter();
    assert(f.mSelectedItem.id==1&&f.controls.at("detail_thumbnail").thumbnail=="101");
    f.mVisibleItems={{2}};f.invalidateOutsideFilter();f.assertCleared();
    // Valid replacement recovers the normal selection display and action state.
    f.selectItem({2});
    assert(f.mSelectedItem.id==2&&f.controls.at("detail_name").text=="item 2");
    assert(f.controls.at("detail_thumbnail").thumbnail=="102");
    assert(!f.controls.at("detail_favorite").toggle&&f.controls.at("detail_favorite").enabled);
    assert(f.controls.at("apply").enabled&&f.controls.at("open_folder").enabled);
    f.mDirty=false;f.selectItem({99});assert(f.mDirty);f.assertCleared();
    f.invalidateOutsideFilter();f.assertCleared(); // subsequent rebuild does not restore stale details
    gInventory.first.type=LLAssetType::AT_ANIMATION;
    f.selectItem({1});assert(f.controls.at("preview_animation").enabled&&!f.controls.at("apply").enabled);
    f.onOpen(LLSD{});f.assertCleared();
    gInventory.first.type=LLAssetType::AT_OBJECT;
    f.selectItem({1});
    assert(f.mSelectedItem.id==1&&f.controls.at("detail_thumbnail").thumbnail=="101");
    assert(f.controls.at("detail_favorite").toggle&&f.controls.at("apply").enabled);
    std::cout << "Inventory detail reset: reopen, filter, missing ID and valid recovery passed\n";
}
"""
with tempfile.TemporaryDirectory() as temp:
    file = Path(temp) / "inventory_detail.cpp"
    binary = Path(temp) / "inventory_detail"
    file.write_text(source)
    subprocess.run(["c++", "-std=c++20", "-Wall", "-Wextra", "-Werror",
                    "-I", str(NEWVIEW), str(file), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
