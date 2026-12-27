#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Pure C++ road ribbon projection, optional exact OAR generated artifact bridge."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile

ROOT=Path(__file__).resolve().parents[2]
VIEW=ROOT/"indra/newview"
assert "formeworldroadprojection.h" in (VIEW/"CMakeLists.txt").read_text()
parser=argparse.ArgumentParser()
parser.add_argument("--coast-strip",type=Path)
args=parser.parse_args()
fixture=r'''
#include "formeworldroadprojection.h"
#include <cassert>
#include <iostream>
using namespace ForMeWorldRoadProjection;
using namespace ForMeWorldPackageIndex;
using ForMeWorldFrame::Controller;
using ForMeWorldFrame::Inputs;
Index grid()
{
    Manifest m{1,"forme.world.base","FORME-WORLD-MAIN","0.1.0","source-bootstrap",
        "metre","right-handed",{"east","north","up"},{0,0,0},"FORME_WORLD_LOCAL_ZERO",true,10000,
        "camera-relative-render-origin; preserve authoritative global coordinates",
        {0,0,-100},{8192,8192,1200},{8192,8192,1300},{},{}};
    Spatial s{1,m.world_id,"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP",1024,{}};
    for (int y=0;y<8;++y) for (int x=0;x<8;++x)
    {
        const auto id=ForMeWorldRoadProjection::Detail::tileId(x,y);
        const double left=x*1024.0,bottom=y*1024.0;
        m.tiles.push_back({id,x,y,{left,bottom},{1024,1024},"planned",std::nullopt});
        s.tiles.push_back({id,x,y,{left,bottom,left+1024,bottom+1024},"planned",std::nullopt});
    }
    auto index=Index::build(m,s); assert(index);return *index;
}
Strip strip(std::span<const Vertex> vertices,std::span<const Triangle> triangles)
{
    return {1,"ROAD-COAST-01","draft-road-ribbon-source-geometry",
        "FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP",
        "U 0 left / 1 right; V horizontal chainage metres",vertices,triangles};
}
int main()
{
    const auto index=grid(); Controller controller,other;
    const auto owner=controller.attach("road",index.identity(),index);
    const auto wrong=other.attach("road",index.identity(),index);
    assert(owner && wrong);
    Inputs input{{512,512,50},{0,0},0,20000,20000,64,{}};
    assert(controller.update(*owner,1,input) && other.update(*wrong,1,input));
    const auto frame=controller.snapshot(),other_frame=other.snapshot();
    assert(frame && other_frame);
    const std::vector<Vertex> vertices{{{1000,100,10},{0,0}},{{1024,100,10},{1,0}},
        {{1000,110,11},{0,10}},{{1010,110,11},{1,10}},{{1000,120,12},{0,20}},{{1010,120,12},{1,20}}};
    const std::vector<Triangle> triangles{{0,1,2},{1,3,2},{2,3,4},{3,5,4}};
    const auto source=strip(vertices,triangles);
    auto all=project(source,*frame,0,2);
    assert(all && !all->runtimeReady() && matchesFrame(*all,*frame) && !matchesFrame(*all,*other_frame));
    assert((all->required_tiles==std::vector<std::string>{"T0000","T0001"}));
    assert((all->indices==std::vector<std::uint16_t>{0,1,2,1,3,2,2,3,4,3,5,4}));
    auto tail=project(source,*frame,1,1);
    assert(tail && tail->positions.size()==4 && tail->positions[0]==all->positions[2] &&
        tail->uv[0][1]==10.f && tail->uv[3][1]==20.f);
    assert((tail->required_tiles==std::vector<std::string>{"T0000"}));
    assert(!project(source,*frame,2,1) && !project(source,*frame,0,0) &&
        !project(source,*frame,1,std::numeric_limits<std::size_t>::max()));
    auto bad=vertices;bad[5].uv[1]=21;assert(!project(strip(bad,triangles),*frame,0,1)); // whole source validated
    bad=vertices;bad[1].uv[0]=0;assert(!project(strip(bad,triangles),*frame,0,2));
    bad=vertices;bad[2].position[2]=std::numeric_limits<double>::quiet_NaN();assert(!valid(strip(bad,triangles)));
    bad=vertices;bad[0].position[0]=-1;assert(!valid(strip(bad,triangles)));
    bad=vertices;bad[0].position[0]=WORLD_XY_LIMIT;assert(!valid(strip(bad,triangles)));
    bad=vertices;bad[0].position[2]=MAX_ABS_Z+1;assert(!valid(strip(bad,triangles)));
    bad=vertices;bad[1].position[0]=1200;assert(!valid(strip(bad,triangles)));
    bad=vertices;bad[1].position=bad[0].position;assert(!valid(strip(bad,triangles)));
    bad=vertices;bad[2].uv[1]=bad[3].uv[1]=0;assert(!valid(strip(bad,triangles)));
    auto malformed=triangles;malformed[3][2]=99999;assert(!project(strip(vertices,malformed),*frame,0,1));
    auto wrong_profile=source;wrong_profile.schema_version=2;assert(!valid(wrong_profile));
    wrong_profile=source;wrong_profile.uv_convention="unknown";assert(!valid(wrong_profile));
    wrong_profile=source;wrong_profile.road_id="../bad";assert(!valid(wrong_profile));
    auto collapsed=*frame;collapsed.origin.render_origin={1e20,1e20,1e20};assert(!project(source,collapsed,0,2));
    bad=vertices;bad[2].uv[1]=bad[3].uv[1]=1;bad[4].uv[1]=bad[5].uv[1]=1+1e-8;
    assert(valid(strip(bad,triangles)) && !project(strip(bad,triangles),*frame,0,2)); // F32 V collapse
    input.enter_radius=0;input.exit_radius=0;input.max_tiles=1;
    assert(controller.update(*owner,2,input));
    const auto narrow=controller.snapshot();assert(narrow && !matchesFrame(*all,*narrow));
    assert(!project(source,*narrow,0,1) && project(source,*narrow,1,1)); // exact max edge coverage
    input.camera={13000,512,50};input.enter_radius=26000;input.exit_radius=26000;input.max_tiles=64;
    assert(controller.update(*owner,3,input));
    const auto rebased=controller.snapshot();assert(rebased && rebased->origin.origin_generation==2);
    auto fresh=project(source,*rebased,0,2);
    assert(fresh && fresh->uv==all->uv && fresh->indices==all->indices &&
        fresh->positions[0]!=all->positions[0] && matchesFrame(*fresh,*rebased) && !matchesFrame(*all,*rebased));
    // Max station count and U16 range. Every interval remains explicit.
    std::vector<Vertex> long_vertices;
    std::vector<Triangle> long_triangles;
    for (std::size_t i=0;i<MAX_STATIONS;++i)
    {
        const double y=100+static_cast<double>(i)*.125;
        long_vertices.push_back({{100,y,0},{0,y-100}});
        long_vertices.push_back({{105,y,0},{1,y-100}});
        if (i)
        {
            const auto n=static_cast<std::uint32_t>(2*(i-1));
            long_triangles.push_back({n,n+1,n+2});long_triangles.push_back({n+1,n+3,n+2});
        }
    }
    auto maximum=project(strip(long_vertices,long_triangles),*frame,0,MAX_STATIONS-1);
    assert(maximum && maximum->positions.size()==2*MAX_STATIONS &&
        *std::max_element(maximum->indices.begin(),maximum->indices.end())==2*MAX_STATIONS-1);
    long_vertices.resize(2*MAX_STATIONS+2);assert(!valid(strip(long_vertices,long_triangles)));
#ifdef ACTUAL_OAR
    const auto generated=strip(oar_vertices,oar_triangles);
    auto road=project(generated,*frame,0,oar_vertices.size()/2-1);
    assert(road && road->section_count==769 && road->positions.size()==1540 && road->indices.size()==4614);
    assert((road->required_tiles==std::vector<std::string>{
        "T0005","T0105","T0205","T0305","T0405","T0505","T0605","T0705"}));
    auto missing=*frame;
    std::erase_if(missing.plan.selected,[](const auto& candidate){return candidate.tile.id=="T0405";});
    assert(!project(generated,missing,0,769) && !matchesFrame(*road,missing));

    assert(road->uv.front()[0]==0 && road->uv.back()[0]==1 &&
        std::abs(road->uv.back()[1]-7642.7790800997045)<.001);
    for (std::size_t i=0;i<road->positions.size();++i)
        assert(road->positions[i]==*ForMeWorldCoordinates::toRenderLocal(oar_vertices[i].position,frame->origin.render_origin));
    auto part=project(generated,*frame,100,200);
    assert(part && part->positions.front()==road->positions[200] && part->positions.back()==road->positions[601] &&
        part->uv.front()==road->uv[200] && part->uv.back()==road->uv[601]);
    auto shifted=project(generated,*rebased,0,769);
    assert(shifted && shifted->uv==road->uv && shifted->indices==road->indices && matchesFrame(*shifted,*rebased));
    std::cout << "Pinned ROAD-COAST-01: 770 stations / 1538 triangles, full and interval projection PASS\n";
#endif
    std::cout << "Road ribbon canonical topology, selected section coverage, F32 orientation/UV, stale/rebase, max U16 source PASS\n";
}
'''
with tempfile.TemporaryDirectory() as d:
    root=Path(d)
    if args.coast_strip is not None:
        with args.coast_strip.open('rb') as file:
            data=file.read(1024*1024+1)
        assert len(data)<=1024*1024
        assert hashlib.sha256(data).hexdigest()=="bb181101753bbb3f24f3308098d5759c695035f607649705df58ae87de328d7d"
        road=json.loads(data)
        assert road["schema_version"]==1 and road["road_id"]=="ROAD-COAST-01"
        assert road["classification"]=="draft-road-ribbon-source-geometry"
        assert road["coordinate_system"]=="FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP"
        assert road["uv_convention"]=="U 0 left / 1 right; V horizontal chainage metres"
        assert road["section_count"]==769 and len(road["vertices"])==1540 and len(road["triangles"])==1538
        # Exact supplied generated values bridge: Python parses this pinned
        # artifact, not a native JSON parser or authenticated package loader.
        def values(row):
            return ",".join(repr(x) for x in row)
        vertices=",\n".join("{{"+values(v["position_m"])+"},{"+values(v["uv"])+"}}" for v in road["vertices"])
        triangles=",\n".join("{"+values(t)+"}" for t in road["triangles"])
        bridge="const std::vector<Vertex> oar_vertices{"+vertices+"};\nconst std::vector<Triangle> oar_triangles{"+triangles+"};\n"
        fixture=fixture.replace("int main()",bridge+"\n#define ACTUAL_OAR\nint main()")
    cpp=root/"road.cpp";binary=root/"road"
    cpp.write_text(fixture)
    subprocess.run(["c++","-std=c++20","-Wall","-Wextra","-Werror","-I",str(VIEW),str(cpp),"-o",str(binary)],check=True)
    subprocess.run([str(binary)],check=True)
