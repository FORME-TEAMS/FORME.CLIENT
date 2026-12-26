#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Synthetic local comparison-state regression; no viewer, photo, GL or file loading."""
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
source = (ROOT / "indra/newview/fsforme_fittingroom.cpp").read_text(encoding="utf-8")


def method(name):
    start = source.index(name)
    opening = source.index("{", start)
    depth = 1
    end = opening + 1
    while depth:
        depth += (source[end] == "{") - (source[end] == "}")
        end += 1
    return source[start:end]


methods = "\n".join(method(name) for name in (
    "bool FSForMeFittingRoom::lookbookCompareSlotReady(",
    "bool FSForMeFittingRoom::lookbookCompareReady(",
    "void FSForMeFittingRoom::clearLookbookCompareSlot(",
    "void FSForMeFittingRoom::syncLookbookCompareControls(",
    "void FSForMeFittingRoom::reconcileLookbookCompareSlots(",
))
rebuild = method("void FSForMeFittingRoom::rebuildLookbook(")
assign = method("void FSForMeFittingRoom::assignLookbookCompareSlot(")
assert "reconcileLookbookCompareSlots(entries);" in rebuild
assert rebuild.count("loadFormeLookbook()") == 1
assert assign.count("loadFormeLookbook()") == 1
assert assign.count("getFetchedTextureFromFile(") == 1
assert "if (texture.isNull())" in assign and "reconcileLookbookCompareSlots(entries);" in assign
assert "loadFormeLookbook()" not in methods and "getFetchedTextureFromFile" not in methods
for label in ("lookbook_compare_a", "lookbook_compare_b", "lookbook_compare"):
    i = source.index(f'getChild<LLButton>("{label}")->setClickedCallback')
    block = source[i:source.index("});", i)]
    assert "isInVisibleChain()" in block and "isInEnabledChain()" in block and "mLookbookFullscreenMode" in block
    assert "ctrl == button" in block or "ctrl != button" in block

fixture = r"""
#include <cassert>
#include <cstddef>
#include <iostream>
#include <vector>
#include <map>
#include <string>
struct Ptr {
    bool value = false;
    bool notNull() const { return value; }
    Ptr& operator=(std::nullptr_t) { value = false; return *this; }
};
struct Row {
    std::string id;
    const Row& operator[](const char*) const { return *this; }
    std::string asString() const { return id; }
};
struct LLSD {
    std::vector<Row> rows;
    using array_const_iterator = std::vector<Row>::const_iterator;
    array_const_iterator beginArray() const { return rows.begin(); }
    array_const_iterator endArray() const { return rows.end(); }
};
struct LLButton {
    bool enabled = true;
    std::string label;
    void setLabel(const std::string& value) { label = value; }
    void setEnabled(bool value) { enabled = value; }
};
struct FSForMeFittingRoom {
    std::string mLookbookCompareAId, mLookbookCompareBId;
    Ptr mLookbookCompareATexture, mLookbookCompareBTexture;
    int mLookbookCompareAWidth = 11, mLookbookCompareAHeight = 12;
    int mLookbookCompareBWidth = 13, mLookbookCompareBHeight = 14;
    bool mLookbookCompareMode = false;
    std::map<std::string,LLButton> buttons;
    template<class T> T* getChild(const std::string& name) { return &buttons[name]; }
    bool lookbookCompareSlotReady(bool first) const;
    bool lookbookCompareReady() const;
    void clearLookbookCompareSlot(bool first);
    void syncLookbookCompareControls();
    void reconcileLookbookCompareSlots(const LLSD& entries);
};
""" + methods + r"""
int main() {
    FSForMeFittingRoom r;
    r.syncLookbookCompareControls();
    assert(!r.buttons["lookbook_compare"].enabled);
    assert(r.buttons["lookbook_compare_a"].label=="A" && r.buttons["lookbook_compare_b"].label=="B");
    r.mLookbookCompareAId="one"; r.mLookbookCompareATexture.value=true;
    r.syncLookbookCompareControls();
    assert(r.buttons["lookbook_compare_a"].label=="A ✓" && !r.buttons["lookbook_compare"].enabled);
    r.mLookbookCompareBId="two"; // old ID-only gate would accept a missing texture
    assert(!r.mLookbookCompareAId.empty() && !r.mLookbookCompareBId.empty() && r.mLookbookCompareAId!=r.mLookbookCompareBId);
    r.mLookbookCompareMode=true; r.syncLookbookCompareControls();
    assert(!r.buttons["lookbook_compare"].enabled && !r.mLookbookCompareMode);
    r.mLookbookCompareBTexture.value=true;
    r.mLookbookCompareBId="one"; r.syncLookbookCompareControls();
    assert(!r.lookbookCompareReady() && !r.buttons["lookbook_compare"].enabled);
    r.mLookbookCompareBId="two"; r.syncLookbookCompareControls();
    assert(r.buttons["lookbook_compare"].enabled && r.buttons["lookbook_compare_b"].label=="B ✓");
    r.mLookbookCompareMode=true;
    r.reconcileLookbookCompareSlots(LLSD{{{"one"},{"two"},{"other"}}});
    assert(r.mLookbookCompareMode && r.lookbookCompareReady());
    r.reconcileLookbookCompareSlots(LLSD{{{"two"}}});
    assert(r.mLookbookCompareAId.empty() && !r.mLookbookCompareATexture.notNull() && r.mLookbookCompareAWidth==512 && r.mLookbookCompareAHeight==307);
    assert(r.mLookbookCompareBId=="two" && r.mLookbookCompareBTexture.notNull());
    assert(!r.mLookbookCompareMode && !r.buttons["lookbook_compare"].enabled && r.buttons["lookbook_compare_a"].label=="A");
    r.mLookbookCompareAId="three"; r.mLookbookCompareATexture.value=true;
    r.reconcileLookbookCompareSlots(LLSD{{{"three"},{"two"}}});
    assert(r.lookbookCompareReady() && r.buttons["lookbook_compare"].enabled);
    r.reconcileLookbookCompareSlots(LLSD{});
    assert(r.mLookbookCompareAId.empty() && r.mLookbookCompareBId.empty() && !r.lookbookCompareReady());
    assert(r.mLookbookCompareBWidth==512 && r.mLookbookCompareBHeight==307 && r.buttons["lookbook_compare_b"].label=="B");
    std::cout << "Lookbook compare slots: all synthetic assertions passed\n";
}
"""
with tempfile.TemporaryDirectory() as tmp:
    path = Path(tmp)
    (path / "fixture.cpp").write_text(fixture, encoding="utf-8")
    subprocess.check_call(["c++", "-std=c++20", "-Wall", "-Wextra", "-Werror",
                           str(path / "fixture.cpp"), "-o", str(path / "fixture")])
    subprocess.check_call([str(path / "fixture")])
