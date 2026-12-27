#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Standalone C++20 city geometry projection, optional exact OAR artifact bridge."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
VIEW = ROOT / 'indra/newview'
assert all(name in (VIEW / 'CMakeLists.txt').read_text() for name in ('formeworldcityprojection.h','formeworldcitydetails.h'))
parser = argparse.ArgumentParser()
parser.add_argument('--city', type=Path)
parser.add_argument('--details', type=Path)
args = parser.parse_args()
if args.details and not args.city: parser.error('--details requires --city')

fixture = r'''
#include "formeworldcitydetails.h"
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
namespace Details=ForMeWorldCityDetails;
void setBox(Details::Component& c,const Details::Box& b)
{
    c.bounds=b;c.vertices={{{b[0],b[1],b[2]},{b[3],b[1],b[2]},{b[3],b[4],b[2]},{b[0],b[4],b[2]},
        {b[0],b[1],b[5]},{b[3],b[1],b[5]},{b[3],b[4],b[5]},{b[0],b[4],b[5]}}};c.triangles=FACES;
}
void checkDetails(const City& input,const Snapshot& frame)
{
    std::array<std::array<std::string,5>,2> ids;
    std::array<std::array<Details::Component,5>,2> components{};
    std::array<Details::Group,2> groups{};
    const std::array<std::string_view,5> keys{"south-r01-b01","east-r01-b01","north-r01-b01","west-r01-b01","roof-crown"};
    const std::array<std::string_view,5> sides{"south","east","north","west","roof"};
    for (std::size_t g=0;g<2;++g)
    {
        const auto& mass=input.buildings[g];const auto b=Details::Detail::parentBox(mass);
        const std::array<Details::Box,5> boxes{{{b[0]+2,b[1]-.1,104,b[0]+4,b[1],106},
            {b[3],b[1]+2,104,b[3]+.1,b[1]+4,106},{b[0]+2,b[4],104,b[0]+4,b[4]+.1,106},
            {b[0]-.1,b[1]+2,104,b[0],b[1]+4,106},{b[0]+5,b[1]+5,b[5],b[3]-5,b[4]-5,b[5]+2}}};
        for (std::size_t i=0;i<5;++i)
        {
            ids[g][i]=std::string(mass.instance_id)+"/"+std::string(keys[i]);
            auto& c=components[g][i];c.key=keys[i];c.id=ids[g][i];c.anchor_face=sides[i];
            c.kind=i<4?"facade-panel":"roof-crown";c.material_id=i<4?"FORME-MAT-RESIDENTIAL-ACCENT":"FORME-MAT-ROOF-CROWN-ACCENT";
            setBox(c,boxes[i]);
        }
        groups[g]={mass.asset_id,mass.instance_id,mass.key,mass.use,b,{b[0]-.1,b[1]-.1,b[3]+.1,b[4]+.1},5,components[g]};
    }
    Details::Source source{1,"draft-city-decorative-detail-source-geometry",WORLD,TILE,"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP",
        "Original FORME decorative source massing details; no external assets.",2,10,8,2,80,120,DIGEST,DIGEST,DIGEST,DIGEST,groups};
    auto packet=Details::project(input,source,DIGEST,frame);assert(packet && Details::matchesFrame(*packet,frame) && !packet->runtimeReady());
    for (std::size_t g=0;g<2;++g)
    {
        assert(packet->groups[g].parent_instance_id==input.buildings[g].instance_id && packet->groups[g].components.size()==5);
        for (std::size_t i=0;i<5;++i)
        {
            const auto& a=components[g][i];const auto& c=packet->groups[g].components[i];
            assert(c.id==a.id && c.key==a.key && c.kind==a.kind && c.anchor_face==a.anchor_face && c.material_id==a.material_id);
            for (std::size_t v=0;v<8;++v) for (std::size_t k=0;k<3;++k)
                assert(c.positions[v][k]==static_cast<float>(a.vertices[v][k]-frame.origin.render_origin[k]));
            for (std::size_t f=0;f<12;++f)
            {
                GlobalPosition u{},v{},away{};
                for (std::size_t k=0;k<3;++k)
                {
                    const double p=c.positions[c.indices[3*f]][k];
                    u[k]=double(c.positions[c.indices[3*f+1]][k])-p;v[k]=double(c.positions[c.indices[3*f+2]][k])-p;
                    away[k]=p-(double(c.minimum[k])+c.maximum[k])/2;
                }
                assert((u[1]*v[2]-u[2]*v[1])*away[0]+(u[2]*v[0]-u[0]*v[2])*away[1]+(u[0]*v[1]-u[1]*v[0])*away[2]>0);
            }
        }
    }
    auto wrong=source;wrong.component_count++;assert(!Details::project(input,wrong,DIGEST,frame));
    wrong=source;wrong.terrain_sha256="wrong";assert(!Details::project(input,wrong,DIGEST,frame));
    assert(!Details::project(input,source,"wrong",frame));
    auto change=[&](auto modify){auto saved=components[0][0];modify(components[0][0]);assert(!Details::project(input,source,DIGEST,frame));components[0][0]=saved;};
    change([](auto& c){c.material_id="FORME-MAT-ROOF-CROWN-ACCENT";});
    change([](auto& c){c.anchor_face="east";});
    change([](auto& c){c.id="wrong";});
    change([](auto& c){c.triangles[0]={0,1,2};});
    change([](auto& c){auto b=c.bounds;b[4]-=.01;setBox(c,b);});
    change([](auto& c){auto b=c.bounds;b[1]-=1;setBox(c,b);});
    change([](auto& c){auto b=c.bounds;b[3]=b[0]+1e-8;setBox(c,b);});
    auto previous=groups[0].expanded_bounds;groups[0].expanded_bounds[0]+=.01;assert(!Details::project(input,source,DIGEST,frame));groups[0].expanded_bounds=previous;
    auto changed=frame;changed.origin.frame_sequence++;assert(!Details::matchesFrame(*packet,changed));
    std::cout << "PASS synthetic 10 decorative components, parent anchors, stable IDs, materials, outward F32 faces and invalid input\n";
}
void checkActualDetails(const City& input,const Details::Source& details,std::string_view pin,const Snapshot& frame)
{
    auto packet=Details::project(input,details,pin,frame);assert(packet && Details::matchesFrame(*packet,frame));
    assert(packet->groups.size()==9);std::size_t count=0,triangles=0;
    for (std::size_t g=0;g<packet->groups.size();++g)
    {
        const auto& group=packet->groups[g];const auto& source=details.buildings[g];
        assert(group.parent_instance_id==source.parent_instance_id && group.components.size()==source.components.size());
        for (std::size_t i=0;i<group.components.size();++i)
        {
            const auto& c=group.components[i];const auto& a=source.components[i];++count;
            assert(c.id==a.id && c.material_id==a.material_id && c.anchor_face==a.anchor_face && c.key==a.key && c.kind==a.kind);
            for (std::size_t v=0;v<8;++v) for (std::size_t k=0;k<3;++k)
                assert(c.positions[v][k]==static_cast<float>(a.vertices[v][k]-frame.origin.render_origin[k]));
            const auto& p=packet->mass.buildings[g];
            if (c.anchor_face=="south") assert(c.maximum[1]==p.minimum[1]);
            else if (c.anchor_face=="east") assert(c.minimum[0]==p.maximum[0]);
            else if (c.anchor_face=="north") assert(c.minimum[1]==p.maximum[1]);
            else if (c.anchor_face=="west") assert(c.maximum[0]==p.minimum[0]);
            else {assert(c.anchor_face=="roof");assert(c.minimum[2]==p.maximum[2]);}
            for (std::size_t f=0;f<12;++f)
            {
                GlobalPosition u{},v{},away{};++triangles;
                for (std::size_t k=0;k<3;++k)
                {
                    const double p0=c.positions[c.indices[3*f]][k];
                    u[k]=double(c.positions[c.indices[3*f+1]][k])-p0;v[k]=double(c.positions[c.indices[3*f+2]][k])-p0;
                    away[k]=p0-(double(c.minimum[k])+c.maximum[k])/2;
                }
                assert((u[1]*v[2]-u[2]*v[1])*away[0]+(u[2]*v[0]-u[0]*v[2])*away[1]+(u[0]*v[1]-u[1]*v[0])*away[2]>0);
            }
        }
    }
    assert(count==1165 && triangles==13980);
    std::cout << "PASS exact OAR 1165 decorative solids / 9320 vertices / 13980 outward triangles with parent anchors\n";
}
int main()
{
    Controller controller;auto idx=grid();auto owner=controller.attach("test",idx.identity(),idx);assert(owner);
    Inputs request{{3400,4400,200},{0,0},0,0,0,1,{}};
    assert(controller.update(*owner,1,request));auto frame=controller.snapshot();assert(frame);
    std::array<Building,2> buildings{{building("B01","FORME-BUILDING-CENTRAL-B01-BLOCKOUT",
        "FORME-BUILDING-CENTRAL-B01-BLOCKOUT@T0403:B01",{3300,4400,3320,4420}),
        building("B02","FORME-BUILDING-CENTRAL-B02-BLOCKOUT","FORME-BUILDING-CENTRAL-B02-BLOCKOUT@T0403:B02",{3330,4400,3350,4420})}};
    auto input=city(buildings);check(input,*frame);checkDetails(input,*frame);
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
    if args.details:
        raw = args.details.read_bytes()
        assert hashlib.sha256(raw).hexdigest() == '6150a00ff52422ed3394a423d5527d05a6e3ff62cabeb1b3576ac9b69f13ac57'
        detail = json.loads(raw)
        n = len(detail['buildings'])
        assignments.append(f'std::vector<std::vector<Details::Component>> detailComponents({n});')
        assignments.append(f'std::vector<Details::Group> detailGroups({n});')
        for g, group in enumerate(detail['buildings']):
            for name in ('parent_asset_id','parent_instance_id','key','use','component_count'):
                assignments.append(f'detailGroups[{g}].{name}={cpp(group[name])};')
            assignments.append(f'detailGroups[{g}].parent_bounds={cpp(group["parent_bounds_m"])};')
            assignments.append(f'detailGroups[{g}].expanded_bounds={cpp(group["expanded_bounds_xy_m"])};')
            for c in group['components']:
                assignments.append(f'detailComponents[{g}].emplace_back();')
                for name, field in (('key','component_key'),('id','component_id'),('kind','kind'),('anchor_face','anchor_face'),('material_id','material_id'),('bounds','bounds_m')):
                    assignments.append(f'detailComponents[{g}].back().{name}={cpp(c[field])};')
                for kind in ('vertices','triangles'):
                    for i, item in enumerate(c[kind]):
                        assignments.append(f'detailComponents[{g}].back().{kind}[{i}]={cpp(item)};')
            assignments.append(f'detailGroups[{g}].components=detailComponents[{g}];')
        assignments.append('Details::Source actualDetails{};')
        for name in ('schema_version','classification','world_id','tile_id','coordinate_system','provenance','building_count','component_count','facade_panel_count','roof_crown_count','vertex_count','triangle_count','source_parent_sha256','source_style_sha256','terrain_sha256','source_inventory_sha256'):
            assignments.append(f'actualDetails.{name}={cpp(detail[name])};')
        assignments.append('actualDetails.buildings=detailGroups;')
        assignments.append('checkActualDetails(generated,actualDetails,' + cpp(hashlib.sha256(data).hexdigest()) + ',*frame);')
    fixture = fixture.replace('// EXTERNAL_FIXTURE', '\n'.join(assignments))

with tempfile.TemporaryDirectory() as work:
    work = Path(work)
    source = work / 'city.cpp'
    executable = work / 'city'
    source.write_text(fixture, encoding='utf-8')
    subprocess.run(['c++','-std=c++20','-Wall','-Wextra','-Werror','-I',str(VIEW),str(source),'-o',str(executable)],check=True)
    subprocess.run([str(executable)],check=True)
