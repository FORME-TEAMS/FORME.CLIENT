#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Pure deterministic metadata tile selection; no resource loading."""
from pathlib import Path
import subprocess
import tempfile

ROOT=Path(__file__).resolve().parents[2]
VIEW=ROOT/"indra/newview"
assert "formeworldtileplan.h" in (VIEW/"CMakeLists.txt").read_text()
fixture=r'''
#include "formeworldtileplan.h"
#include <cassert>
#include <iostream>
using namespace ForMeWorldPackageIndex;
using namespace ForMeWorldTilePlan;
Index grid(int size,bool sparse=false)
{
    const double extent=1024.0*size;
    Manifest m{1,"forme.world.base","FORME-WORLD-MAIN","0.1.0","source-bootstrap",
        "metre","right-handed",{"east","north","up"},{0,0,0},"FORME_WORLD_LOCAL_ZERO",true,10000,
        "camera-relative-render-origin; preserve authoritative global coordinates",
        {0,0,0},{extent,extent,1200},{extent,extent,1200},{},{}};
    Spatial s{1,m.world_id,"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP",1024,{}};
    for (int y=size-1;y>=0;--y) for (int x=size-1;x>=0;--x)
    {
        if (sparse && !(x==0 && y==0) && !(x==2 && y==2)) continue;
        std::string id="T0000";
        id[1]=static_cast<char>('0'+y/10); id[2]=static_cast<char>('0'+y%10);
        id[3]=static_cast<char>('0'+x/10); id[4]=static_cast<char>('0'+x%10);
        const double left=1024.0*x,bottom=1024.0*y;
        const std::string status=x==0&&y==0 ? "blockout" : "planned";
        m.tiles.push_back({id,x,y,{left,bottom},{1024,1024},status,std::nullopt});
        s.tiles.push_back({id,x,y,{left,bottom,left+1024,bottom+1024},status,std::nullopt});
    }
    auto index=Index::build(m,s); assert(index); return *index;
}
std::vector<std::string> ids(const Plan& plan)
{
    std::vector<std::string> result;
    for (const auto& candidate:plan.selected) result.push_back(candidate.tile.id);
    return result;
}
int main()
{
    const auto index=grid(3);
    auto snapshot=index.tiles(); snapshot.clear(); assert(index.size()==9);
    Request r{{512,512},{0,0},0,0,0,9,{}};
    auto p=build(index,r);
    assert(p && !p->runtimeReady() && (ids(*p)==std::vector<std::string>{"T0000"}));
    assert(p->selected[0].reason==Reason::Current && p->selected[0].tile.status=="blockout");
    r.enter_radius=512; r.exit_radius=512; r.max_tiles=2;
    p=build(index,r);
    assert(p && (ids(*p)==std::vector<std::string>{"T0000","T0001"}));
    assert(p->selected[1].reason==Reason::NearCamera && p->selected[1].camera_distance==512);
    r={{1024,512},{0,0},0,0,0,2,{}};
    p=build(index,r);
    assert(p && (ids(*p)==std::vector<std::string>{"T0001","T0000"}));
    assert(p->selected[0].reason==Reason::Current && p->selected[1].reason==Reason::NearCamera);
    r.camera[0]=std::nextafter(1024.0,0.0); r.enter_radius=1; r.exit_radius=1;
    p=build(index,r); assert(p && p->selected[0].tile.id=="T0000");
    r={{512,512},{1024,0},2,0,0,9,{}};
    p=build(index,r);
    assert(p && (p->predicted==Pair{2560,512}) && (ids(*p)==std::vector<std::string>{"T0000","T0001","T0002"}));
    assert(p->selected[2].reason==Reason::PredictedCorridor && p->selected[2].corridor_distance==0);
    r={{2560,512},{-1024,0},2,0,0,9,{}};
    p=build(index,r);
    assert(p && (ids(*p)==std::vector<std::string>{"T0002","T0001","T0000"}));
    r={{512,512},{1024,1024},2,0,0,9,{}};
    p=build(index,r);
    // Swept AABB deliberately includes off-diagonal tiles; not exact route.
    assert(p && p->selected.size()==9 && p->selected[0].tile.id=="T0000");
    const std::array<std::string_view,3> previous{"T0100","T0001","T9999"};
    r={{512,512},{0,0},0,0,600,3,previous};
    p=build(index,r);
    assert(p && (ids(*p)==std::vector<std::string>{"T0000","T0001","T0100"}));
    assert(p->selected[1].reason==Reason::Retained && p->selected[2].reason==Reason::Retained);
    r.max_tiles=2; p=build(index,r); assert(p && (ids(*p)==std::vector<std::string>{"T0000","T0001"}));
    r.exit_radius=511; p=build(index,r); assert(p && p->selected.size()==1);
    const std::array<std::string_view,2> duplicates{"T0001","T0001"};
    r.previous=duplicates; assert(!build(index,r));
    const std::array<std::string_view,1> malformed{"../x"};
    r.previous=malformed; assert(!build(index,r));
    r={{512,512},{1024,1024},2,0,0,9,{}};
    p=build(grid(3,true),r);
    assert(p && (ids(*p)==std::vector<std::string>{"T0000","T0202"}));
    r={{-1,512},{0,0},0,1,1,9,{}};
    p=build(index,r); assert(p && p->selected.size()==1 && p->selected[0].reason==Reason::NearCamera);
    r.camera={-10000,-10000}; p=build(index,r); assert(p && p->selected.empty());

    const double inf=std::numeric_limits<double>::infinity(), nan=std::numeric_limits<double>::quiet_NaN(), max=std::numeric_limits<double>::max();
    const Request good{{512,512},{0,0},0,0,0,9,{}};
    auto reject=[&](auto change){auto bad=good;change(bad);assert(!build(index,bad));};
    reject([&](auto& v){v.camera[0]=nan;}); reject([&](auto& v){v.velocity[1]=inf;});
    reject([&](auto& v){v.prediction_seconds=nan;}); reject([](auto& v){v.prediction_seconds=-1;});
    reject([](auto& v){v.prediction_seconds=MAX_PREDICTION_SECONDS+1;});
    reject([&](auto& v){v.enter_radius=inf;}); reject([](auto& v){v.enter_radius=-1;});
    reject([](auto& v){v.enter_radius=2;v.exit_radius=1;});
    reject([](auto& v){v.max_tiles=0;}); reject([](auto& v){v.max_tiles=MAX_TILES+1;});
    reject([&](auto& v){v.velocity[0]=max;v.prediction_seconds=2;});
    reject([&](auto& v){v.camera[0]=max;v.velocity[0]=max;v.prediction_seconds=1;});
    reject([&](auto& v){v.camera={max,max};}); // distance magnitude is unrepresentable
    const std::vector<std::string_view> oversized(MAX_TILES+1,"T0000");
    reject([&](auto& v){v.previous=oversized;});
    const auto all=grid(100);
    r={{512,512},{0,0},0,1e9,1e9,MAX_TILES,{}};
    p=build(all,r); assert(p && p->selected.size()==MAX_TILES && p->selected[0].tile.id=="T0000");
    const auto order=ids(*p);
    p=build(all,r); assert(p && ids(*p)==order);
    r.max_tiles=3; p=build(all,r);
    assert(p && (ids(*p)==std::vector<std::string>{order[0],order[1],order[2]}));
    std::cout << "Tile plan: current/boundary/prediction/hysteresis/limits and 10000-tile deterministic ordering PASS\n";
}
'''
with tempfile.TemporaryDirectory() as d:
    cpp=Path(d)/"tile_plan.cpp"; binary=Path(d)/"tile_plan"
    cpp.write_text(fixture)
    subprocess.run(["c++","-std=c++20","-Wall","-Wextra","-Werror","-I",str(VIEW),str(cpp),"-o",str(binary)],check=True)
    subprocess.run([str(binary)],check=True)
