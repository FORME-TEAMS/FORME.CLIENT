#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Pure folder path and local UI routing regressions; no viewer build or live inventory."""
from pathlib import Path
import tempfile
import subprocess
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]
VIEW = ROOT / "indra/newview"
source = (VIEW / "fsformeinventory.cpp").read_text()
assert "formeinventoryfolder.h" in (VIEW / "CMakeLists.txt").read_text()
for locale in ("en", "ru"):
    root = ET.parse(VIEW / f"skins/default/xui/{locale}/floater_forme_inventory.xml").getroot()
    surface = root.find(".//panel[@name='items_surface']")
    heading = surface.find("./text[@name='items_heading']")
    up = surface.find("./button[@name='folder_up']")
    count = surface.find("./text[@name='inventory_count']")
    assert up is not None and up.get("enabled") == "false" and up.get("tool_tip")
    assert heading.get("parse_urls") == "false" and heading.get("use_ellipses") == "true"
    def rect(n):
        x,y,w,h = map(int,(n.get("left"),n.get("top"),n.get("width"),n.get("height")))
        return x,y,x+w,y+h
    u = rect(up)
    assert 0 <= u[0] < u[2] <= int(surface.get("width"))
    for n in (heading,count):
        r=rect(n)
        assert u[2] <= r[0] or r[2] <= u[0] or u[3] <= r[1] or r[3] <= u[1]
    assert surface.find("./button[@name='folder_back']") is not None
assert "if (folder_path) collectItems(mFolder, all, visited);" in source
assert "if (!folder_path)" in source and "folder_path = inventoryFolderPath(root, root);" in source
assert 'mCategory != "recent" && folder_path && folder_path->parent.notNull()' in source
assert 'mCategory != "recent" && folder != nullptr' in source
for name in ("open_folder","folder_back","folder_up"):
    assert f'folderActionAllowed(ctrl, getChild<LLButton>("{name}"), mDirty, mCategory)' in source
assert '!dirty && category != "recent" && control == button' in source
assert "button->isInVisibleChain() && button->isInEnabledChain()" in source
assert 'if (recent) return "Недавние · все папки";' in source
fixture = r"""
#include "formeinventoryfolder.h"
#include <cassert>
#include <map>
#include <iostream>
using namespace ForMeInventoryFolder;
int main() {
    std::map<int,Category<int>> values{{2,{1,"A"}},{3,{2,"B"}},{4,{3,"C"}},
                                      {6,{7,"cycle"}},{7,{6,"cycle"}},{8,{99,"orphan"}},
                                      {9,{9,"self"}},{10,{0,"null"}}};
    int reads=0;
    auto lookup=[&](int id)->std::optional<Category<int>> {
        ++reads;const auto it=values.find(id);
        if(it==values.end()) return std::nullopt;
        return it->second;
    };
    auto root=trace(1,1,true,lookup);
    assert(root && root->parent==0 && root->names.empty() && reads==0);
    auto nested=trace(1,4,true,lookup);
    assert(nested && nested->parent==3 && (nested->names==std::vector<std::string>{"A","B","C"}));
    for(auto invalid:{0,6,7,8,9,10,99}) assert(!trace(1,invalid,true,lookup));
    assert(!trace(0,4,true,lookup) && !trace(1,4,false,lookup));
    reads=0;assert(!trace(1,1,false,lookup) && reads==0);
    // Exactly 32 category edges accepted; 33 is refused without reading the 33rd.
    for(int id=101;id<=133;++id) values[id]={id==101?1:id-1,std::to_string(id)};
    reads=0;auto max=trace(1,132,true,lookup);assert(max && max->names.size()==32 && reads==32);
    reads=0;assert(!trace(1,133,true,lookup) && reads==32);
    values[3]={99,"moved"};assert(!trace(1,4,true,lookup));
    values[3]={1,"B"};auto recovered=trace(1,4,true,lookup);
    assert(recovered && recovered->parent==3 && (recovered->names==std::vector<std::string>{"B","C"}));
    std::cout << "Inventory folder path: root, ancestry, invalid, depth and recovery PASS\n";
}
"""
with tempfile.TemporaryDirectory() as d:
    cpp=Path(d)/"folder.cpp"; binary=Path(d)/"folder"
    cpp.write_text(fixture)
    subprocess.run(["c++","-std=c++20","-Wall","-Wextra","-Werror","-I",str(VIEW),str(cpp),"-o",str(binary)],check=True)
    subprocess.run([str(binary)],check=True)
