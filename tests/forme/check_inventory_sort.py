#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Pure native inventory ordering and extracted UI callbacks with synthetic items."""
from pathlib import Path
import subprocess
import tempfile
import xml.etree.ElementTree as ET

ROOT=Path(__file__).resolve().parents[2]
VIEW=ROOT/'indra/newview'
source=(VIEW/'fsformeinventory.cpp').read_text()
assert 'ForMeInventorySort::Order mSort = ForMeInventorySort::Order::NameAscending;' in (VIEW/'fsformeinventory.h').read_text()
assert 'formeinventorysort.h' in (VIEW/'CMakeLists.txt').read_text()
for locale in ('en','ru'):
    root=ET.parse(VIEW/f'skins/default/xui/{locale}/floater_forme_inventory.xml').getroot()
    surface=root.find(".//panel[@name='items_surface']")
    sort=surface.find("./combo_box[@name='sort_order']")
    assert sort is not None and sort.get('allow_text_entry')=='false'
    assert [c.get('value') for c in sort]==['name_asc','name_desc','newest','oldest']
    def rect(n):
        x,y,w,h=map(int,(n.get('left'),n.get('top'),n.get('width'),n.get('height')))
        return x,y,x+w,y+h
    s=rect(sort)
    assert 0<=s[0]<s[2]<=int(surface.get('width')) and 0<=s[1]<s[3]<=int(surface.get('height'))
    for name in ('previous','page','next','items_scroll'):
        n=surface.find(f"./*[@name='{name}']")
        r=rect(n)
        assert s[2]<=r[0] or r[2]<=s[0] or s[3]<=r[1] or r[3]<=s[1]
callback=source[source.index('    getChild<LLComboBox>("sort_order")->setCommitCallback('):source.index('    getChild<LLButton>("all_items_tab")->setClickedCallback',source.index('    getChild<LLComboBox>("sort_order")->setCommitCallback('))]
rebuild=source[source.index('    mVisibleItems.clear();',source.index('void FSForMeInventoryBrowser::rebuild()')):source.index('    const S32 pages',source.index('void FSForMeInventoryBrowser::rebuild()'))]
sync=source[source.index('    auto* sort = getChild<LLComboBox>("sort_order");',source.index('void FSForMeInventoryBrowser::rebuild()')):source.index('    getChild<LLButton>("favorites_tab")->setLabel',source.index('void FSForMeInventoryBrowser::rebuild()'))]
assert 'if (mDirty) return;' in source
assert 'if (mSelectedItem.notNull() && std::find(mVisibleItems.begin(), mVisibleItems.end(), mSelectedItem)' in rebuild
fixture=r"""
#include "formeinventorysort.h"
#include <algorithm>
#include <cassert>
#include <functional>
#include <iostream>
#include <limits>
#include <map>
#include <random>
#include <string>
#include <vector>
using namespace ForMeInventorySort;
using S32=int;
struct LLUUID {int x=0;bool notNull()const{return x!=0;} bool operator==(const LLUUID&)const=default;bool operator<(const LLUUID& b)const{return x<b.x;}};
struct LLSD {std::string value;LLSD(const char* x=""):value(x){}LLSD(std::string x):value(x){}std::string asString()const{return value;}};
struct LLUICtrl {bool visible=true,enabled=true;bool isInVisibleChain()const{return visible;}bool isInEnabledChain()const{return enabled;}};
struct LLComboBox:LLUICtrl {
 LLSD current;std::function<void(LLUICtrl*,const LLSD&)> callback;
 template<class T>void setCommitCallback(T f){callback=f;}
 LLSD getValue()const{return current;}
 void setValue(LLSD v){current=v;}
 void setEnabled(bool v){enabled=v;}
};
struct Item {std::string name;std::time_t created;bool shown=true;const std::string& getName()const{return name;}std::time_t getCreationDate()const{return created;}};
struct Inventory{
 std::map<int,Item> values;int reads=0;
 const Item* getItem(LLUUID id){++reads;auto i=values.find(id.x);return i==values.end()?nullptr:&i->second;}
}gInventory;
std::string lowercaseInventoryText(std::string v){for(char& c:v)if(c>='A'&&c<='Z')c=static_cast<char>(c-'A'+'a');return v;}
struct Browser {
 std::string mCategory="all";
 Order mSort=Order::NameAscending;S32 mPage=4;bool mDirty=false;
 LLComboBox combo;
 std::vector<LLUUID> mVisibleItems,mRecentItems;
 LLUUID mSelectedItem;int clears=0;
 template<class T>T* getChild(const char* name){assert(std::string(name)=="sort_order");return &combo;}
 bool matches(const Item* p){return p&&p->shown;}
 void clearSelectionDetails(){mSelectedItem={};++clears;}
 void bind();
 void build(std::vector<LLUUID> all);
};
"""
scenarios=r"""
int main(){
 using K=Key<int>;
 const std::vector<K> keys={{1,"beta",0},{2,"alpha",20},{3,"alpha",10},{4,"beta",20},{5,"alpha",-1},{6,"alpha",20}};
 const std::vector<Order> modes={Order::NameAscending,Order::NameDescending,Order::Newest,Order::Oldest};
 const std::vector<std::vector<int>> expected={{2,3,5,6,1,4},{1,4,2,3,5,6},{2,6,4,3,5,1},{3,2,6,4,5,1}};
 std::mt19937 rng(173);
 for(size_t m=0;m<modes.size();++m){
   assert(parse(value(modes[m]))==modes[m]);
   for(int rep=0;rep<128;++rep){auto items=keys;std::shuffle(items.begin(),items.end(),rng);
     std::sort(items.begin(),items.end(),[&](const K&a,const K&b){return before(a,b,modes[m]);});
     std::vector<int> actual;for(auto& i:items)actual.push_back(i.id);assert(actual==expected[m]);
   }
   for(auto&a:keys)for(auto&b:keys)for(auto&c:keys){
     assert(!before(a,a,modes[m]));
     if(before(a,b,modes[m]))assert(!before(b,a,modes[m]));
     if(before(a,b,modes[m])&&before(b,c,modes[m]))assert(before(a,c,modes[m]));
   }
 }
 assert(!parse("invalid")&&!parse("recent"));
 Browser b;b.bind();gInventory.values={{1,{"Beta",0}},{2,{"Alpha",20}},{3,{"alpha",10}},
    {4,{"Beta",20}},{5,{"Alpha",-1}},{6,{"Alpha",20}},{7,{"invisible",100,false}}};
 std::vector<LLUUID> all={{7},{4},{2},{6},{1},{8},{3},{5}};
 auto ids=[&](){std::vector<int> v;for(auto x:b.mVisibleItems)v.push_back(x.x);return v;};
 b.mSelectedItem={3};gInventory.reads=0;b.build(all);assert(ids()==expected[0]&&gInventory.reads==8&&b.mSelectedItem.x==3);
 for(size_t m=1;m<modes.size();++m){
   b.mDirty=false;b.mPage=9;b.combo.setValue(value(modes[m]));b.combo.callback(&b.combo,LLSD());
   assert(b.mDirty&&b.mPage==0&&b.mSort==modes[m]);b.build(all);assert(ids()==expected[m]&&b.mSelectedItem.x==3);
 }
 b.mDirty=false;b.mPage=5;b.combo.setValue("invalid");b.combo.callback(&b.combo,LLSD());
 assert(b.mSort==Order::Oldest&&!b.mDirty&&b.mPage==5&&b.combo.getValue().asString()=="oldest");
 b.combo.setValue("newest");b.combo.visible=false;b.combo.callback(&b.combo,LLSD());assert(b.mSort==Order::Oldest);b.combo.visible=true;
 LLUICtrl stranger;b.combo.callback(&stranger,LLSD());assert(b.mSort==Order::Oldest);
 // A queued sort event must not change the stored order as soon as Recent is selected.
 b.mCategory="recent";b.mRecentItems={{4},{7},{2},{8},{1}};
 b.combo.callback(&b.combo,LLSD());assert(b.mSort==Order::Oldest&&!b.mDirty);
 b.build(all);assert((ids()==std::vector<int>{4,2,1})&&!b.combo.enabled&&b.clears==1&&!b.mSelectedItem.notNull());
 b.mCategory="favorites";b.build(all);assert(ids()==expected[3]&&b.combo.enabled);
 b.mSelectedItem={6};gInventory.values.erase(6);b.build(all);assert(!b.mSelectedItem.notNull()&&b.clears==2);
 std::cout<<"Inventory sort: 512 permutations, 864 ordering triples, filtered model/Recent and queued UI passed\n";
}
"""
with tempfile.TemporaryDirectory() as d:
    cpp=Path(d)/'sort.cpp';exe=Path(d)/'sort'
    cpp.write_text(fixture+'\nvoid Browser::bind(){'+callback+'}\nvoid Browser::build(std::vector<LLUUID> all){'+rebuild+sync+'}\n'+scenarios)
    subprocess.run(['c++','-std=c++20','-Wall','-Wextra','-Werror','-I',str(VIEW),str(cpp),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
