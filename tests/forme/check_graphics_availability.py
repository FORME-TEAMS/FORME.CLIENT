#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Check native graphics control availability against actual feature masks."""
from pathlib import Path
import subprocess
import tempfile
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]
NEWVIEW = ROOT / "indra/newview"
xui = NEWVIEW / "skins/default/xui"
assert ET.parse(xui / "en/floater_preferences.xml").find(".//panel[@name='display']").get("filename") == "panel_preferences_graphics1.xml"
en = ET.parse(xui / "en/panel_preferences_graphics1.xml")
ru = ET.parse(xui / "ru/panel_preferences_graphics1.xml")
controls = {
    "UseSSAO": ("check_box", "RenderDeferredSSAO"),
    "UseDoF": ("check_box", "RenderDepthOfField"),
    "ShadowDetail": ("combo_box", "RenderShadowDetail"),
    "Mirrors": ("check_box", "RenderMirrors"),
}
for name, (tag, setting) in controls.items():
    node = en.find(f".//{tag}[@name='{name}']")
    assert node.get("control_name") == setting
    assert node.find(f"./{tag}.commit_callback").get("function") == "Pref.RenderOptionUpdate"
    assert ru.find(f".//{tag}[@name='{name}']") is not None

# Feature availability is the first column, not the recommended value.
def masks(file):
    lists = {}
    current = None
    for line in file.read_text().splitlines():
        terms = line.split("//", 1)[0].split()
        if not terms:
            continue
        if terms[0] == "list":
            current = terms[1]
            lists[current] = {}
        elif current and len(terms) >= 3:
            lists[current][terms[0]] = int(terms[1])
    return lists

for file in ("featuretable.txt", "featuretable_mac.txt"):
    lists = masks(NEWVIEW / file)
    # The initial feature list exposes all three; masks disable selectively.
    base = next(rows for rows in lists.values() if all(key in rows for key in
                ("RenderDeferredSSAO", "RenderShadowDetail", "RenderMirrors")))
    assert all(base[key] == 1 for key in ("RenderDeferredSSAO", "RenderShadowDetail", "RenderMirrors"))
    assert lists["safe"]["RenderMirrors"] == lists["GL3"]["RenderMirrors"] == 0
    assert lists["safe"]["RenderDeferredSSAO"] == lists["safe"]["RenderShadowDetail"] == 0
    if file.endswith("_mac.txt"):
        assert lists["TexUnit8orLess"]["RenderDeferredSSAO"] == 0
        assert "RenderShadowDetail" not in lists["TexUnit8orLess"]

feature = (NEWVIEW / "llfeaturemanager.cpp").read_text()
assert 'if (gGLManager.mNumTextureImageUnits <= 8)' in feature
assert 'maskFeatures("TexUnit8orLess");' in feature
assert 'cur_fi.mAvailable = mask_fi.mAvailable;' in feature
assert 'maskFeatures("safe");' in feature and 'maskFeatures("GL3");' in feature
pipeline = (NEWVIEW / "pipeline.cpp").read_text()
assert 'if ((RenderDeferredSSAO && !gCubeSnapshot) || RenderShadowDetail > 0)' in pipeline
pref = (NEWVIEW / "llfloaterpreference.cpp").read_text()
start = pref.index('    LLCheckBoxCtrl* ctrl_ssao = getChild<LLCheckBoxCtrl>("UseSSAO");')
end = pref.index("    enabled = false;", start)
availability = pref[start:end]
assert "setValue(" not in availability and "gSavedSettings" not in availability
assert 'mCommitCallbackRegistrar.add("Pref.RenderOptionUpdate",     boost::bind(&LLFloaterPreference::onRenderOptionEnable, this));' in pref
assert "refreshEnabledGraphics();" in pref[pref.index("void LLFloaterPreference::onRenderOptionEnable()"):
                                        pref.index("void LLFloaterPreference::onAvatarImpostorsEnable()")]
# Compile the actual refresh block with synthetic feature masks and controls.
# The later native disableUnavailableSettings() and renderer are not simulated.
source = r"""
#include <cassert>
#include <iostream>
#include <string>
struct Control {
    bool enabled=true;
    int selected=0;
    void setEnabled(bool value) { enabled=value; }
};
using LLCheckBoxCtrl=Control;
using LLComboBox=Control;
Control ssao,dof,shadow,mirrors;
template<class T> T* getChild(const char* name) {
    std::string id(name);
    if(id=="UseSSAO") return &ssao;
    if(id=="UseDoF") return &dof;
    assert(id=="ShadowDetail"); return &shadow;
}
Control* getChildView(const char* name) {
    assert(std::string(name)=="Mirrors"); return &mirrors;
}
struct LLFeatureManager {
    bool ao=true, shadows=true, mirror=true;
    static LLFeatureManager* getInstance() {
        static LLFeatureManager instance;
        return &instance;
    }
    bool isFeatureAvailable(const char* name) {
        std::string id(name);
        if(id=="RenderDeferredSSAO") return ao;
        if(id=="RenderShadowDetail") return shadows;
        assert(id=="RenderMirrors"); return mirror;
    }
};
void refresh() {
""" + availability + r"""
    (void)enabled;
}
int main() {
    unsigned cases=0;
    for(bool ao : {false,true})
        for(bool shadows : {false,true})
            for(bool mirror : {false,true})
                for(bool prior : {false,true})
                    for(int selected : {0,1,2}) {
                        auto* features=LLFeatureManager::getInstance();
                        features->ao=ao; features->shadows=shadows; features->mirror=mirror;
                        ssao=dof=shadow=mirrors={prior,selected};
                        refresh();
                        assert(ssao.enabled==ao && dof.enabled==ao);
                        assert(shadow.enabled==shadows && mirrors.enabled==mirror);
                        assert(ssao.selected==selected && dof.selected==selected &&
                               shadow.selected==selected && mirrors.selected==selected);
                        ++cases;
                    }
    std::cout << "Graphics availability: " << cases << " native refresh block cases passed\n";
}
"""
with tempfile.TemporaryDirectory() as temp:
    file = Path(temp) / "graphics.cpp"
    binary = Path(temp) / "graphics"
    file.write_text(source)
    subprocess.run(["c++", "-std=c++20", "-Wall", "-Wextra", "-Werror",
                    str(file), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)

# Reflection detail has its own mask; the existing parent gate still applies
# to all three reflection controls. Check the real XUI setting bindings.
reflection_controls = {
    "ReflectionDetail": ("combo_box", "RenderReflectionProbeDetail"),
    "ReflectionLevel": ("combo_box", "RenderReflectionProbeLevel"),
    "ScreenSpaceReflections": ("check_box", "RenderScreenSpaceReflections"),
}
for name, (tag, setting) in reflection_controls.items():
    node = en.find(f".//{tag}[@name='{name}']")
    assert node.get("control_name") == setting
    assert ru.find(f".//{tag}[@name='{name}']") is not None
assert tuple(item.get("value") for item in en.find(".//combo_box[@name='ReflectionDetail']").findall("combo_box.item")) == ("0", "1", "2")
combo = (ROOT / "indra/llui/llcombobox.cpp").read_text()
assert "setControlValue(item->getValue());" in combo[combo.index("void LLComboBox::onCommit()"):]
for file in ("featuretable.txt", "featuretable_mac.txt"):
    lists = masks(NEWVIEW / file)
    base = next(rows for rows in lists.values() if all(key in rows for key in
                ("RenderReflectionsEnabled", "RenderReflectionProbeDetail")))
    assert base["RenderReflectionsEnabled"] == base["RenderReflectionProbeDetail"] == 1
    assert lists["GL3"]["RenderReflectionsEnabled"] == lists["GL3"]["RenderReflectionProbeDetail"] == 0
    assert "RenderReflectionsEnabled" not in lists["safe"]
    if file == "featuretable.txt":
        assert lists["safe"]["RenderReflectionProbeDetail"] == 0
    else:
        assert "RenderReflectionProbeDetail" not in lists["safe"]

reflection_start = pref.index("    enabled = false;", start)
reflection_end = pref.index("    // now turn off any features that are unavailable", reflection_start)
reflection = pref[reflection_start:reflection_end]
assert "setValue(" not in reflection and "setControlValue(" not in reflection and "gSavedSettings.set" not in reflection
reflection_source = r"""
#include <cassert>
#include <iostream>
#include <string>
struct Control {
    bool enabled=true;
    int selected=0;
    void setEnabled(bool value) { enabled=value; }
};
Control detail,level,ssr;
Control* getChildView(const char* name) {
    std::string id(name);
    if(id=="ReflectionDetail") return &detail;
    if(id=="ReflectionLevel") return &level;
    assert(id=="ScreenSpaceReflections"); return &ssr;
}
struct LLFeatureManager {
    bool parent=true, ownDetail=true;
    static LLFeatureManager& instance() {
        static LLFeatureManager feature;
        return feature;
    }
    bool isFeatureAvailable(const char* name) {
        std::string id(name);
        if(id=="RenderReflectionsEnabled") return parent;
        assert(id=="RenderReflectionProbeDetail"); return ownDetail;
    }
};
struct SavedSettings {
    bool reflections=true;
    bool getBOOL(const char* name) const {
        assert(std::string(name)=="RenderReflectionsEnabled");
        return reflections;
    }
} gSavedSettings;
void refreshReflections() {
    bool enabled;
""" + reflection + r"""
}
int main() {
    unsigned cases=0;
    for(bool parent : {false,true})
        for(bool saved : {false,true})
            for(bool feature : {false,true})
                for(bool prior : {false,true})
                    for(int selected : {-1,0,1,2}) {
                        LLFeatureManager::instance().parent=parent;
                        LLFeatureManager::instance().ownDetail=feature;
                        gSavedSettings.reflections=saved;
                        detail=level=ssr={prior,selected};
                        refreshReflections();
                        assert(detail.enabled==(parent && saved && feature));
                        assert(level.enabled==(parent && saved) && ssr.enabled==(parent && saved));
                        assert(detail.selected==selected && level.selected==selected && ssr.selected==selected);
                        assert(gSavedSettings.reflections==saved);
                        ++cases;
                    }
    std::cout << "Reflection detail availability: " << cases << " native refresh block cases passed\n";
}
"""
with tempfile.TemporaryDirectory() as temp:
    file = Path(temp) / "reflection.cpp"
    binary = Path(temp) / "reflection"
    file.write_text(reflection_source)
    subprocess.run(["c++", "-std=c++20", "-Wall", "-Wextra", "-Werror",
                    str(file), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
