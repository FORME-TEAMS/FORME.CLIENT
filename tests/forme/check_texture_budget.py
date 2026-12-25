#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Exercise the actual preference refresh and slider arithmetic in a synthetic UI."""
from pathlib import Path
import subprocess
import tempfile
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]
pref = (ROOT / "indra/newview/llfloaterpreference.cpp").read_text()
slider = (ROOT / "indra/llui/llslider.cpp").read_text()
wrapper = (ROOT / "indra/llui/llsliderctrl.cpp").read_text()
engine = (ROOT / "indra/newview/llviewertexture.cpp").read_text()
header = (ROOT / "indra/newview/llviewertexture.h").read_text()
assert "MIN_VRAM_BUDGET = 768.f" in header
assert "llmax(llmin(budget - 512.f, budget * 0.8f), MIN_VRAM_BUDGET)" in engine
xui = ROOT / "indra/newview/skins/default/xui"
assert ET.parse(xui / "en/floater_preferences.xml").find(".//panel[@name='display']").get("filename") == "panel_preferences_graphics1.xml"
control = ET.parse(xui / "en/panel_preferences_graphics1.xml").find(".//slider[@name='RenderMaxVRAMBudget']")
assert control.get("control_name") == "RenderMaxVRAMBudget"
assert control.get("enabled_control") == "FSLimitTextureVRAMUsage"
assert control.get("increment") == "16"
assert ET.parse(xui / "ru/panel_preferences_graphics1.xml").find(".//slider[@name='RenderMaxVRAMBudget']") is not None
assert "setControlValue(getValueF32());" in wrapper[wrapper.index("void LLSliderCtrl::onCommit()"):wrapper.index("void LLSliderCtrl::setRect(")]

start = pref.index('    auto max_texmem = getChild<LLSliderCtrl>("RenderMaxVRAMBudget");')
refresh = pref[start:pref.index("    // </FS:minerjr>", start)]
set_value = slider[slider.index("void LLSlider::setValue(F32"):slider.index("void LLSlider::updateThumbRect()")]
fraction = slider[slider.index("void LLSlider::updateThumbRect()"):]
fraction = fraction[fraction.index("    const S32 DEFAULT_THUMB_SIZE"):fraction.index("    S32 thumb_width")]
wrapper_set = wrapper[wrapper.index("void LLSliderCtrl::setValue(F32"):wrapper.index("bool LLSliderCtrl::setLabelArg")]
# Only the native arithmetic bodies and refresh statements are extracted.
# This does not instantiate the real viewer or simulate GPU allocation.
source = r"""
#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>
using F32 = float;
using S32 = int;
using U32 = unsigned int;
using std::fmod;
template<class T> T llmax(T a, T b) { return std::max(a,b); }
template<class T> T llclamp(T a, T lo, T hi) { return std::max(lo,std::min(a,hi)); }
constexpr F32 MIN_VRAM_BUDGET=768.f;
U32 gSavedSettings=768;
struct { U32 mVRAM=0; } gGLManager;
template<class T> struct LLCachedControl {
    const T& value;
    LLCachedControl(const T& v, const char*, T):value(v){}
    operator const T&() const { return value; }
};
struct LLF32UICtrl {
    F32 value=768.f;
    F32 getValueF32() const { return value; }
    void setValue(F32 v) { value=v; }
};
struct LLSlider : LLF32UICtrl {
    F32 mMinValue=0.f, mMaxValue=4096.f, mIncrement=16.f;
    F32 position=0.f;
    unsigned writes=0;
    void setControlValue(F32 v) { ++writes; gSavedSettings=static_cast<U32>(v); }
    void setValue(F32 value, bool from_event=false);
    void updateThumbRect();
};
struct LLSliderCtrl {
    LLSlider slider;
    LLSlider* mSlider=&slider;
    F32 mValue=768.f;
    void setMinValue(F32 v) { mSlider->mMinValue=v; mSlider->updateThumbRect(); }
    void setMaxValue(F32 v) { mSlider->mMaxValue=v; mSlider->updateThumbRect(); }
    void setValue(F32 v, bool from_event=false);
    void updateText() {}
} control;
template<class T> T* getChild(const char*) { return &control; }
""" + set_value + "void LLSlider::updateThumbRect(){\n" + fraction + r"""
    (void)DEFAULT_THUMB_SIZE;
    assert(std::isfinite(t));
    assert(t>=0.f && t<=1.f);
    position=t;
}
""" + wrapper_set + "void refresh(){\n" + refresh + r"""
}
int main() {
    unsigned cases=0;
    for(U32 detected : {0u, 256u, 767u, 768u, 769u, 783u, 784u, 792u, 1024u, 4095u, 4096u, 65535u})
        for(U32 saved : {0u, 752u, 768u, 769u, 783u, 784u, 792u, 4096u, 65536u}) {
            gGLManager.mVRAM=detected;
            gSavedSettings=saved;
            control.slider.value=4096.f; // Previous UI state may exceed a changed range.
            control.slider.writes=0;
            refresh();
            const F32 expectedMax=static_cast<F32>(std::max(768u,detected-detected%16u));
            assert(control.slider.mMinValue==768.f && control.slider.mMaxValue==expectedMax);
            assert(control.mValue>=768.f && control.mValue<=expectedMax);
            assert(std::fmod(control.mValue-768.f,16.f)==0.f);
            assert(gSavedSettings==saved && control.slider.writes==0);
            ++cases;
        }
    // A user operation still reaches the native non-event write branch.
    gGLManager.mVRAM=4096; gSavedSettings=768; refresh();
    control.setValue(1024.f,false);
    assert(control.slider.writes==1 && gSavedSettings==1024);
    // Legitimate fixed and temporary inverted ranges must have finite travel.
    control.slider.mMinValue=768.f; control.slider.mMaxValue=768.f;
    control.slider.updateThumbRect(); assert(control.slider.position==0.f);
    control.slider.mMaxValue=512.f;
    control.slider.updateThumbRect(); assert(control.slider.position==0.f);
    std::cout << "Texture budget UI: " << cases << " refresh cases, finite fixed/inverted ranges and native write gate passed\n";
}
"""
with tempfile.TemporaryDirectory() as temp:
    file = Path(temp) / "texture_budget.cpp"
    binary = Path(temp) / "texture_budget"
    file.write_text(source)
    subprocess.run(["c++", "-std=c++20", "-Wall", "-Wextra", "-Werror",
                    str(file), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
