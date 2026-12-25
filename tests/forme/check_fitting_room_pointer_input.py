#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Exercise the actual fitting room pointer handlers with a synthetic UI."""
from pathlib import Path
import subprocess
import tempfile
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]
NEWVIEW = ROOT / "indra/newview"
cpp = (NEWVIEW / "fsforme_fittingroom.cpp").read_text()
header = (NEWVIEW / "fsforme_fittingroom.h").read_text()
view = (ROOT / "indra/llui/llview.cpp").read_text()
assert "return gFocusMgr.getMouseCapture() == this;" in view
transform = view[view.index("bool LLView::localRectToOtherView("):view.index("class CompareByTabOrder")]
assert "getVisible()" not in transform and "isInVisibleChain()" not in transform
assert "LLView* avatarInputCanvas() const;" in header
for locale in ("en", "ru"):
    root = ET.parse(NEWVIEW / f"skins/default/xui/{locale}/floater_forme_fitting_room.xml").getroot()
    assert root.find(".//panel[@name='avatar_stage']/panel[@name='avatar_preview_canvas']") is not None
fullscreen = cpp[cpp.index("void FSForMeFittingRoom::setLookbookFullscreenMode("):
                 cpp.index("void FSForMeFittingRoom::navigateLookbookPhoto(")]
assert 'getChild<LLView>("avatar_stage")->setVisible(!mLookbookFullscreenMode);' in fullscreen
start = cpp.index("LLView* FSForMeFittingRoom::avatarInputCanvas() const")
end = cpp.index("void FSForMeFittingRoom::drawAvatarPreview()", start)
handlers = cpp[start:end]
source = r"""
#include <cassert>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>
using S32=int;
using F32=float;
using MASK=int;
struct LLRect {
    int l=0,t=0,r=0,b=0;
    int getWidth() const { return r-l; }
    bool pointInRect(int x,int y) const { return l<=x&&x<r&&b<=y&&y<t; }
};
struct LLView {
    bool visible=true, conversion=true;
    LLRect rect{38,600,388,390};
    bool isInVisibleChain() const { return visible; }
    LLRect getLocalRect() const { return rect; }
    template<class T> bool localRectToOtherView(LLRect value,LLRect* out,const T*) const {
        *out=value; return conversion; // Like the real API, visibility is not tested here.
    }
};
struct {const void* capture=nullptr; int releases=0;
    void setMouseCapture(const void* owner) { if(!owner)++releases; capture=owner; }
} gFocusMgr;
struct LLFloater {
    int downs=0,ups=0,hovers=0,wheels=0,fronts=0;
    bool visible=true,minimized=false;
    LLRect getLocalRect() const { return {0,730,980,0}; }
    bool isInVisibleChain() const { return visible; }
    bool isMinimized() const { return minimized; }
    bool hasMouseCapture() const { return gFocusMgr.capture==this; }
    void bringToFront(S32,S32) { ++fronts; }
    bool handleMouseDown(S32,S32,MASK) { ++downs; return false; }
    bool handleMouseUp(S32,S32,MASK) { ++ups; return false; }
    bool handleHover(S32,S32,MASK) { ++hovers; return false; }
    bool handleScrollWheel(S32,S32,S32) { ++wheels; return false; }
};
struct Preview {
    std::vector<float> rotations,tilts,zooms;
    void rotate(float d) { rotations.push_back(d); }
    void tilt(float d) { tilts.push_back(d); }
};
struct FSForMeFittingRoom : LLFloater {
    bool mLookbookPreviewMode=false,mLookbookCompareMode=false,mLookbookFullscreenMode=false;
    bool mDraggingPreview=false;
    int mLastPreviewMouseX=0,mLastPreviewMouseY=0;
    Preview preview;
    Preview* mAvatarPreview=&preview;
    LLView widget;
    LLView* canvas=&widget;
    std::vector<int> navigation;
    template<class T> T* findChild(const char* name) const { assert(std::string(name)=="avatar_preview_canvas"); return canvas; }
    template<class T> T* getChild(const char* name) const { return findChild<T>(name); }
    void navigateLookbookPhoto(int delta) { navigation.push_back(delta); }
    void adjustCameraZoom(float delta) { preview.zooms.push_back(delta); }
    LLView* avatarInputCanvas() const;
    bool handleMouseDown(S32,S32,MASK);
    bool handleMouseUp(S32,S32,MASK);
    bool handleHover(S32,S32,MASK);
    bool handleScrollWheel(S32,S32,S32);
};
""" + handlers + r"""
bool near(float a,float b) { return std::abs(a-b)<0.00001f; }
int main() {
    // The test coordinates lie on the canvas and strictly outside fullscreen
    // left/right click zones at width 980.
    constexpr int x=220,y=500;
    FSForMeFittingRoom f;
    assert(f.handleMouseDown(x,y,0)&&f.mDraggingPreview&&f.hasMouseCapture());
    assert(f.handleHover(x+10,y+5,0)&&near(f.preview.rotations.back(),-0.12f)&&near(f.preview.tilts.back(),-0.04f));
    assert(f.handleScrollWheel(x,y,2)&&near(f.preview.zooms.back(),-0.44f));
    assert(f.handleMouseUp(x,y,0)&&!f.mDraggingPreview&&!f.hasMouseCapture());
    assert(f.fronts==1&&f.downs==0&&f.wheels==0&&f.hovers==0&&f.ups==0);
    // In every inactive state, direct pointer input follows the native base
    // fallback, not the invisible live camera.
    for(int state=0;state<8;++state) {
        f=FSForMeFittingRoom{};
        f.mAvatarPreview=&f.preview;f.canvas=&f.widget;
        if(state==0)f.mLookbookPreviewMode=true;
        if(state==1)f.mLookbookCompareMode=true;
        if(state==2){f.mLookbookFullscreenMode=true;f.widget.visible=false;}
        if(state==3)f.widget.visible=false;
        if(state==4)f.visible=false;
        if(state==5)f.minimized=true;
        if(state==6)f.canvas=nullptr;
        if(state==7)f.mAvatarPreview=nullptr;
        assert(!f.handleMouseDown(x,y,0)&&!f.mDraggingPreview&&!f.hasMouseCapture());
        assert(!f.handleScrollWheel(x,y,2)&&f.preview.zooms.empty());
        assert(f.downs==1&&f.wheels==1&&f.fronts==0);
    }
    f=FSForMeFittingRoom{};f.mAvatarPreview=&f.preview;f.canvas=&f.widget;
    f.widget.conversion=false;
    assert(!f.handleMouseDown(x,y,0)&&!f.handleScrollWheel(x,y,2));
    f.widget.conversion=true;
    assert(!f.handleMouseDown(500,y,0)&&!f.handleScrollWheel(500,y,2));
    // Fullscreen navigation remains ahead of live eligibility.
    f.mLookbookFullscreenMode=true;f.widget.visible=false;
    assert(f.handleMouseDown(20,y,0)&&f.handleMouseDown(970,y,0));
    assert((f.navigation==std::vector<int>{-1,1})&&!f.hasMouseCapture());
    // Existing owned drag is relinquished when the canvas/mode becomes inactive.
    for(int state=0;state<5;++state) {
        f=FSForMeFittingRoom{};f.mAvatarPreview=&f.preview;f.canvas=&f.widget;
        assert(f.handleMouseDown(x,y,0));
        if(state==0)f.mLookbookPreviewMode=true;
        if(state==1)f.mLookbookCompareMode=true;
        if(state==2)f.mLookbookFullscreenMode=true;
        if(state==3)f.widget.visible=false;
        if(state==4)f.minimized=true;
        int released=gFocusMgr.releases;
        assert(!f.handleHover(x+10,y+5,0));
        assert(!f.mDraggingPreview&&!f.hasMouseCapture()&&gFocusMgr.releases==released+1);
        assert(f.preview.rotations.empty()&&f.preview.tilts.empty()&&f.hovers==1);
    }
    f=FSForMeFittingRoom{};f.mAvatarPreview=&f.preview;f.canvas=&f.widget;
    int other=0;
    assert(f.handleMouseDown(x,y,0));
    gFocusMgr.setMouseCapture(&other);
    int released=gFocusMgr.releases;
    assert(!f.handleHover(x+10,y+5,0)&&gFocusMgr.capture==&other&&gFocusMgr.releases==released);
    assert(!f.mDraggingPreview&&f.preview.rotations.empty());
    f.mDraggingPreview=true;
    assert(!f.handleMouseUp(x,y,0)&&gFocusMgr.capture==&other&&gFocusMgr.releases==released);
    assert(!f.mDraggingPreview&&f.ups==1);
    gFocusMgr.setMouseCapture(nullptr);
    assert(f.handleMouseDown(x,y,0)&&f.handleMouseUp(x,y,0)); // recovery
    std::cout << "Fitting room pointer input: live, static, hidden and capture transitions passed\n";
}
"""
with tempfile.TemporaryDirectory() as temp:
    file = Path(temp) / "fitting_pointer.cpp"
    binary = Path(temp) / "fitting_pointer"
    file.write_text(source)
    subprocess.run(["c++", "-std=c++20", "-Wall", "-Wextra", "-Werror",
                    str(file), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
