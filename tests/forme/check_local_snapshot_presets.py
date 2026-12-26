#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Validate native local snapshot preset selection without viewer or image operations."""
from pathlib import Path
import subprocess
import tempfile
import xml.etree.ElementTree as ET

ROOT=Path(__file__).resolve().parents[2]
VIEW=ROOT/'indra/newview'
src=(VIEW/'llfloatersnapshot.cpp').read_text()
names=['CurrentWindow','320x240','640x480','800x600','1024x768','1280x1024','1600x1200','Custom',
       'ForMeLandscapePreset','ForMeSquarePreset','ForMePortraitPreset']
values=['[i0,i0]','[i320,i240]','[i640,i480]','[i800,i600]','[i1024,i768]','[i1280,i1024]','[i1600,i1200]','[i-1,i-1]',
        '[i1280,i720]','[i768,i768]','[i720,i1280]']
for locale in ('en','ru'):
    root=ET.parse(VIEW/f'skins/default/xui/{locale}/panel_snapshot_local.xml').getroot()
    combo=root.find(".//combo_box[@name='local_size_combo']")
    assert [item.get('name') for item in combo]==names
    if locale=='en': assert [item.get('value') for item in combo]==values
    else: assert all(item.get('value') is None for item in combo) # localized names merge with base values
    assert [item.get('label') for item in list(combo)[-3:]]==['16:9 · 1280x720','1:1 · 768x768','9:16 · 720x1280']
local=(VIEW/'llpanelsnapshotlocal.cpp').read_text()
assert 'setCurrentByIndex(gSavedSettings.getS32("LastSnapshotToDiskResolution"))' in local
assert 'setS32("LastSnapshotToDiskResolution", getImageSizeComboBox()->getCurrentIndex())' in local
assert 'saveLocal(' in local
assert src.count('selectSnapshotCustomResolution(combo);')==2
assert src.count('combo->setCurrentByIndex(combo->getItemCount() - 1);')==1
assert 'LLSD("[i-1,i-1]")' in src
combo_src=(ROOT/'indra/llui/llcombobox.cpp').read_text()
set_value=combo_src.split('void LLComboBox::setValue(',1)[1].split('const std::string LLComboBox::getSimple()',1)[0]
assert 'mList->selectByValue(value)' in set_value and 'onCommit' not in set_value
native_select=src[src.index('static void selectSnapshotCustomResolution('):src.index('void LLFloaterSnapshot::Impl::applyKeepAspectCheck(')]
aspect=src[src.index('void LLFloaterSnapshot::Impl::checkAspectRatio('):src.index('// Show/hide upload progress indicators.',src.index('void LLFloaterSnapshot::Impl::checkAspectRatio('))]
custom=src[src.index('void LLFloaterSnapshot::Impl::comboSetCustom('):src.index('// Update supplied width and height',src.index('void LLFloaterSnapshot::Impl::comboSetCustom('))]
keep=src[src.index('void LLFloaterSnapshot::Impl::applyKeepAspectCheck('):src.index('        LLSnapshotLivePreview* previewp = getPreviewView()',src.index('void LLFloaterSnapshot::Impl::applyKeepAspectCheck('))]+'    }\n}\n'
resolution=src[src.index('void LLFloaterSnapshot::Impl::updateResolution('):src.index('        previewp->getSize(width, height);',src.index('void LLFloaterSnapshot::Impl::updateResolution('))]
# Exact branch through native choice/clamp/aspect logic only; no rendering, save or native capture.
resolution+='        (void)is_custom_resolution; (void)original_width; (void)original_height;\n    }\n    (void)do_update;\n}\n'
assert 'saveLocal' not in native_select+aspect+custom+resolution
fixture=r"""
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
using S32=int;
template<class T>T llmin(T a,T b){return std::min(a,b);}
#define llassert assert
struct Sink{template<class T>Sink& operator<<(const T&){return *this;}};
#define LL_DEBUGS() Sink()
#define LL_ENDL ""
struct LLSD{
 std::string value;int w=0,h=0;
 LLSD(const char* x=""):value(x){}
 int operator[](int i)const{return i==0?w:h;}
};
struct LLSDSerialize{
 static void fromNotation(LLSD& s,std::stringstream& stream,size_t){
    assert(std::sscanf(stream.str().c_str(),"[i%d,i%d]",&s.w,&s.h)==2);
 }
};
struct LLUICtrl{virtual ~LLUICtrl()=default;};
struct LLComboBox:LLUICtrl{
 std::string name;std::vector<std::string> values;int index=0;
 LLComboBox(std::string n,std::vector<std::string> v):name(n),values(v){}
 const std::string& getName()const{return name;}
 int getItemCount()const{return static_cast<int>(values.size());}
 int getCurrentIndex()const{return index;}
 void setCurrentByIndex(int i){assert(i>=0&&i<getItemCount());index=i;}
 void setValue(LLSD v){auto it=std::find(values.begin(),values.end(),v.value);index=it==values.end()?-1:static_cast<int>(it-values.begin());}
 std::string getSelectedValue()const{return values.at(index);}
};
struct LLPanelSnapshot{
 LLComboBox* combo;int width=640,height=480;
 const std::string& getImageSizeComboName(){return combo->name;}
 const std::string& getName(){return combo->name;}
 int getTypedPreviewWidth(){return width;}int getTypedPreviewHeight(){return height;}
};
struct Settings{
 bool ui=false,hud=false,keep=false;
 bool getBOOL(const std::string& s){if(s=="RenderUIInSnapshot")return ui;if(s=="RenderHUDInSnapshot")return hud;assert(s=="KeepAspectForSnapshot");return keep;}
 void setBOOL(const std::string& s,bool v){assert(s=="KeepAspectForSnapshot");keep=v;}
}gSavedSettings;
struct Window{int w=1920,h=1080;int getWindowWidthRaw(){return w;}int getWindowHeightRaw(){return h;}}window,*gViewerWindow=&window;
struct LLSnapshotLivePreview{
 int w=0,h=0;bool mKeepAspectRatio=false;
 void getSize(int& a,int& b){a=w;b=h;}void setSize(int a,int b){w=a;h=b;}
};
struct LLSnapshotModel{enum{SNAPSHOT_TEXTURE,SNAPSHOT_LOCAL};};
constexpr int MAX_TEXTURE_SIZE=2048;
struct LLFloaterSnapshotBase;
struct LLFloaterSnapshot;
struct SnapshotImpl{
 LLSnapshotLivePreview preview;bool mAspectRatioCheckOff=false;int type=LLSnapshotModel::SNAPSHOT_LOCAL;
 LLSnapshotLivePreview* getPreviewView(){return &preview;}
 LLPanelSnapshot* getActivePanel(LLFloaterSnapshotBase* view);
 int getActiveSnapshotType(LLFloaterSnapshotBase*){return type;}
 void checkAspectRatio(LLFloaterSnapshotBase*,S32);
 void applyKeepAspectCheck(LLFloaterSnapshotBase*,bool);
 void comboSetCustom(LLFloaterSnapshotBase*,const std::string&);
 void updateResolution(LLUICtrl*,void*,bool);
};
struct LLFloaterSnapshotBase{
 LLPanelSnapshot panel;SnapshotImpl* impl;
 LLFloaterSnapshotBase(LLComboBox* c,SnapshotImpl* i):panel{c},impl(i){}
 template<class T>T* getChild(const std::string& n){assert(n==panel.combo->name);return static_cast<T*>(panel.combo);}
};
struct LLFloaterSnapshot:LLFloaterSnapshotBase{using Impl=SnapshotImpl;using LLFloaterSnapshotBase::LLFloaterSnapshotBase;};
LLPanelSnapshot* SnapshotImpl::getActivePanel(LLFloaterSnapshotBase* view){return &view->panel;}
"""
scenarios=r"""
int main(){
 LLComboBox local("local_size_combo",PRESETS);
 LLComboBox other("profile_size_combo",{"[i0,i0]","[i320,i240]","[i-1,i-1]"});
 SnapshotImpl impl;LLFloaterSnapshot view(&local,&impl),profile(&other,&impl);
 for(int i=0;i<local.getItemCount();++i){local.setCurrentByIndex(i);assert(local.getCurrentIndex()==i);}
 local.setCurrentByIndex(10);impl.comboSetCustom(&view,local.name);assert(local.getCurrentIndex()==7);
 local.setCurrentByIndex(8);impl.applyKeepAspectCheck(&view,true);assert(local.getCurrentIndex()==7&&gSavedSettings.keep);
 local.setCurrentByIndex(9);impl.applyKeepAspectCheck(&view,false);assert(local.getCurrentIndex()==9&&!gSavedSettings.keep);
 other.setCurrentByIndex(0);impl.comboSetCustom(&profile,other.name);assert(other.getCurrentIndex()==2);
 other.setCurrentByIndex(0);impl.applyKeepAspectCheck(&profile,true);assert(other.getCurrentIndex()==2);
 const std::vector<std::pair<int,int>> dimensions={{1280,720},{768,768},{720,1280}};
 for(int i=0;i<3;++i){
   local.setCurrentByIndex(8+i);gSavedSettings.ui=gSavedSettings.hud=false;
   impl.updateResolution(&local,&view,true);
   assert(impl.preview.w==dimensions[i].first&&impl.preview.h==dimensions[i].second);
   assert(!impl.preview.mKeepAspectRatio&&impl.mAspectRatioCheckOff);
   for(bool hud:{false,true}){
     gSavedSettings.ui=!hud;gSavedSettings.hud=hud;window.w=800;window.h=600;
     impl.updateResolution(&local,&view,true);
     assert(impl.preview.w==std::min(800,dimensions[i].first)&&impl.preview.h==std::min(600,dimensions[i].second));
   }
 }
 gSavedSettings.ui=gSavedSettings.hud=false;
 local.setCurrentByIndex(7);view.panel.width=701;view.panel.height=901;
 impl.updateResolution(&local,&view,true);assert(impl.preview.w==701&&impl.preview.h==901&&impl.preview.mKeepAspectRatio&&!impl.mAspectRatioCheckOff);
 local.setCurrentByIndex(0);impl.updateResolution(&local,&view,true);assert(impl.preview.w==800&&impl.preview.h==600&&impl.preview.mKeepAspectRatio);
 std::cout<<"Local snapshot presets: all persisted indexes, native custom paths, 3 resolutions and 6 UI/HUD clamp cases passed\n";
}
"""
scenarios=scenarios.replace('PRESETS','{'+','.join('"'+v+'"' for v in values)+'}')
with tempfile.TemporaryDirectory() as d:
    p=Path(d)/'snapshot.cpp';exe=Path(d)/'snapshot'
    p.write_text(fixture+native_select+aspect+custom+keep+resolution+scenarios)
    subprocess.run(['c++','-std=c++20','-Wall','-Wextra','-Werror',str(p),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
