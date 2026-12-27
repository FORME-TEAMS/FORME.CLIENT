#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Typed source-bootstrap metadata/index checks; no package IO or runtime."""
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
VIEW = ROOT / "indra/newview"
assert "formeworldpackageindex.h" in (VIEW / "CMakeLists.txt").read_text()
fixture = r"""
#include "formeworldpackageindex.h"
#include <cassert>
#include <iostream>
using namespace ForMeWorldPackageIndex;
int main()
{
    assert(!Index::build(Manifest{},Spatial{}));
    const std::string first = "source-assets/terrain/world-tile-T0306.manifest.json";
    const std::string second = "source-assets/terrain/world-tile-T0102.manifest.json";
    Manifest m{1,"forme.world.base","FORME-WORLD-MAIN","0.1.0","source-bootstrap",
        "metre","right-handed",{"east","north","up"},{0,0,0},"FORME_WORLD_LOCAL_ZERO",true,10000,
        "camera-relative-render-origin; preserve authoritative global coordinates",
        {0,0,0},{8192,8192,1200},{8192,8192,1200},{first,second},
        {{"T0306",6,3,{6144,3072},{1024,1024},"blockout",first},
         {"T0102",2,1,{2048,1024},{1024,1024},"planned",second}}};
    Spatial s{1,m.world_id,"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP",1024,
        {{"T0102",2,1,{2048,1024,3072,2048},"planned",second},
         {"T0306",6,3,{6144,3072,7168,4096},"blockout",first}}};
    auto index = Index::build(m,s);
    assert(index && index->size()==2 && !index->runtimeReady() && !index->integrityVerified());
    assert(index->find(6144,3072)->id=="T0306" && index->find(2048,1024)->id=="T0102");
    assert(index->find(2048,1024)->status=="planned");
    assert(!index->find(0,0) && !index->find(-1,3072) && !index->find(7168,3072) && !index->find(6144,4096));
    assert(!index->find(8192,8192) && !index->find(100000,100000));
    assert(index->find(std::nextafter(7168.0,0.0),std::nextafter(4096.0,0.0))->id=="T0306");
    assert(!index->find(std::nextafter(6144.0,0.0),3072));
    const double inf = std::numeric_limits<double>::infinity(), nan = std::numeric_limits<double>::quiet_NaN();
    assert(!index->find(nan,3072) && !index->find(6144,inf));
    auto saved = index->find(6144,3072);
    index.reset();
    assert(saved && saved->id=="T0306");

    auto rejectM = [&](auto change) { auto bad=m; change(bad); assert(!Index::build(bad,s)); };
    auto rejectS = [&](auto change) { auto bad=s; change(bad); assert(!Index::build(m,bad)); };
    rejectM([](auto& v){v.schema_version=2;});
    rejectM([](auto& v){v.scope="runtime-world";});
    rejectM([](auto& v){v.package_id="../bad";});
    rejectM([](auto& v){v.version="0.1.";});
    rejectM([](auto& v){v.axes[0]="west";});
    rejectM([](auto& v){v.origin[0]=1;});
    rejectM([](auto& v){v.threshold=10001;});
    rejectM([](auto& v){v.rebase_enabled=false;});
    rejectM([&](auto& v){v.minimum[1]=nan;});
    rejectM([](auto& v){v.extent[0]=8191;});
    rejectM([](auto& v){v.maximum[0]=7000;v.extent[0]=7000;});
    rejectM([](auto& v){v.tiles[0].origin[0]=6145;});
    rejectM([](auto& v){v.tiles[0].extent[1]=1023;});
    rejectM([](auto& v){v.tiles[0].id="T0603";});
    rejectM([](auto& v){v.tiles[0].status="ready";});
    rejectM([](auto& v){v.tiles[0].source="../bad";});
    rejectM([](auto& v){v.package_files.pop_back();});
    rejectM([](auto& v){v.package_files.push_back(v.package_files[0]);});
    rejectM([](auto& v){v.tiles[1]=v.tiles[0];});
    rejectS([](auto& v){v.schema_version=2;});
    rejectS([](auto& v){v.world_id="FORME-WORLD-OTHER";});
    rejectS([](auto& v){v.coordinate_system="region-local";});
    rejectS([](auto& v){v.tile_size=127;});
    rejectS([](auto& v){v.tile_size=MAX_TILE_SIZE+1;});
    rejectS([](auto& v){v.tiles.pop_back();});
    rejectS([](auto& v){v.tiles[1]=v.tiles[0];});
    rejectS([](auto& v){v.tiles[1].bounds[2]=7167;});
    rejectS([](auto& v){v.tiles[1].status="released";});
    rejectS([](auto& v){v.tiles[1].source.reset();});
    auto optional_m=m; auto optional_s=s;
    optional_m.tiles[0].source.reset(); optional_s.tiles[1].source.reset();
    assert(Index::build(optional_m,optional_s));

    auto full=m; auto grid=s;
    full.tiles.clear(); full.package_files.clear(); grid.tiles.clear();
    grid.tile_size=MAX_TILE_SIZE;
    const double width=static_cast<double>(grid.tile_size*100);
    full.maximum={width,width,1200}; full.extent=full.maximum;
    for (int y=0;y<100;++y) for (int x=0;x<100;++x)
    {
        std::string id="T0000";
        id[1]=static_cast<char>('0'+y/10); id[2]=static_cast<char>('0'+y%10);
        id[3]=static_cast<char>('0'+x/10); id[4]=static_cast<char>('0'+x%10);
        auto boundary=[&](int n){return static_cast<double>(grid.tile_size*static_cast<unsigned>(n));};
        const double left=boundary(x), bottom=boundary(y), right=boundary(x+1), top=boundary(y+1);
        full.tiles.push_back({id,x,y,{left,bottom},{static_cast<double>(grid.tile_size),static_cast<double>(grid.tile_size)},"planned",std::nullopt});
        grid.tiles.push_back({id,x,y,{left,bottom,right,top},"planned",std::nullopt});
    }
    auto all=Index::build(full,grid);
    assert(all && all->size()==10000);
    for (const auto& tile:grid.tiles)
    {
        assert(all->find(tile.bounds[0],tile.bounds[1])->id==tile.id);
        assert(all->find(std::nextafter(tile.bounds[2],0.0),std::nextafter(tile.bounds[3],0.0))->id==tile.id);
    }
    assert(!all->find(width,0) && !all->find(0,width));
    full.tiles.push_back(full.tiles[0]); grid.tiles.push_back(grid.tiles[0]);
    assert(!Index::build(full,grid));
    std::cout << "World package metadata and 20000 exact boundary lookups PASS\n";
}
"""
with tempfile.TemporaryDirectory() as d:
    cpp=Path(d)/"package_index.cpp"; binary=Path(d)/"package_index"
    cpp.write_text(fixture)
    subprocess.run(["c++","-std=c++20","-Wall","-Wextra","-Werror","-I",str(VIEW),str(cpp),"-o",str(binary)],check=True)
    subprocess.run([str(binary)],check=True)
