#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Standalone C++20 city mass projection, optional exact OAR artifact bridge."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
VIEW = ROOT / 'indra/newview'
assert 'formeworldcityprojection.h' in (VIEW / 'CMakeLists.txt').read_text()
parser = argparse.ArgumentParser()
parser.add_argument('--city', type=Path)
args = parser.parse_args()

fixture = r'''
#include "formeworldcityprojection.h"
#include <cassert>
#include <iostream>
using namespace ForMeWorldCityProjection;
using ForMeWorldPackageIndex::Manifest;
using ForMeWorldPackageIndex::Spatial;
using ForMeWorldPackageIndex::Index;
using ForMeWorldFrame::Controller;
using ForMeWorldFrame::Inputs;
constexpr auto DIGEST="aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa";
City city(std::span<const Building> buildings)
{
    return {1,"draft-city-massing-source-geometry",WORLD,TILE,"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP",
        "Original FORME authoring; procedural volume-only study, no external assets.",
        buildings.size(),8*buildings.size(),12*buildings.size(),{DIGEST,DIGEST,DIGEST,DIGEST,DIGEST,DIGEST},
        DIGEST,DIGEST,1024,8,buildings};
}
Building building(std::string_view key,std::string_view asset,std::string_view instance,Rect p)
{
    Building b{key,asset,instance,"residential",p,20,100,102,100,10,100,122,{},FACES};
    b.vertices={{{p[0],p[1],100},{p[2],p[1],100},{p[2],p[3],100},{p[0],p[3],100},
        {p[0],p[1],122},{p[2],p[1],122},{p[2],p[3],122},{p[0],p[3],122}}};
    return b;
}
Index grid()
{
    Manifest m{1,"forme.world.base","FORME-WORLD-MAIN","0.1.0","source-bootstrap","metre","right-handed",
        {"east","north","up"},{0,0,0},"FORME_WORLD_LOCAL_ZERO",true,10000,
        "camera-relative-render-origin; preserve authoritative global coordinates",
        {0,0,-100},{8192,8192,1200},{8192,8192,1300},{},{}};
    Spatial s{1,m.world_id,"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP",1024,{}};
    for (int x=3;x<=4;++x)
    {
        std::string id=x==3?"T0403":"T0404";
        double left=x*1024.0;
        m.tiles.push_back({id,x,4,{left,4096},{1024,1024},"planned",std::nullopt});
        s.tiles.push_back({id,x,4,{left,4096,left+1024,5120},"planned",std::nullopt});
    }
    auto index=Index::build(m,s); assert(index);return *index;
}
void check(const City& input,const Snapshot& frame)
{
    auto packet=project(input,frame);assert(packet && matchesFrame(*packet,frame) && !packet->runtimeReady());
    assert(packet->buildings.size()==input.buildings.size());
    for (std::size_t i=0;i<packet->buildings.size();++i)
    {
        const auto& a=input.buildings[i]; const auto& b=packet->buildings[i];
        assert(a.asset_id==b.asset_id && a.instance_id==b.instance_id && a.key==b.key && a.use==b.use);
        for (std::size_t v=0;v<8;++v) for (std::size_t axis=0;axis<3;++axis)
            assert(b.positions[v][axis]==static_cast<float>(a.vertices[v][axis]-frame.origin.render_origin[axis]));
        for (std::size_t axis=0;axis<3;++axis)
        {
            float low=b.positions[0][axis],high=low;
            for (const auto& p:b.positions) { low=std::min(low,p[axis]);high=std::max(high,p[axis]); }
            assert(b.minimum[axis]==low && b.maximum[axis]==high && low<high);
        }
        // Independent determinant/dot test on actual narrowed coordinates:
        // every triangle points away from the cuboid volume centre.
        for (std::size_t f=0;f<12;++f)
        {
            const auto v0=b.indices[3*f],v1=b.indices[3*f+1],v2=b.indices[3*f+2];
            assert(v0==a.triangles[f][0] && v1==a.triangles[f][1] && v2==a.triangles[f][2]);
            GlobalPosition u{},v{},away{};
            for (std::size_t axis=0;axis<3;++axis)
            {
                u[axis]=double(b.positions[v1][axis])-b.positions[v0][axis];
                v[axis]=double(b.positions[v2][axis])-b.positions[v0][axis];
                away[axis]=double(b.positions[v0][axis])-(double(b.minimum[axis])+b.maximum[axis])/2;
            }
            assert((u[1]*v[2]-u[2]*v[1])*away[0]+(u[2]*v[0]-u[0]*v[2])*away[1]+
                (u[0]*v[1]-u[1]*v[0])*away[2]>0);
        }
    }
}
int main()
{
    Controller controller;auto idx=grid();auto owner=controller.attach("test",idx.identity(),idx);assert(owner);
    Inputs request{{3400,4400,200},{0,0},0,0,0,1,{}};
    assert(controller.update(*owner,1,request));auto frame=controller.snapshot();assert(frame);
    std::array<Building,2> buildings{{building("B01","FORME-BUILDING-CENTRAL-B01-BLOCKOUT",
        "FORME-BUILDING-CENTRAL-B01-BLOCKOUT@T0403:B01",{3300,4400,3320,4420}),
        building("B02","FORME-BUILDING-CENTRAL-B02-BLOCKOUT","FORME-BUILDING-CENTRAL-B02-BLOCKOUT@T0403:B02",{3330,4400,3350,4420})}};
    auto input=city(buildings);check(input,*frame);
    auto saved=project(input,*frame);assert(saved);
    auto reject=[&](auto change){auto copy=buildings;change(copy);assert(!project(city(copy),*frame));};
    reject([](auto& b){b[0].triangles[0]={0,1,2};});
    reject([](auto& b){b[0].vertices[7][2]+=1;});
    reject([](auto& b){b[0].terrain_max_m=140;});
    reject([](auto& b){b[0].draft_exclusion_distance_m=0;});
    reject([](auto& b){b[0].terrain_grid_intersections=11001;});
    reject([](auto& b){b[0].vertices[0][0]=std::numeric_limits<double>::quiet_NaN();});
    reject([](auto& b){b[0].instance_id=b[1].instance_id;});
    reject([](auto& b){std::swap(b[0],b[1]);});
    reject([](auto& b){b[1]=b[0];});
    reject([](auto& b){b[1]=building(b[1].key,b[1].asset_id,b[1].instance_id,{3320,4400,3340,4420});});
    reject([](auto& b){b[1]=building(b[1].key,b[1].asset_id,b[1].instance_id,{3072,4400,3100,4420});});
    auto bad=input;bad.vertex_count++;assert(!project(bad,*frame));bad=input;bad.source_sha256[2]="bad";assert(!project(bad,*frame));
    bad=input;bad.tile_id="T0404";assert(!project(bad,*frame));bad=input;bad.terrain_samples_per_axis=512;assert(!project(bad,*frame));
    auto other=*frame;other.identity.world_id="FORME-WORLD-OTHER";assert(!project(input,other));
    other=*frame;other.origin.render_origin={1e20,1e20,1e20};assert(!project(input,other));
    other=*frame;other.plan.selected.push_back(other.plan.selected.front());assert(!project(input,other));
    // Distinct valid source footprints lose a sub-F32 gap after subtraction at local x=-80.
    reject([](auto& b){b[1]=building(b[1].key,b[1].asset_id,b[1].instance_id,{3320.000001,4400,3340,4420});});
    assert(controller.update(*owner,2,request));auto newer=controller.snapshot();assert(newer && !matchesFrame(*saved,*newer));
    check(input,*newer);
    request.camera={4300,4400,200};assert(controller.update(*owner,3,request));
    assert(!project(input,*controller.snapshot()));
    std::cout << "PASS synthetic mass geometry, exact stable IDs, outward F32 faces, bounds, stale/selected frame and invalid inputs\n";
    // EXTERNAL_FIXTURE
}
'''

if args.city:
    data = args.city.read_bytes()
    assert hashlib.sha256(data).hexdigest() == 'e31f2ad3da8330dcd5e71b7ccf19f5f535ecd47b1ed070e5aee21f407ff40f09'
    actual = json.loads(data)
    def cpp(value):
        if isinstance(value, str):
            return json.dumps(value, ensure_ascii=True)
        if isinstance(value, list):
            return '{' + ','.join(cpp(x) for x in value) + '}'
        assert type(value) in (float, int)
        return repr(value)
    assignments = ['std::vector<Building> real;']
    for row in actual['buildings']:
        assignments.append('real.emplace_back();')
        for name in ('key','asset_id','instance_id','use','bounds_xy_m','authored_mass_height_m','terrain_min_m',
                     'terrain_max_m','terrain_grid_intersections','draft_exclusion_distance_m','base_z_m','roof_z_m'):
            assignments.append(f'real.back().{name}={cpp(row[name])};')
        for kind in ('vertices','triangles'):
            for i, item in enumerate(row[kind]):
                assignments.append(f'real.back().{kind}[{i}]={cpp(item)};')
    assignments.append('auto generated=city(real);')
    for name in ('schema_version','classification','world_id','tile_id','coordinate_system','provenance','building_count',
                 'vertex_count','triangle_count','source_inventory_sha256','terrain_sha256','terrain_samples_per_axis','authoring_exclusion_margin_m'):
        assignments.append(f'generated.{name}={cpp(actual[name])};')
    paths = ('source-assets/buildings/central-city-T0403-blockout.json','world/region-index/planning-tiles.csv',
             'world/roads-and-transport/road-network-draft.geojson','world/hydrology/river-network-draft.geojson',
             'world/hydrology/inland-waterbodies-draft.geojson','source-assets/terrain/generate_world_tile.py')
    assignments.append('generated.source_sha256='+cpp([actual['source_sha256'][path] for path in paths])+';')
    assignments.append('check(generated,*frame);assert(real.size()==9);std::cout << "PASS pinned OAR city: 9 buildings / 72 vertices / 108 outward triangles\\n";')
    fixture = fixture.replace('// EXTERNAL_FIXTURE', '\n'.join(assignments))

with tempfile.TemporaryDirectory() as work:
    work = Path(work)
    source = work / 'city.cpp'
    executable = work / 'city'
    source.write_text(fixture, encoding='utf-8')
    subprocess.run(['c++','-std=c++20','-Wall','-Wextra','-Werror','-I',str(VIEW),str(source),'-o',str(executable)],check=True)
    subprocess.run([str(executable)],check=True)
