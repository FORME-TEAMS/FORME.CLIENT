#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Standalone C++20 city geometry projection, optional exact OAR artifact bridge."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import struct
import tempfile

ROOT = Path(__file__).resolve().parents[2]
VIEW = ROOT / 'indra/newview'
assert all(name in (VIEW / 'CMakeLists.txt').read_text() for name in ('formeworldcityprojection.h','formeworldcitydetails.h','formeworldcitymaterials.h','formeworldcitymesh.h','formeworldcitynative.h','formeworldpedestrianprojection.h','formeworldpedestrianpavement.h','formeworldlicensedfacade.h','formeworldlicensedfacadesource.h','formeworldlicensedfacadesource.cpp','formeworldlicensedfacadejson.h','formeworldlicensedfacadeverifiedmaterial.cpp','formeworldlicensedfacadetexturedecode.h','formeworldlicensedfacadetexturedecode.cpp','formeworldlicensedfacadematerial.h','formeworldlicensedfacademips.h','formeworldlicensedfacadematerialnative.h','formeworldlicensedfacadematerialnative.cpp','formeworldlicensedfacadedraw.h','formeworldlicensedfacadeuploadprep.h','formeworldlicensedfacadeuploadprep.cpp','formeworldlicensedfacadetangents.h','formeworldlicensedfacadetangents.cpp','formeworldlicensedfacadegpusmoke.h','formeworldlicensedfacadegpusmoke.cpp','formeworldlicensedentrance.h','formeworldlicensedroofline.h'))
parser = argparse.ArgumentParser()
parser.add_argument('--city', type=Path)
parser.add_argument('--details', type=Path)
parser.add_argument('--materials', type=Path)
parser.add_argument('--promenades', type=Path)
parser.add_argument('--pavement',type=Path)
parser.add_argument('--facade-dir',type=Path); parser.add_argument('--facade-binding',type=Path)
parser.add_argument('--facade-materials',action='store_true')
parser.add_argument('--facade-source-bundle',action='store_true')
parser.add_argument('--facade-boost-prefix',type=Path)
parser.add_argument('--facade-codec-surrogate',action='store_true')
parser.add_argument('--facade-codec-arm-gate',action='store_true')
parser.add_argument('--facade-native-surrogate',action='store_true')
parser.add_argument('--facade-mikk-archive',type=Path)
parser.add_argument('--facade-gpu-smoke-surrogate',action='store_true')
parser.add_argument('--entrance-dir',type=Path); parser.add_argument('--entrance-binding',type=Path)
parser.add_argument('--roofline-dir',type=Path); parser.add_argument('--roofline-binding',type=Path)
args = parser.parse_args()
if args.facade_boost_prefix and not args.facade_source_bundle: parser.error("--facade-boost-prefix requires exact source bundle")
if args.facade_codec_surrogate and not args.facade_source_bundle: parser.error("--facade-codec-surrogate requires exact source bundle")
if args.facade_codec_arm_gate and not args.facade_codec_surrogate: parser.error("--facade-codec-arm-gate requires codec surrogate")
if args.facade_source_bundle and not (args.facade_dir and args.facade_binding and not args.facade_materials and not args.entrance_dir): parser.error("--facade-source-bundle requires exact separate facade source")
if args.facade_gpu_smoke_surrogate and not args.facade_mikk_archive: parser.error('--facade-gpu-smoke-surrogate requires exact facade Mikk fixture')
if args.facade_mikk_archive and not args.facade_native_surrogate: parser.error('--facade-mikk-archive requires exact facade native surrogate fixture')
if args.facade_native_surrogate and not args.facade_materials: parser.error('--facade-native-surrogate requires exact facade materials fixture')
if args.facade_materials and (not args.facade_dir or args.entrance_dir): parser.error('--facade-materials requires exact facade source only')
if bool(args.roofline_dir)!=bool(args.roofline_binding) or (args.roofline_dir and not args.entrance_dir): parser.error('--roofline-dir and --roofline-binding require exact previous entrance parents')
if bool(args.entrance_dir)!=bool(args.entrance_binding) or (args.entrance_dir and not args.facade_dir): parser.error('--entrance-dir and --entrance-binding require the exact --facade-dir and --facade-binding parents')
if bool(args.facade_dir)!=bool(args.facade_binding) or (args.facade_dir and (not args.city or not args.details or args.materials or args.promenades)): parser.error('--facade-dir and --facade-binding require --city and --details, run separately from other optional fixtures')
if args.pavement and not args.promenades: parser.error('--pavement requires --promenades, --city and --details')
if args.promenades and (not args.city or not args.details): parser.error('--promenades requires --city and --details')
if args.promenades and args.materials: parser.error('run material and promenade fixtures separately')
if args.materials and (not args.city or not args.details): parser.error('--materials requires --city and --details')
if args.details and not args.city: parser.error('--details requires --city')

fixture = r'''
#include "formeworldcitymesh.h"
#include "formeworldlicensedfacade.h"
#ifdef FORME_FACADE_SOURCE_BUNDLE
#include "formeworldlicensedfacadesource.h"
#ifdef FORME_FACADE_JSON_REAL
#include "formeworldlicensedfacadejson.h"
#include <boost/version.hpp>
#include <iterator>
static_assert(BOOST_VERSION==109000);
#endif
#ifdef FORME_FACADE_CODEC_SURROGATE
#include "formeworldlicensedfacadetexturedecode.h"
#include "llimage.h"
#endif
#include <bit>
#include <fstream>
#endif
#include "formeworldlicensedfacadematerial.h"
#include "formeworldlicensedfacademips.h"
#ifdef FORME_FACADE_NATIVE_SURROGATE
#include "formeworldlicensedfacadematerialnative.h"
#include "formeworldlicensedfacadedraw.h"
#include "formeworldlicensedfacadeuploadprep.h"
#ifdef FORME_FACADE_MIKK_REAL
#include "formeworldlicensedfacadetangents.h"
#include <cfloat>
#include <mikktspace/mikktspace.hh>
#ifdef FORME_FACADE_GPU_SMOKE_SURROGATE
#include "formeworldlicensedfacadegpusmoke.h"
#include "llgl.h"
#endif
#endif
#endif
#include <set>
#include <fstream>
#include "formeworldlicensedentrance.h"
#include "formeworldlicensedroofline.h"
#include "formeworldpedestrianprojection.h"
#include "formeworldpedestrianpavement.h"
#include "formeworldpavementmips.h"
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
namespace Materials=ForMeWorldCityMaterials;
void checkMaterialSolid(const Materials::Solid& source,const Materials::SolidPacket& p,
    const std::array<GlobalPosition,8>& original,const Snapshot& frame)
{
    assert(p.source_solid_id==source.source_solid_id && p.parent_instance_id==source.parent_instance_id && p.kind==source.kind);
    for (std::size_t i=0;i<6;++i)
    {
        const auto& a=source.faces[i];const auto& b=p.faces[i];
        assert(Materials::IDS[b.material_index]==a.material_id);
        for (std::size_t j=0;j<4;++j)
        {
            for (std::size_t k=0;k<3;++k)
                assert(b.positions[j][k]==static_cast<float>(original[a.vertex_indices[j]][k]-frame.origin.render_origin[k]));
            for (std::size_t k=0;k<2;++k) assert(b.uv_m[j][k]==static_cast<float>(a.uv_m[j][k]));
        }
        for (std::size_t j=0;j<2;++j)
        {
            std::array<std::uint16_t,3> idx{};
            for (std::size_t k=0;k<3;++k)
            {
                idx[k]=b.indices[3*j+k];assert(idx[k]<4);
                assert(a.vertex_indices[idx[k]]==FACES[2*i+j][k]);
            }
            GlobalPosition u{},v{};
            for (std::size_t k=0;k<3;++k)
            {
                u[k]=double(b.positions[idx[1]][k])-b.positions[idx[0]][k];
                v[k]=double(b.positions[idx[2]][k])-b.positions[idx[0]][k];
            }
            const GlobalPosition cross{u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0]};
            assert(cross[0]*b.normal[0]+cross[1]*b.normal[1]+cross[2]*b.normal[2]>0);
            const auto& uv0=b.uv_m[idx[0]];const auto& uv1=b.uv_m[idx[1]];const auto& uv2=b.uv_m[idx[2]];
            const double du1=double(uv1[0])-uv0[0],dv1=double(uv1[1])-uv0[1],du2=double(uv2[0])-uv0[0],dv2=double(uv2[1])-uv0[1];
            assert(du1*dv2-dv1*du2>0 && b.tangent[3]==1);
            // Metric U/V increase along the authored tangent/bitangent on actual geometry.
            const double along=u[0]*b.tangent[0]+u[1]*b.tangent[1]+u[2]*b.tangent[2];
            const GlobalPosition bitangent{b.normal[1]*b.tangent[2]-b.normal[2]*b.tangent[1],
                b.normal[2]*b.tangent[0]-b.normal[0]*b.tangent[2],b.normal[0]*b.tangent[1]-b.normal[1]*b.tangent[0]};
            const double across=u[0]*bitangent[0]+u[1]*bitangent[1]+u[2]*bitangent[2];
            assert(std::abs(along-du1)<.01 && std::abs(across-dv1)<.01);
        }
    }
}
void checkSyntheticMaterials(const City& input,const Snapshot& frame)
{
    const auto& b=input.buildings.front();auto mass=project(input,frame);assert(mass);
    Materials::Solid s{b.instance_id,b.instance_id,"mass",{}};
    const std::array<std::string_view,6> names{"bottom","roof","south","east","north","west"};
    const std::array<std::array<std::uint32_t,4>,6> verts{{{0,1,2,3},{4,5,6,7},{0,1,4,5},{1,2,5,6},{2,3,6,7},{0,3,4,7}}};
    const double x=b.vertices[6][0]-b.vertices[0][0],y=b.vertices[6][1]-b.vertices[0][1],z=b.vertices[6][2]-b.vertices[0][2];
    using UVRow=std::array<Materials::Pair,4>;
    const std::array<UVRow,6> uv{{UVRow{{{0,y},{x,y},{x,0},{0,0}}},
        UVRow{{{0,0},{x,0},{x,y},{0,y}}},UVRow{{{0,0},{x,0},{0,z},{x,z}}},
        UVRow{{{0,0},{y,0},{0,z},{y,z}}},UVRow{{{0,0},{x,0},{0,z},{x,z}}},
        UVRow{{{y,0},{0,0},{y,z},{0,z}}}}};
    for (std::size_t i=0;i<6;++i)
        s.faces[i]={names[i],i==0?"FORME-MAT-CITY-BASE":i==1?"FORME-MAT-CITY-ROOF":"FORME-MAT-RESIDENTIAL-WALL",
            {static_cast<std::uint32_t>(2*i),static_cast<std::uint32_t>(2*i+1)},verts[i],uv[i]};
    std::array<bool,Materials::MATERIAL_COUNT> used{};
    auto trySolid=[&](const auto& solid){return Materials::Detail::projectSolid(solid,b.instance_id,b.instance_id,"mass",
        "FORME-MAT-RESIDENTIAL-WALL",b.vertices,mass->buildings[0].positions,used);};
    auto p=trySolid(s);assert(p);checkMaterialSolid(s,*p,b.vertices,frame);
    auto before=used;auto reject=[&](auto modify){auto bad=s;modify(bad);assert(!trySolid(bad) && used==before);};
    reject([](auto& bad){bad.faces[5].uv_m[0][0]+=1;});
    reject([](auto& bad){std::swap(bad.faces[2].vertex_indices[0],bad.faces[2].vertex_indices[1]);});
    reject([](auto& bad){bad.faces[0].triangle_indices={1,0};});
    reject([](auto& bad){bad.faces[1].material_id="FORME-MAT-CITY-BASE";});
    reject([](auto& bad){bad.source_solid_id="wrong";});
    std::array<Materials::Material,Materials::MATERIAL_COUNT> palette{};
    for (std::size_t i=0;i<palette.size();++i) palette[i]={Materials::IDS[i],{.2,.3,.4},.8,0};
    assert(Materials::Detail::palette(palette));auto copy=palette;copy[1].id=copy[0].id;assert(!Materials::Detail::palette(copy));
    copy=palette;copy[0].roughness=.59;assert(!Materials::Detail::palette(copy));
    copy=palette;copy[0].base_color_linear_rgb[1]=std::numeric_limits<double>::quiet_NaN();assert(!Materials::Detail::palette(copy));
    Materials::Packet forBatch{};forBatch.geometry.mass=std::move(*mass);
    forBatch.geometry.groups.push_back({std::string(b.instance_id),{}, {}});
    forBatch.geometry.mass.buildings.resize(1);forBatch.solids.push_back(*p);
    auto mesh=ForMeWorldCityMesh::Detail::batch(std::move(forBatch));
    assert(mesh && mesh->groups.size()==1 && mesh->groups[0].batches.size()==3);
    std::size_t nfaces=0,nverts=0;for (const auto& bin:mesh->groups[0].batches) {nfaces+=bin.faces.size();nverts+=bin.positions.size();}
    assert(nfaces==6 && nverts==24 && ForMeWorldCityMesh::matchesFrame(*mesh,frame));
    std::cout << "PASS synthetic six face UV orientations, canonical corners/indices, matte palette and rejection\n";
}
namespace CityMesh=ForMeWorldCityMesh;
void checkCityMesh(const City& input,const Details::Source& details,const Materials::Source& source,
    std::string_view massPin,std::string_view detailsPin,const Snapshot& frame,const Materials::Packet& reference)
{
    auto packet=CityMesh::build(input,details,source,massPin,detailsPin,frame);
    assert(packet && CityMesh::matchesFrame(*packet,frame) && !packet->runtimeReady() && packet->binding.buildings.empty());
    assert(packet->groups.size()==input.buildings.size());
    std::size_t cursor=0,faces=0,verts=0,indices=0;
    for (std::size_t g=0;g<packet->groups.size();++g)
    {
        const auto& group=packet->groups[g];assert(group.parent_instance_id==input.buildings[g].instance_id);
        assert(group.solids.size()==details.buildings[g].components.size()+1);
        std::vector<std::array<bool,6>> seen(group.solids.size());
        RenderPosition low=reference.solids[cursor].faces[0].positions[0],high=low;
        int last=-1;
        for (const auto& bin:group.batches)
        {
            assert(bin.material_index>last && !bin.faces.empty());last=bin.material_index;
            assert(bin.positions.size()==4*bin.faces.size() && bin.indices.size()==6*bin.faces.size());
            assert(bin.normals.size()==bin.positions.size() && bin.tangents.size()==bin.positions.size() && bin.uv_m.size()==bin.positions.size());
            for (std::size_t i=0;i<bin.faces.size();++i)
            {
                const auto& r=bin.faces[i];assert(r.solid_index<seen.size() && r.face_index<6 && !seen[r.solid_index][r.face_index]);
                seen[r.solid_index][r.face_index]=true;
                assert(r.first_vertex==4*i && r.first_index==6*i);
                const auto& solid=reference.solids[cursor+r.solid_index];const auto& f=solid.faces[r.face_index];
                const auto& identity=group.solids[r.solid_index];
                assert(identity.source_solid_id==solid.source_solid_id && identity.parent_instance_id==solid.parent_instance_id && identity.kind==solid.kind);
                assert(bin.material_index==f.material_index);
                for (std::size_t v=0;v<4;++v)
                {
                    const auto k=r.first_vertex+v;
                    assert(bin.positions[k]==f.positions[v] && bin.normals[k]==f.normal && bin.tangents[k]==f.tangent && bin.uv_m[k]==f.uv_m[v]);
                    for (std::size_t axis=0;axis<3;++axis) {low[axis]=std::min(low[axis],bin.positions[k][axis]);high[axis]=std::max(high[axis],bin.positions[k][axis]);}
                }
                for (std::size_t k=0;k<6;++k) assert(bin.indices[r.first_index+k]==r.first_vertex+f.indices[k]);
            }
            faces+=bin.faces.size();verts+=bin.positions.size();indices+=bin.indices.size();
        }
        for (const auto& bits:seen) for (bool bit:bits) assert(bit);
        assert(group.minimum==low && group.maximum==high);
        cursor+=group.solids.size();
    }
    assert(cursor==1174 && faces==7044 && verts==28176 && indices==42264);
    auto stale=frame;stale.origin.frame_sequence++;assert(!CityMesh::matchesFrame(*packet,stale));
    std::cout << "PASS exact OAR grouped material batches: 9 groups / 1174 solids / 7044 faces / 28176 corners / 42264 U16 indices\n";
}
void checkActualMaterials(const City& input,const Details::Source& details,const Materials::Source& source,
    std::string_view massPin,std::string_view detailsPin,const Snapshot& frame)
{
    auto packet=Materials::project(input,details,source,massPin,detailsPin,frame);
    assert(packet && Materials::matchesFrame(*packet,frame) && !packet->runtimeReady() && packet->solids.size()==1174);
    for (const auto& m:source.materials)
    {
        const auto i=Materials::Detail::materialIndex(m.id);assert(i);
        const auto& p=packet->materials[*i];assert(p.id==m.id && p.roughness==static_cast<float>(m.roughness) && p.metallic==0);
        for (std::size_t k=0;k<3;++k) assert(p.base_color_linear_rgb[k]==static_cast<float>(m.base_color_linear_rgb[k]));
    }
    std::size_t n=0;
    for (std::size_t g=0;g<input.buildings.size();++g)
    {
        checkMaterialSolid(source.solids[n],packet->solids[n],input.buildings[g].vertices,frame);++n;
        for (const auto& c:details.buildings[g].components)
        {
            checkMaterialSolid(source.solids[n],packet->solids[n],c.vertices,frame);++n;
        }
    }
    assert(n==1174);
    auto wrong=source;wrong.face_count--;assert(!Materials::project(input,details,wrong,massPin,detailsPin,frame));
    assert(!Materials::project(input,details,source,massPin,"wrong",frame));
    std::vector<Materials::Solid> tampered(source.solids.begin(),source.solids.end());
    wrong=source;wrong.solids=tampered;tampered.back().faces[5].uv_m[0][0]+=1;
    assert(!Materials::project(input,details,wrong,massPin,detailsPin,frame));
    auto other=frame;other.origin.frame_sequence++;assert(!Materials::matchesFrame(*packet,other));
    checkCityMesh(input,details,source,massPin,detailsPin,frame,*packet);
    std::cout << "PASS pinned OAR 13 matte materials, 1174 solids, 7044 faces, 28176 face corners / 14088 triangles\n";
}
struct MaterialFixture
{
    std::vector<std::string> strings;
    std::array<Materials::Material,Materials::MATERIAL_COUNT> palette{};
    std::vector<Materials::Solid> solids;
    std::string_view token()
    {
        strings.emplace_back();assert(std::cin >> strings.back());return strings.back();
    }
    void read(std::size_t n)
    {
        assert(n>0 && n<=Materials::MAX_SOLIDS);
        strings.reserve(Materials::MATERIAL_COUNT+15*n);
        solids.resize(n);
        for (auto& m:palette)
        {
            m.id=token();for (auto& v:m.base_color_linear_rgb) assert(std::cin >> v);
            assert(std::cin >> m.roughness >> m.metallic);
        }
        for (auto& solid:solids)
        {
            solid.source_solid_id=token();solid.parent_instance_id=token();solid.kind=token();
            for (auto& face:solid.faces)
            {
                face.face=token();face.material_id=token();
                for (auto& t:face.triangle_indices) assert(std::cin >> t);
                for (auto& v:face.vertex_indices) assert(std::cin >> v);
                for (auto& uv:face.uv_m) for (auto& v:uv) assert(std::cin >> v);
            }
        }
        std::string extra;assert(!(std::cin >> extra));
    }
};
namespace Ped=ForMeWorldPedestrianProjection;
namespace Pav=ForMeWorldPedestrianPavement;
void checkSyntheticPedestrian(const Snapshot& frame)
{
    const Rect bounds{3300,4400,3301,4401};const std::set<double> extrasX{3300,3300.5,3301},extrasY{4400,4400.5,4401};
    const auto xx=Ped::Detail::axisPoints(3300,3301,extrasX,3072),yy=Ped::Detail::axisPoints(4400,4401,extrasY,4096);
    std::vector<GlobalPosition> vertices;std::vector<Triangle> triangles;
    for (double y:yy) for (double x:xx) vertices.push_back({x,y,100.025});
    for (std::size_t y=0;y+1<yy.size();++y) for (std::size_t x=0;x+1<xx.size();++x)
    {
        const auto a=static_cast<std::uint32_t>(y*xx.size()+x),b=a+1,c=a+static_cast<std::uint32_t>(xx.size()),d=c+1;
        triangles.push_back({a,b,d});triangles.push_back({a,d,c});
    }
    Ped::Piece p{"FORME-PED-T0403-H01-01","promenade",bounds,10,10,{},{},{},{},{xx.size(),yy.size()},0,0,1,vertices,triangles};
    auto projected=Ped::Detail::projectPiece(p,frame,extrasX,extrasY,.025);assert(projected && projected->positions.size()==vertices.size());
    std::vector<Pav::Pair> uv;
    for (const auto& v:vertices) uv.push_back({(v[0]-Pav::ANCHOR[0])/Pav::REPEAT,(v[1]-Pav::ANCHOR[1])/Pav::REPEAT});
    const Pav::PieceBinding binding{p.id,vertices.size(),triangles.size(),uv};
    const auto material=Pav::Detail::pieceUV(p,*projected,binding);assert(material && material->piece_id==p.id);
    for (std::size_t n=0;n<uv.size();++n)
        assert((material->texture_uv[n]==Pav::RenderUV{static_cast<float>(uv[n][0]),static_cast<float>(uv[n][1])}));
    auto bad_binding=binding;bad_binding.piece_id="wrong";assert(!Pav::Detail::pieceUV(p,*projected,bad_binding));
    bad_binding=binding;bad_binding.parent_triangle_count++;assert(!Pav::Detail::pieceUV(p,*projected,bad_binding));
    bad_binding=binding;bad_binding.source_vertex_uv=bad_binding.source_vertex_uv.first(uv.size()-1);assert(!Pav::Detail::pieceUV(p,*projected,bad_binding));
    auto bad_uv=uv;bad_uv[0][0]+=.001;bad_binding=binding;bad_binding.source_vertex_uv=bad_uv;assert(!Pav::Detail::pieceUV(p,*projected,bad_binding));
    bad_uv=uv;bad_uv[0][1]=std::numeric_limits<double>::quiet_NaN();assert(!Pav::Detail::pieceUV(p,*projected,bad_binding));
    assert(!Pav::Detail::positive(Pav::RenderUV{1,1},Pav::RenderUV{1,1},Pav::RenderUV{1,2}));
    std::cout << "PASS synthetic pavement exact XY UV and malformed source rejection\n";

    auto bad=p;auto broken=triangles;std::swap(broken[0][1],broken[0][2]);bad.triangles=broken;assert(!Ped::Detail::projectPiece(bad,frame,extrasX,extrasY,.025));
    bad=p;auto displaced=vertices;displaced[1][0]+=.001;bad.vertices=displaced;assert(!Ped::Detail::projectPiece(bad,frame,extrasX,extrasY,.025));
    auto collapsed=frame;collapsed.origin.render_origin={1e20,1e20,1e20};assert(!Ped::Detail::projectPiece(p,collapsed,extrasX,extrasY,.025));
    std::cout << "PASS synthetic pedestrian lattice, exact topology and F32 collapse rejection\n";
}
struct PedestrianFixture
{
    std::vector<std::string> tokens;
    std::array<Ped::Piece,Ped::PIECES> pieces{};
    std::array<std::vector<std::string_view>,Ped::PIECES> routes,neighbours;
    std::array<std::vector<GlobalPosition>,Ped::PIECES> vertices;
    std::array<std::vector<Triangle>,Ped::PIECES> triangles;
    std::string_view token() {tokens.emplace_back();assert(std::cin>>tokens.back());return tokens.back();}
    void read(bool followed=false)
    {
        tokens.reserve(Ped::PIECES*32);
        std::size_t totalV=0,totalT=0;
        for (std::size_t i=0;i<Ped::PIECES;++i)
        {
            auto& p=pieces[i];p.id=token();p.kind=token();auto dest=token();if (dest!="-")p.destination_parent_instance_id=dest;
            double standoff=0;assert(std::cin>>standoff);if (standoff!=0)p.facade_standoff=standoff;
            for (auto& v:p.bounds) assert(std::cin>>v);
            assert(std::cin>>p.building_clearance>>p.draft_exclusion_clearance>>p.grid_shape[0]>>p.grid_shape[1]>>p.max_grade>>p.max_interpolation_error>>p.xy_area);
            std::size_t n=0;assert(std::cin>>n && n<=2);for (std::size_t j=0;j<n;++j)routes[i].push_back(token());p.routes=routes[i];
            assert(std::cin>>n && n<Ped::PIECES);for (std::size_t j=0;j<n;++j)neighbours[i].push_back(token());p.neighbours=neighbours[i];
            assert(std::cin>>n && n<=Ped::MAX_PIECE_VERTICES && n<=Ped::MAX_VERTICES-totalV);totalV+=n;vertices[i].resize(n);
            for (auto& v:vertices[i]) for (auto& k:v) assert(std::cin>>k);
            p.vertices=vertices[i];
            assert(std::cin>>n && n<=Ped::MAX_TRIANGLES-totalT);totalT+=n;triangles[i].resize(n);
            for (auto& t:triangles[i]) for (auto& k:t) assert(std::cin>>k);
            p.triangles=triangles[i];
        }
        if (!followed) {std::string extra;assert(!(std::cin>>extra));}
    }
};
void checkActualPedestrian(const City& input,const Details::Source& details,const Ped::Source& source,
    std::string_view massPin,std::string_view detailsPin,const Snapshot& frame)
{
    auto packet=Ped::project(input,details,source,massPin,detailsPin,frame);
    assert(packet && Ped::matchesFrame(*packet,frame) && !packet->runtimeReady() && packet->binding.buildings.empty());
    std::size_t vertices=0,triangles=0;
    for (std::size_t i=0;i<packet->pieces.size();++i)
    {
        const auto& a=source.pieces[i];const auto& b=packet->pieces[i];
        assert(a.id==b.id && a.kind==b.kind && a.destination_parent_instance_id==b.destination_parent_instance_id && a.grid_shape==b.grid_shape && a.bounds==b.global_bounds);
        assert(a.routes.size()==b.routes.size() && a.neighbours.size()==b.neighbours.size());
        for (std::size_t j=0;j<a.routes.size();++j) assert(a.routes[j]==b.routes[j]);
        for (std::size_t j=0;j<a.neighbours.size();++j) assert(a.neighbours[j]==b.neighbours[j]);
        vertices+=b.positions.size();triangles+=b.indices.size()/3;
        for (std::size_t j=0;j<a.vertices.size();++j)
        {
            for (std::size_t k=0;k<3;++k) assert(b.positions[j][k]==static_cast<float>(a.vertices[j][k]-frame.origin.render_origin[k]));
            for (std::size_t k=0;k<2;++k) assert(b.tile_uv_m[j][k]==static_cast<float>(a.vertices[j][k]-BOUNDS[k]));
        }
        for (std::size_t j=0;j<a.triangles.size();++j)
        {
            const auto& p=b.positions[b.indices[3*j]],&q=b.positions[b.indices[3*j+1]],&r=b.positions[b.indices[3*j+2]];
            assert((double(q[0])-p[0])*(double(r[1])-p[1])-(double(q[1])-p[1])*(double(r[0])-p[0])>0);
            for (std::size_t k=0;k<3;++k) assert(b.indices[3*j+k]==a.triangles[j][k]);
        }
    }
    assert(vertices==16794 && triangles==28848 && packet->pieces.size()==25);
    auto bad=source;bad.shared_edge_count++;assert(!Ped::project(input,details,bad,massPin,detailsPin,frame));
    bad=source;bad.source_details_sha256=DIGEST;assert(!Ped::project(input,details,bad,massPin,detailsPin,frame));
    std::vector<Ped::Piece> tampered(source.pieces.begin(),source.pieces.end());bad=source;bad.pieces=tampered;
    tampered.front().neighbours={};assert(!Ped::project(input,details,bad,massPin,detailsPin,frame));
    auto stale=frame;stale.origin.frame_sequence++;assert(!Ped::matchesFrame(*packet,stale));
    auto rebased=stale;rebased.origin.render_origin={-6000,13000,200};rebased.origin.origin_generation++;
    auto next=Ped::project(input,details,source,massPin,detailsPin,rebased);assert(next && Ped::matchesFrame(*next,rebased) && !Ped::matchesFrame(*packet,rebased));
    for (std::size_t i=0;i<packet->pieces.size();++i) assert(packet->pieces[i].tile_uv_m==next->pieces[i].tile_uv_m && packet->pieces[i].indices==next->pieces[i].indices);
    std::cout << "PASS exact OAR promenade 25 pieces / 16794 vertices / 28848 CCW triangles, exact seams, derived UV and frame/rebase checks\n";
}

struct PavementFixture
{
    std::array<std::string,Ped::PIECES> ids;
    std::array<Pav::PieceBinding,Ped::PIECES> pieces{};
    std::array<std::vector<Pav::Pair>,Ped::PIECES> uv;
    void read()
    {
        std::size_t total=0;
        for (std::size_t i=0;i<Ped::PIECES;++i)
        {
            auto& p=pieces[i];assert(std::cin>>ids[i]>>p.parent_vertex_count>>p.parent_triangle_count);
            assert(p.parent_vertex_count<=Pav::VERTICES-total);total+=p.parent_vertex_count;uv[i].resize(p.parent_vertex_count);
            for (auto& pair:uv[i]) for (auto& v:pair) assert(std::cin>>v);
            p.piece_id=ids[i];p.source_vertex_uv=uv[i];
        }
        assert(total==Pav::VERTICES);std::string extra;assert(!(std::cin>>extra));
    }
};
void checkActualPavement(const City& input,const Details::Source& details,const Ped::Source& source,const Pav::Binding& b,
    std::string_view massPin,std::string_view detailsPin,const Snapshot& frame)
{
    auto build=[&](const Pav::Binding& x,const Snapshot& f){return Pav::build(input,details,source,x,massPin,detailsPin,Pav::PROMENADE_SHA,Pav::MANIFEST_SHA,f);};
    const auto raw=Ped::project(input,details,source,massPin,detailsPin,frame);const auto packet=build(b,frame);
    assert(raw && packet && Pav::matchesFrame(*packet,frame) && !packet->runtimeReady());
    std::size_t nv=0,nt=0;
    for (std::size_t i=0;i<Ped::PIECES;++i)
    {
        const auto& a=raw->pieces[i];const auto& c=packet->geometry.pieces[i];const auto& p=packet->pieces[i];
        assert(a.id==c.id && a.kind==c.kind && a.destination_parent_instance_id==c.destination_parent_instance_id && a.routes==c.routes &&
            a.neighbours==c.neighbours && a.global_bounds==c.global_bounds && a.local_bounds==c.local_bounds && a.grid_shape==c.grid_shape &&
            a.positions==c.positions && a.tile_uv_m==c.tile_uv_m && a.indices==c.indices && p.piece_id==a.id);
        nv+=p.texture_uv.size();nt+=a.indices.size()/3;
        for (std::size_t n=0;n<p.texture_uv.size();++n)
            assert((p.texture_uv[n]==Pav::RenderUV{static_cast<float>(b.pieces[i].source_vertex_uv[n][0]),static_cast<float>(b.pieces[i].source_vertex_uv[n][1])}));
    }
    assert(nv==16794 && nt==28848);
    auto bad=b;bad.uv_anchor_xy_m[0]++;assert(!build(bad,frame));bad=b;bad.texture_repeat_m[0]=3;assert(!build(bad,frame));
    bad=b;bad.source_promenade_sha256=DIGEST;assert(!build(bad,frame));bad=b;bad.source_material_manifest_sha256=DIGEST;assert(!build(bad,frame));
    bad=b;bad.shared_edge_vertex_comparisons++;assert(!build(bad,frame));
    std::vector<Pav::PieceBinding> pieces(b.pieces.begin(),b.pieces.end());bad=b;bad.pieces=pieces;
    std::swap(pieces[0],pieces[1]);assert(!build(bad,frame));std::swap(pieces[0],pieces[1]);
    std::vector<Pav::Pair> uv(pieces.front().source_vertex_uv.begin(),pieces.front().source_vertex_uv.end());uv.front()[0]+=.01;pieces.front().source_vertex_uv=uv;assert(!build(bad,frame));
    auto rebased=frame;rebased.origin.frame_sequence++;rebased.origin.origin_generation++;rebased.origin.render_origin={-6000,13000,200};
    const auto next=build(b,rebased);assert(next && Pav::matchesFrame(*next,rebased) && !Pav::matchesFrame(*packet,rebased));
    for (std::size_t i=0;i<Ped::PIECES;++i) assert(packet->pieces[i].texture_uv==next->pieces[i].texture_uv && packet->geometry.pieces[i].indices==next->geometry.pieces[i].indices);
    namespace PM=ForMeWorldPavementMips;
    std::vector<std::uint8_t> rgb(3*PM::PIXELS,128),nrm(3*PM::PIXELS,128),rough(PM::PIXELS,80);
    for (std::size_t n=2;n<nrm.size();n+=3) nrm[n]=255;
    const PM::Input syntheticPixels{Pav::MATERIAL_ID,Pav::MANIFEST_SHA,PM::BASE_PNG_SHA,PM::NORMAL_PNG_SHA,PM::ROUGHNESS_PNG_SHA,
        PM::SIDE,PM::SIDE,rgb,nrm,rough};
    const auto mips=PM::build(syntheticPixels,Pav::MANIFEST_SHA);assert(mips && PM::matchesFrame(*mips,*packet,frame) &&
        !PM::matchesFrame(*mips,*packet,rebased) && PM::matchesFrame(*mips,*next,rebased));
    std::cout << "PASS exact pavement 25 IDs / 16794 UV / 28848 CCW tris / 25 seams / 182 samples, original geometry and rebase parity\n";
}
namespace Fac=ForMeWorldLicensedFacade;
struct FacadeFixture
{
    std::array<Fac::Primitive,Fac::PRIMITIVES> primitives{};
    std::array<std::vector<RenderPosition>,Fac::PRIMITIVES> positions,normals;
    std::array<std::vector<Fac::UV>,Fac::PRIMITIVES> uv;
    std::array<std::vector<std::uint16_t>,Fac::PRIMITIVES> indices;
    Fac::Geometry geometry()
    {
        return {Fac::ASSET,"CC0-1.0",Fac::MANIFEST_SHA,Fac::GLTF_SHA,Fac::BUFFER_SHA,primitives};
    }
    void wire(std::size_t i)
    {
        const auto m=Fac::MATERIAL_ORDER[i%3];primitives[i]={m,m==1?Fac::AlphaMode::Blend:Fac::AlphaMode::Opaque,true,positions[i],normals[i],uv[i],indices[i]};
    }
    void read(bool followed=false)
    {
        for (std::size_t i=0;i<Fac::PRIMITIVES;++i)
        {
            positions[i].resize(Fac::VCOUNTS[i]);normals[i].resize(Fac::VCOUNTS[i]);uv[i].resize(Fac::VCOUNTS[i]);indices[i].resize(3*Fac::TCOUNTS[i]);
            for (auto& v:positions[i]) for (auto& k:v) assert(std::cin>>k);
            for (auto& v:normals[i]) for (auto& k:v) assert(std::cin>>k);
            for (auto& v:uv[i]) for (auto& k:v) assert(std::cin>>k);
            for (auto& k:indices[i]) {unsigned n=0;assert(std::cin>>n && n<65536);k=static_cast<std::uint16_t>(n);}
            wire(i);
        }
        if (!followed) {std::string extra;assert(!(std::cin>>extra));}
    }
    void synthetic()
    {
        for (std::size_t i=0;i<Fac::PRIMITIVES;++i)
        {
            const auto& b=Fac::BOUNDS[i];
            const RenderPosition a{float(b[0]),float(b[2]),-float(b[1])},c{float(b[3]),float(b[2]),-float(b[1])},d{float(b[0]),float(b[5]),-float(b[4])};
            positions[i].resize(Fac::VCOUNTS[i],a);positions[i][1]=c;positions[i][2]=d;
            normals[i].resize(Fac::VCOUNTS[i],{0,1,0});uv[i].resize(Fac::VCOUNTS[i],{0,0});uv[i][1]={1,0};uv[i][2]={0,1};
            for (std::size_t k=0;k<Fac::TCOUNTS[i];++k) indices[i].insert(indices[i].end(),{0,1,2});
            wire(i);
        }
    }
};
void checkSyntheticFacade()
{
    FacadeFixture fixture;fixture.synthetic();const auto source=fixture.geometry();auto mesh=Fac::Detail::meshes(source,Fac::MANIFEST_SHA);assert(mesh);
    for (std::size_t i=0;i<Fac::PRIMITIVES;++i) assert((*mesh)[i].indices==fixture.indices[i] && (*mesh)[i].uv==fixture.uv[i]);
    fixture.primitives[0].material_index=0;assert(!Fac::Detail::meshes(source,Fac::MANIFEST_SHA));fixture.wire(0);
    fixture.uv[0][0][0]=-.01f;assert(!Fac::Detail::meshes(source,Fac::MANIFEST_SHA));fixture.uv[0][0][0]=0;
    fixture.indices[0][0]=65535;assert(!Fac::Detail::meshes(source,Fac::MANIFEST_SHA));fixture.indices[0][0]=0;
    assert(!Fac::Detail::meshes(source,DIGEST));
    std::cout << "PASS synthetic facade module bounds, primitive order and malformed source rejection\n";
}
void checkActualFacade(const City& input,const Details::Source& details,const Fac::Geometry& asset,const Fac::Binding& b,const Snapshot& frame)
{
    const Fac::ExpectedPins pins{Fac::MANIFEST_SHA,Fac::MASS_SHA,Fac::DETAILS_SHA,Fac::PROMENADE_SHA,Fac::STREET_SHA};
    const auto packet=Fac::project(asset,input,details,b,pins,frame);assert(packet && Fac::matchesFrame(*packet,frame) && !packet->runtimeReady());
    std::size_t nv=0,nt=0,fb=0;
    for (std::size_t i=0;i<Fac::PRIMITIVES;++i)
    {
        const auto& p=asset.primitives[i];const auto& m=packet->meshes[i];nv+=m.positions.size();nt+=m.indices.size()/3;
        assert(m.material_index==p.material_index && m.alpha==p.alpha && m.double_sided==p.double_sided &&
            std::equal(m.indices.begin(),m.indices.end(),p.indices.begin()) && std::equal(m.uv.begin(),m.uv.end(),p.uv.begin()));
        for (std::size_t j=0;j<m.positions.size();++j)
        {
            assert((m.positions[j]==RenderPosition{p.positions[j][0],-p.positions[j][2],p.positions[j][1]}));
            assert((m.normals[j]==RenderPosition{p.normals[j][0],-p.normals[j][2],p.normals[j][1]}));
        }
    }
    for (std::size_t i=0;i<Fac::BAYS;++i)
    {
        const auto& p=b.bays[i];const auto& q=packet->instances[i];
        assert(q.id==p.bay_id && q.global_origin==p.origin && q.global_bounds==p.world_bounds && q.parent_instance_id==p.parent_instance_id &&
            Fac::MODULE_IDS[q.module_index]==p.module_asset_id && std::equal(q.projected_fallback_ids.begin(),q.projected_fallback_ids.end(),p.projected_fallback_component_ids.begin()));
    }
    for (const auto& s:packet->sections) fb+=s.projected_fallback_ids.size();
    assert(nv==7432 && nt==9261 && fb==21 && packet->instances.size()==27);
    auto bad=b;bad.wall_plane_standoff_m=0;assert(!Fac::project(asset,input,details,bad,pins,frame));
    bad=b;bad.source_details_sha256=DIGEST;assert(!Fac::project(asset,input,details,bad,pins,frame));
    std::vector<Fac::Bay> bays(b.bays.begin(),b.bays.end());bad=b;bad.bays=bays;
    bays[0].origin[0]+=.001;assert(!Fac::project(asset,input,details,bad,pins,frame));bays[0]=b.bays[0];
    bays[0].projected_fallback_component_ids={};assert(!Fac::project(asset,input,details,bad,pins,frame));
    auto rebased=frame;rebased.origin.frame_sequence++;rebased.origin.origin_generation++;rebased.origin.render_origin={-6000,13000,200};
    const auto next=Fac::project(asset,input,details,b,pins,rebased);assert(next && Fac::matchesFrame(*next,rebased) && !Fac::matchesFrame(*packet,rebased));
    for (std::size_t i=0;i<Fac::PRIMITIVES;++i) assert(packet->meshes[i].positions==next->meshes[i].positions && packet->meshes[i].uv==next->meshes[i].uv);
    std::cout << "PASS exact facade two local modules / 7432v / 9261 tri / 27 bays / 21 fallback IDs, rebase\n";
}
namespace Ent=ForMeWorldLicensedEntrance;
struct EntranceFixture
{
    std::array<Ent::Primitive,Ent::PRIMITIVES> primitives{};
    std::array<std::vector<RenderPosition>,Ent::PRIMITIVES> positions,normals;
    std::array<std::vector<Ent::UV>,Ent::PRIMITIVES> uv;
    std::array<std::vector<std::uint16_t>,Ent::PRIMITIVES> indices;
    Ent::Geometry geometry()
    {
        return {Ent::ASSET,"CC0-1.0",Ent::MANIFEST_SHA,Ent::GLTF_SHA,Ent::BUFFER_SHA,Ent::SHARED_TEXTURE_MANIFEST,Fac::MANIFEST_SHA,primitives};
    }
    void wire(std::size_t i)
    {
        const auto m=Ent::MATERIAL_ORDER[i];primitives[i]={m,m==1?Ent::AlphaMode::Blend:Ent::AlphaMode::Opaque,true,positions[i],normals[i],uv[i],indices[i]};
    }
    void read(bool terminal=true)
    {
        for (std::size_t i=0;i<Ent::PRIMITIVES;++i)
        {
            positions[i].resize(Ent::VCOUNTS[i]);normals[i].resize(Ent::VCOUNTS[i]);uv[i].resize(Ent::VCOUNTS[i]);indices[i].resize(3*Ent::TCOUNTS[i]);
            for (auto& v:positions[i]) for (auto& k:v) assert(std::cin>>k);
            for (auto& v:normals[i]) for (auto& k:v) assert(std::cin>>k);
            for (auto& v:uv[i]) for (auto& k:v) assert(std::cin>>k);
            for (auto& k:indices[i]) {unsigned n=0;assert(std::cin>>n && n<65536);k=static_cast<std::uint16_t>(n);}
            wire(i);
        }
        if(terminal){std::string extra;assert(!(std::cin>>extra));}
    }
    void synthetic()
    {
        for (std::size_t i=0;i<Ent::PRIMITIVES;++i)
        {
            const auto& b=Ent::BOUNDS[i];
            const RenderPosition a{float(b[0]),float(b[2]),-float(b[1])},c{float(b[3]),float(b[2]),-float(b[1])},d{float(b[0]),float(b[5]),-float(b[4])};
            positions[i].resize(Ent::VCOUNTS[i],a);positions[i][1]=c;positions[i][2]=d;
            normals[i].resize(Ent::VCOUNTS[i],{0,1,0});uv[i].resize(Ent::VCOUNTS[i],{0,0});uv[i][1]={1+0x1p-23f,0};uv[i][2]={0,1};
            for (std::size_t k=0;k<Ent::TCOUNTS[i];++k) indices[i].insert(indices[i].end(),{0,1,2});
            wire(i);
        }
    }
};
void checkSyntheticEntrance()
{
    EntranceFixture f;f.synthetic();const auto asset=f.geometry();const auto m=Ent::Detail::meshes(asset,Ent::MANIFEST_SHA);assert(m);
    for (std::size_t i=0;i<Ent::PRIMITIVES;++i) assert((*m)[i].indices==f.indices[i] && (*m)[i].uv==f.uv[i]);
    f.uv[0][0][0]=1.01f;assert(!Ent::Detail::meshes(asset,Ent::MANIFEST_SHA));f.uv[0][0][0]=0;
    f.indices[0][0]=65535;assert(!Ent::Detail::meshes(asset,Ent::MANIFEST_SHA));f.indices[0][0]=0;
    auto bad=asset;bad.shared_texture_asset_path="wrong";assert(!Ent::Detail::meshes(bad,Ent::MANIFEST_SHA));
    const auto east=Ent::Detail::rotated(Ent::LOCAL[0],1),west=Ent::Detail::rotated(Ent::LOCAL[1],3);
    assert(east[0]==-Ent::LOCAL[0][4] && east[3]==-Ent::LOCAL[0][1] && east[1]==Ent::LOCAL[0][0] && east[4]==Ent::LOCAL[0][3]);
    assert(west[0]==Ent::LOCAL[1][1] && west[3]==Ent::LOCAL[1][4] && west[1]==-Ent::LOCAL[1][3] && west[4]==-Ent::LOCAL[1][0]);
    std::cout << "PASS synthetic entrance exact F32 bounds, UV epsilon, cardinal transforms and malformed source rejection\n";
}
void checkActualEntrance(const City& input,const Details::Source& details,const Fac::Geometry& facadeAsset,const Fac::Binding& facadeBinding,
    const Ent::Geometry& asset,const Ent::Binding& b,const Snapshot& frame)
{
    const Ent::ExpectedPins pins{Ent::MANIFEST_SHA,Ent::PRIOR_SHA,{Fac::MANIFEST_SHA,Fac::MASS_SHA,Fac::DETAILS_SHA,Fac::PROMENADE_SHA,Fac::STREET_SHA}};
    auto build=[&](const Ent::Binding& x,const Snapshot& f){return Ent::project(asset,input,details,facadeAsset,facadeBinding,x,pins,f);};
    const auto packet=build(b,frame);assert(packet && Ent::matchesFrame(*packet,frame) && !packet->runtimeReady());
    std::size_t nv=0,nt=0,fb=0;
    for (std::size_t i=0;i<Ent::PRIMITIVES;++i)
    {
        const auto& p=asset.primitives[i];const auto& m=packet->meshes[i];nv+=m.positions.size();nt+=m.indices.size()/3;
        assert(m.material_index==p.material_index && m.alpha==p.alpha && m.double_sided==p.double_sided &&
            std::equal(m.indices.begin(),m.indices.end(),p.indices.begin()) && std::equal(m.uv.begin(),m.uv.end(),p.uv.begin()));
        for (std::size_t j=0;j<m.positions.size();++j)
        {
            assert((m.positions[j]==RenderPosition{p.positions[j][0],-p.positions[j][2],p.positions[j][1]}));
            assert((m.normals[j]==RenderPosition{p.normals[j][0],-p.normals[j][2],p.normals[j][1]}));
        }
    }
    for (std::size_t i=0;i<Ent::INSTANCES;++i)
    {
        const auto& a=b.instances[i];const auto& q=packet->instances[i];fb+=q.projected_fallback_ids.size();
        assert(q.id==a.instance_id && q.global_origin==a.origin && q.global_bounds==a.world_bounds && q.parent_instance_id==a.parent_instance_id &&
            q.anchor_face==a.anchor_face && q.quarter_turns_ccw==a.quarter_turns_ccw && Ent::MODULE_IDS[q.module_index]==a.module_asset_id &&
            q.fallback_mass_asset_id==a.fallback_mass_asset_id && std::equal(q.projected_fallback_ids.begin(),q.projected_fallback_ids.end(),a.projected_fallback_component_ids.begin()));
    }
    assert(nv==6460 && nt==8934 && fb==5 && packet->instances.size()==6);
    auto bad=b;bad.source_prior_facade_binding_sha256=DIGEST;assert(!build(bad,frame));bad=b;bad.wall_plane_standoff_m=0;assert(!build(bad,frame));
    std::vector<Ent::Placement> placements(b.instances.begin(),b.instances.end());bad=b;bad.instances=placements;
    placements[0].quarter_turns_ccw=3;assert(!build(bad,frame));placements[0]=b.instances[0];
    placements[0].terrain_max+=.01;assert(!build(bad,frame));placements[0]=b.instances[0];
    placements[1].projected_fallback_component_ids={};assert(!build(bad,frame));
    auto badPrior=facadeBinding;badPrior.wall_plane_standoff_m=0;assert(!Ent::project(asset,input,details,facadeAsset,badPrior,b,pins,frame));
    auto rebased=frame;rebased.origin.frame_sequence++;rebased.origin.origin_generation++;rebased.origin.render_origin={-6000,13000,200};
    const auto next=build(b,rebased);assert(next && Ent::matchesFrame(*next,rebased) && !Ent::matchesFrame(*packet,rebased));
    for (std::size_t i=0;i<Ent::PRIMITIVES;++i) assert(packet->meshes[i].positions==next->meshes[i].positions && packet->meshes[i].uv==next->meshes[i].uv);
    std::cout << "PASS exact entrance two local modules / 6460v / 8934 tri / 6 cardinal placements / 5 fallback panels; earlier facade revalidated\n";
}
namespace Roof=ForMeWorldLicensedRoofline;
struct RoofFixture
{
    std::array<Roof::Primitive,3> primitives{};
    std::array<std::vector<RenderPosition>,3> positions,normals;
    std::array<std::vector<ForMeWorldLicensedLamp::UV>,3> uv;
    std::array<std::vector<std::uint16_t>,3> indices;
    Roof::Geometry geometry() {return {Roof::ASSET,"CC0-1.0",Roof::MANIFEST_SHA,Roof::GLTF_SHA,Roof::BUFFER_SHA,primitives};}
    void wire(std::size_t i) {primitives[i]={0,Roof::AlphaMode::Opaque,true,positions[i],normals[i],uv[i],indices[i]};}
    void read()
    {
        for (std::size_t i=0;i<3;++i)
        {
            positions[i].resize(Roof::VCOUNTS[i]);normals[i].resize(Roof::VCOUNTS[i]);uv[i].resize(Roof::VCOUNTS[i]);indices[i].resize(3*Roof::TCOUNTS[i]);
            for (auto& v:positions[i]) for (auto& k:v) assert(std::cin>>k);
            for (auto& v:normals[i]) for (auto& k:v) assert(std::cin>>k);
            for (auto& v:uv[i]) for (auto& k:v) assert(std::cin>>k);
            for (auto& k:indices[i]) {unsigned n=0;assert(std::cin>>n && n<65536);k=static_cast<std::uint16_t>(n);}
            wire(i);
        }
        std::string extra;assert(!(std::cin>>extra));
    }
    void synthetic()
    {
        for (std::size_t i=0;i<3;++i)
        {
            const auto& b=Roof::BOUNDS[i];
            const RenderPosition a{float(b[0]),float(b[2]),-float(b[1])},c{float(b[3]),float(b[2]),-float(b[1])},d{float(b[0]),float(b[5]),-float(b[4])};
            positions[i].resize(Roof::VCOUNTS[i],a);positions[i][1]=c;positions[i][2]=d;
            normals[i].resize(Roof::VCOUNTS[i],{0,1,0});uv[i].resize(Roof::VCOUNTS[i],{0,0});uv[i][1]={1+0x1p-19f,0};uv[i][2]={0,1};
            for (std::size_t k=0;k<Roof::TCOUNTS[i];++k) indices[i].insert(indices[i].end(),{0,1,2});
            wire(i);
        }
    }
};
void checkSyntheticRoof()
{
    RoofFixture f;f.synthetic();const auto asset=f.geometry();const auto m=Roof::Detail::meshes(asset,Roof::MANIFEST_SHA);assert(m);
    f.uv[0][0][0]=1.01f;assert(!Roof::Detail::meshes(asset,Roof::MANIFEST_SHA));f.uv[0][0][0]=0;
    f.indices[0][0]=65535;assert(!Roof::Detail::meshes(asset,Roof::MANIFEST_SHA));f.indices[0][0]=0;
    auto bad=asset;bad.buffer_sha256=DIGEST;assert(!Roof::Detail::meshes(bad,Roof::MANIFEST_SHA));
    std::cout << "PASS synthetic roofline exact local frame, UV epsilon and malformed source rejection\n";
}
void checkActualRoof(const City& input,const Details::Source& details,const Fac::Geometry& facadeAsset,const Fac::Binding& facadeBinding,
    const Ent::Geometry& entranceAsset,const Ent::Binding& entranceBinding,const Roof::Geometry& asset,const Roof::Binding& b,const Snapshot& frame)
{
    const Roof::ExpectedPins pins{Roof::MANIFEST_SHA,Roof::ENTRANCE_SHA,{Ent::MANIFEST_SHA,Ent::PRIOR_SHA,{Fac::MANIFEST_SHA,Fac::MASS_SHA,Fac::DETAILS_SHA,Fac::PROMENADE_SHA,Fac::STREET_SHA}}};
    auto build=[&](const Roof::Binding& x,const Snapshot& f){return Roof::project(asset,input,details,facadeAsset,facadeBinding,entranceAsset,entranceBinding,x,pins,f);};
    const auto packet=build(b,frame);assert(packet && Roof::matchesFrame(*packet,frame) && !packet->runtimeReady());
    std::size_t nv=0,nt=0;
    for (std::size_t i=0;i<3;++i)
    {
        const auto& p=asset.primitives[i];const auto& m=packet->meshes[i];nv+=m.positions.size();nt+=m.indices.size()/3;
        assert(m.material_index==0 && m.alpha==Roof::AlphaMode::Opaque && m.double_sided && std::equal(m.indices.begin(),m.indices.end(),p.indices.begin()) && std::equal(m.uv.begin(),m.uv.end(),p.uv.begin()));
        for (std::size_t j=0;j<m.positions.size();++j)
        {
            assert((m.positions[j]==RenderPosition{p.positions[j][0],-p.positions[j][2],p.positions[j][1]}));
            assert((m.normals[j]==RenderPosition{p.normals[j][0],-p.normals[j][2],p.normals[j][1]}));
        }
    }
    assert(nv==2265 && nt==1568 && packet->instances.size()==18);
    for(std::size_t i=0;i<18;++i)
    {
        const auto& a=b.instances[i];const auto& q=packet->instances[i];
        assert(q.id==a.instance_id && q.global_origin==a.origin && q.global_bounds==a.world_bounds && q.parent_instance_id==a.parent_instance_id &&
            Roof::MODULE_IDS[q.module_index]==a.module_asset_id && q.fallback_roof_crown_component_id==a.fallback_roof_crown_component_id);
        if(i%6) assert(packet->instances[i-1].global_bounds[3]==q.global_bounds[0]);
    }
    auto bad=b;bad.source_prior_entrance_binding_sha256=DIGEST;assert(!build(bad,frame));
    std::vector<Roof::Placement> placements(b.instances.begin(),b.instances.end());bad=b;bad.instances=placements;
    placements[0].preceding_bounds_seam=0;assert(!build(bad,frame));placements[0]=b.instances[0];
    placements[1].preceding_bounds_seam=std::nullopt;assert(!build(bad,frame));placements[1]=b.instances[1];
    placements[1].fallback_roof_crown_component_id="wrong";assert(!build(bad,frame));placements[1]=b.instances[1];
    placements[0].origin[2]+=.01;assert(!build(bad,frame));
    auto rebased=frame;rebased.origin.frame_sequence++;rebased.origin.origin_generation++;rebased.origin.render_origin={-6000,13000,200};
    const auto next=build(b,rebased);assert(next && Roof::matchesFrame(*next,rebased) && !Roof::matchesFrame(*packet,rebased));
    for(std::size_t i=0;i<3;++i) assert(packet->meshes[i].positions==next->meshes[i].positions && packet->meshes[i].uv==next->meshes[i].uv);
    std::cout << "PASS exact roofline 2265v/1568tri, 18 translations, 15 source bounding seams, 3 original crown IDs; facade and entrance revalidated\n";
}
namespace FM=ForMeWorldLicensedFacadeMaterial;
void checkSyntheticFacadeMaterial()
{
    FM::Input in{};in.source_manifest_sha256=Fac::MANIFEST_SHA;
    for (std::size_t i=0;i<7;++i) in.maps[i]={FM::PATHS[i],FM::DIGESTS[i],FM::SIDE,FM::SIDE,FM::COMPONENTS[i],{}};
    assert(!FM::Detail::valid(in,Fac::MANIFEST_SHA));
    assert(FM::MATERIALS[0].alpha==FM::AlphaMode::Opaque && FM::MATERIALS[1].alpha==FM::AlphaMode::Blend &&
        FM::MATERIALS[2].metallic_factor==0 && FM::MATERIALS[0].normal_index==FM::MATERIALS[1].normal_index &&
        FM::MATERIALS[0].rough_metal_index==FM::MATERIALS[1].rough_metal_index);
    for (const auto& m:FM::MATERIALS) assert(m.neutral_occlusion==255 && m.double_sided);
    std::cout << "PASS synthetic facade-material exact slots and malformed source shape\n";
}
namespace FMM=ForMeWorldLicensedFacadeMips;
void checkSyntheticFacadeMips()
{
    using FMM::Detail::Mode;
    std::array<double,256> linear{};for (std::size_t i=0;i<256;++i) linear[i]=FMM::Color::srgbLinear(static_cast<std::uint8_t>(i));
    const std::array<std::uint8_t,4> red{255,0,0,255},clear{0,255,0,0};
    auto a=FMM::Detail::decode(red.data(),Mode::Glass,linear),b=FMM::Detail::decode(clear.data(),Mode::Glass,linear);
    FMM::Detail::Sample mean{};for (std::size_t k=0;k<4;++k) mean[k]=(a[k]+b[k])/2;
    std::vector<std::uint8_t> out;FMM::Detail::emit(mean,Mode::Glass,out);assert((out==std::vector<std::uint8_t>{255,0,0,128}));
    out.clear();FMM::Detail::emit(b,Mode::Glass,out);assert((out==std::vector<std::uint8_t>{0,0,0,0}));
    out.clear();FMM::Detail::emit({.001,0,0,.001},Mode::Glass,out);assert((out==std::vector<std::uint8_t>{0,0,0,0}));
    out.clear();FMM::Detail::emit({0,0,0,0},Mode::Normal,out);assert((out==std::vector<std::uint8_t>{128,128,255}));
    out.clear();FMM::Detail::emit({0,0,-1,0},Mode::Normal,out);assert((out==std::vector<std::uint8_t>{128,128,0}));
    out.clear();FMM::Detail::emit({.5,.5,.5,1},Mode::Srgb,out);assert((out==std::vector<std::uint8_t>{188,188,188}));
    out.clear();FMM::Detail::emit({127.5,0,0,0},Mode::LinearRG,out);assert((out==std::vector<std::uint8_t>{128,0}));
    FM::Image malformed{2048,2048,3,{}};assert(!FMM::Detail::reduce(malformed,Mode::Normal));
    std::cout << "PASS facade mip numeric policy: premultiplied straight result, transparent zero, normal cancellation and linear byte mean\n";
}
// Independent direct original-pixel box oracle, no production reduction state
// or quantized intermediate. Long double limits summation-order differences.
std::array<long double,4> directFacadeMip(const FM::Image& base,std::size_t mode,std::size_t level,std::size_t x,std::size_t y)
{
    const auto block=std::size_t(1)<<level,c=base.components;
    std::array<long double,4> sum{};
    std::array<long double,256> linear{};
    for (std::size_t i=0;i<256;++i) {const auto v=i/255.L;linear[i]=v<=.04045L?v/12.92L:std::pow((v+.055L)/1.055L,2.4L);}
    for (std::size_t j=0;j<block;++j) for (std::size_t i=0;i<block;++i)
    {
        const auto* p=base.pixels.data()+c*((y*block+j)*base.width+x*block+i);
        if (mode==3) {sum[0]+=p[0];sum[1]+=p[1];continue;}
        if (mode==2)
        {
            std::array<long double,3> n{};long double len=0;
            for (std::size_t k=0;k<3;++k) {n[k]=2.L*p[k]/255-1;len+=n[k]*n[k];}
            len=std::sqrt(len);
            for (std::size_t k=0;k<3;++k) sum[k]+=len>1e-12L?n[k]/len:(k==2?1:0);
        }
        else
        {
            const long double alpha=mode==1?p[3]/255.L:1.L;
            for (std::size_t k=0;k<3;++k) sum[k]+=linear[p[k]]*alpha;
            sum[3]+=alpha;
        }
    }
    const long double count=block*block;
    for (auto& s:sum) s/=count;
    if (mode==3) return sum;
    if (mode==2)
    {
        const long double len=std::sqrt(sum[0]*sum[0]+sum[1]*sum[1]+sum[2]*sum[2]);
        for (std::size_t k=0;k<3;++k) sum[k]=255*((len>1e-12L?sum[k]/len:(k==2?1:0))+1)/2;
        return sum;
    }
    for (std::size_t k=0;k<3;++k)
    {
        const auto v=mode==1?(std::floor(sum[3]*255+.5L)>0?sum[k]/sum[3]:0):sum[k];
        sum[k]=255*(v<=.0031308L?12.92L*v:1.055L*std::pow(v,1/2.4L)-.055L);
    }
    sum[3]*=255;
    return sum;
}
#ifdef FORME_FACADE_NATIVE_SURROGATE
namespace FMN=ForMeWorldLicensedFacadeMaterialNative;
std::uint64_t nativeDigest(const std::uint8_t* p,std::size_t n)
{
    std::uint64_t h=14695981039346656037ull;
    for (std::size_t i=0;i<n;++i) {h^=p[i];h*=1099511628211ull;}
    return h;
}
namespace FMD=ForMeWorldLicensedFacadeDraw;
namespace FMU=ForMeWorldLicensedFacadeUploadPrep;
#ifdef FORME_FACADE_MIKK_REAL
namespace FMT=ForMeWorldLicensedFacadeTangents;
// Independent genuine Mikk callback directly from pinned original indexed
// glTF source, not the production expanded corner callback.
struct ReferenceMikk
{
    const Fac::Primitive& source;
    std::vector<std::array<float,4>> values;
    std::size_t written=0;
    explicit ReferenceMikk(const Fac::Primitive& p):source(p),values(p.indices.size()){}
    std::uint32_t GetNumFaces(){return static_cast<std::uint32_t>(source.indices.size()/3);}
    std::uint32_t GetNumVerticesOfFace(std::uint32_t face){assert(face<GetNumFaces());return 3;}
    mikk::float3 GetPosition(std::uint32_t face,std::uint32_t vertex)
    {const auto v=source.positions[source.indices[3*face+vertex]];return {v[0],-v[2],v[1]};}
    mikk::float3 GetNormal(std::uint32_t face,std::uint32_t vertex)
    {
        const auto n=source.normals[source.indices[3*face+vertex]];const float x=n[0],y=-n[2],z=n[1];
        const float recip=1.f/std::sqrt(x*x+y*y+z*z);return {x*recip,y*recip,z*recip};
    }
    mikk::float3 GetTexCoord(std::uint32_t face,std::uint32_t vertex)
    {const auto v=source.uv[source.indices[3*face+vertex]];return {v[0],v[1],1.f};}
    void SetTangentSpace(std::uint32_t face,std::uint32_t vertex,mikk::float3 t,bool orientation)
    {assert(face<GetNumFaces() && vertex<3);values[3*face+vertex]={t.x,t.y,t.z,orientation?1.f:-1.f};++written;}
};
#ifdef FORME_FACADE_GPU_SMOKE_SURROGATE
namespace FMG=ForMeWorldLicensedFacadeGpuSmoke;
void checkActualFacadeGpuSmoke(const FMT::Stage& stage,const Snapshot& frame)
{
    using Status=FMG::Status;
    FakeGL::reset();const auto initial=FakeGL::state;
    const auto run=[&](bool enabled=true){return FMG::run(stage,frame,enabled);};
    assert(run(false).status==Status::NotOptedIn && FakeGL::calls==0);
    auto stale=frame;stale.origin.frame_sequence++;stale.origin.origin_generation++;stale.origin.render_origin={-6000,13000,200};
    assert(FMG::run(stage,stale,true).status==Status::InvalidSource && FakeGL::calls==0);
    FakeGL::mainThread=false;assert(run().status==Status::InvalidContext && FakeGL::calls==0);FakeGL::mainThread=true;
    gGLManager.mIsDisabled=true;assert(run().status==Status::InvalidContext && FakeGL::calls==0);gGLManager.mIsDisabled=false;
    gGLManager.epoch=0;assert(run().status==Status::InvalidContext && FakeGL::calls==0);gGLManager.epoch=1;
    FakeGL::error=GL_INVALID_OPERATION;assert(run().status==Status::PreexistingError && FakeGL::error==GL_NO_ERROR && FakeGL::clean() && FakeGL::state==initial);
    FakeGL::context=false;assert(run().status==Status::InvalidContext && FakeGL::clean() && FakeGL::state==initial);
    for(auto fault:{FakeGL::Fault::PartialTextures,FakeGL::Fault::PartialBuffers,FakeGL::Fault::WrongFormat,FakeGL::Fault::WrongDimensions,
        FakeGL::Fault::WrongBufferSize,FakeGL::Fault::UploadError,FakeGL::Fault::ThrowBuffer})
    {
        FakeGL::reset();FakeGL::fault=fault;
        assert(run().status==Status::UploadFailed && FakeGL::clean() && FakeGL::state==initial && stage.matchesFrame(frame));
    }
    FakeGL::reset();FakeGL::fault=FakeGL::Fault::Restore;
    assert(run().status==Status::CleanupFailed && FakeGL::clean() && FakeGL::state!=initial && stage.matchesFrame(frame));
    for(auto fault:{FakeGL::Fault::RetireDuringTexture,FakeGL::Fault::ReplaceDuringTexture})
    {
        FakeGL::reset();FakeGL::fault=fault;
        const auto retired=run();
        assert(retired.status==Status::ContextRetired && retired.context_generation==1 && FakeGL::retiredAt!=0 && FakeGL::calls==FakeGL::retiredAt);
        assert(!FakeGL::clean() && FakeGL::textures.size()==7 && FakeGL::buffers.empty() && stage.matchesFrame(frame));
        // Mock reset models loss of old context bookkeeping, not verified GPU deletion.
    }
    FakeGL::reset();const auto result=run();
    assert(result.status==Status::Passed && result.context_generation==1 && result.texture_levels==84 && result.vertex_buffers==3 && result.index_buffers==3 &&
        result.texture_bytes==FMG::TEXTURE_BYTES && result.vertex_bytes==FMG::VERTEX_BYTES && result.index_bytes==FMG::INDEX_BYTES &&
        FakeGL::clean() && FakeGL::state==initial && stage.matchesFrame(frame));
    assert(FakeGL::textureUploads.size()==84 && FakeGL::bufferUploads.size()==6);
    const auto* upload=stage.source();assert(upload);
    const std::array<std::size_t,7> draws{1,2,0,1,0,1,0};
    const std::array<FMU::Channel,7> channels{FMU::Channel::BaseSrgb,FMU::Channel::BaseSrgb,FMU::Channel::BaseSrgb,
        FMU::Channel::NormalLinear,FMU::Channel::NormalLinear,FMU::Channel::NeutralRoughMetalRGB,FMU::Channel::NeutralRoughMetalRGB};
    const std::array<GLint,7> formats{GL_SRGB8,GL_SRGB8_ALPHA8,GL_SRGB8,GL_RGB8,GL_RGB8,GL_RGB8,GL_RGB8};
    for(std::size_t i=0;i<7;++i) for(std::size_t l=0;l<12;++l)
    {
        const auto* src=upload->image(draws[i],channels[i],l);const auto& t=FakeGL::textureUploads[12*i+l];LLImageDataLock lock(src);
        assert(t.level==static_cast<GLint>(l) && t.w==static_cast<GLint>(2048u>>l) && t.h==t.w && t.internal==formats[i] && t.external==(i==1?GL_RGBA:GL_RGB));
        assert(t.digest==nativeDigest(src->getData(),static_cast<std::size_t>(src->getDataSize())));
        assert(FakeGL::params.at({t.id,GL_TEXTURE_BASE_LEVEL})==0 && FakeGL::params.at({t.id,GL_TEXTURE_MAX_LEVEL})==11);
    }
    for(std::size_t i=0;i<3;++i)
    {
        const auto* c=upload->corners(i);const auto t=stage.tangents(i);std::vector<std::uint8_t> v;
        const auto append=[&](const void* ptr,std::size_t n){const auto* p=static_cast<const std::uint8_t*>(ptr);v.insert(v.end(),p,p+n);v.resize((v.size()+15)&~std::size_t(15),0);};
        append(c->positions.data(),c->positions.size()*sizeof(LLVector4a));append(c->normals.data(),c->normals.size()*sizeof(LLVector4a));
        append(c->uv.data(),c->uv.size()*sizeof(LLVector2));append(t.data(),t.size()*sizeof(LLVector4a));
        const auto& vb=FakeGL::bufferUploads[2*i];const auto& ib=FakeGL::bufferUploads[2*i+1];
        assert(vb.size==v.size() && vb.digest==nativeDigest(v.data(),v.size()));
        assert(ib.size==c->local_indices.size()*sizeof(U16) && ib.digest==nativeDigest(reinterpret_cast<const std::uint8_t*>(c->local_indices.data()),ib.size));
    }
    std::cout << "PASS test-only GL state mock genuine diagnostic API: 84 uploaded mip data digests / 6 buffer digests / 123837320 logical bytes; 7 injected upload failures + restore failure + dirty error/thread/context gates; all mock names deleted, raw state restored on success; retired/replaced generation refuses any subsequent GL calls (no claim old names were deleted)\n";
}
#endif
void checkActualFacadeTangents(FMU::Stage&& source,const Fac::Geometry& asset,const Snapshot& frame)
{
    const auto* p=source.corners(0)->positions.data();const auto* image=source.image(1,FMU::Channel::BaseSrgb,0);
    const auto allocations=LLImageRaw::allocations;
    auto stale=frame;stale.origin.frame_sequence++;stale.origin.origin_generation++;stale.origin.render_origin={-6000,13000,200};
    assert(!FMT::Stage::build(std::move(source),stale) && source.matchesFrame(frame));
    auto stage=FMT::Stage::build(std::move(source),frame);
    assert(stage && stage->matchesFrame(frame) && !stage->matchesFrame(stale) && stage->tangentReady() && !stage->runtimeReady() && !source.matchesFrame(frame));
    assert(stage->source()->corners(0)->positions.data()==p && stage->source()->image(1,FMU::Channel::BaseSrgb,0)==image && LLImageRaw::allocations==allocations);
    assert(stage->source()->instance()->id==FM::BAY && stage->source()->instance()->projected_fallback_ids==std::vector<std::string>{std::string(FM::FALLBACK)});
    std::size_t count=0,pos=0,neg=0;double maxLengthError=0,maxDot=0;
    for (std::size_t i=0;i<3;++i)
    {
        ReferenceMikk ref(asset.primitives[i]);mikk::Mikktspace ctx(ref);ctx.genTangSpace();
        const auto tangents=stage->tangents(i);const auto* c=stage->source()->corners(i);
        assert(tangents.size()==ref.values.size() && ref.written==tangents.size() && c->source_indices.size()==tangents.size());
        for (std::size_t j=0;j<tangents.size();++j)
        {
            for (S32 k=0;k<4;++k) assert(tangents[j][k]==ref.values[j][static_cast<std::size_t>(k)]);
            const auto& t=tangents[j];const auto& n=c->normals[j];
            maxLengthError=std::max(maxLengthError,std::abs(std::hypot(double(t[0]),double(t[1]),double(t[2]))-1));
            maxDot=std::max(maxDot,std::abs(double(t[0])*n[0]+double(t[1])*n[1]+double(t[2])*n[2]));
            assert(t[3]==1 || t[3]==-1);pos+=t[3]==1;neg+=t[3]==-1;
        }
        count+=tangents.size();
    }
    assert(count==FMT::TANGENTS && pos+neg==count && maxLengthError<=5e-4 && maxDot<=5e-4 && stage->tangents(3).empty());
    auto moved=std::move(*stage);assert(moved.matchesFrame(frame) && !stage->matchesFrame(frame) && !stage->tangentReady() && !stage->source() && stage->tangents(0).empty());
    std::cout << "PASS genuine pinned MikkTSpace callback / " << count << " corner tangents / " << neg << " negative and " << pos << " positive signs; max unit error " << maxLengthError << ", max orthogonality error " << maxDot << "; independent source callback exact, LL types test-only surrogate\n";
#ifdef FORME_FACADE_GPU_SMOKE_SURROGATE
    checkActualFacadeGpuSmoke(moved,frame);
#endif
}
#endif
void checkActualFacadeUploadPrep(FMD::Stage&& source,const Fac::Geometry& asset,const Snapshot& frame)
{
    std::array<std::array<std::uint64_t,12>,2> hashes{};
    for (std::size_t map=0;map<2;++map) for (std::size_t l=0;l<12;++l)
    {
        const auto* src=source.image(map==0?1:0,FMD::Channel::RoughMetalRG,l);assert(src && src->getComponents()==2);
        LLImageDataLock lock(src);const auto* p=src->getData();std::uint64_t h=14695981039346656037ull;
        for (std::size_t i=0;i<static_cast<std::size_t>(src->getDataSize())/2;++i)
            for (const auto b:{std::uint8_t(255),p[2*i],p[2*i+1]}) {h^=b;h*=1099511628211ull;}
        hashes[map][l]=h;
    }
    const auto* base=source.image(1,FMD::Channel::BaseSrgb,0);const auto* normal=source.image(2,FMD::Channel::NormalGL,0);
    auto stale=frame;stale.origin.frame_sequence++;stale.origin.origin_generation++;stale.origin.render_origin={-6000,13000,200};
    const auto allocations=LLImageRaw::allocations;
    assert(!FMU::Stage::build(std::move(source),stale) && source.matchesFrame(frame) && LLImageRaw::allocations==allocations);
    LLImageRaw::failAt=LLImageRaw::allocations+1;assert(!FMU::Stage::build(std::move(source),frame) && source.matchesFrame(frame) && LLImageRaw::liveBytes==FMD::Stage::MAX_NATIVE_IMAGE_BYTES);
    LLImageRaw::failAt=LLImageRaw::allocations+5;assert(!FMU::Stage::build(std::move(source),frame) && source.matchesFrame(frame) && LLImageRaw::liveBytes==FMD::Stage::MAX_NATIVE_IMAGE_BYTES);
    LLImageRaw::throwAt=LLImageRaw::allocations+3;assert(!FMU::Stage::build(std::move(source),frame) && source.matchesFrame(frame) && LLImageRaw::liveBytes==FMD::Stage::MAX_NATIVE_IMAGE_BYTES);
    const auto start=LLImageRaw::allocations;auto out=FMU::Stage::build(std::move(source),frame);
    assert(out && out->matchesFrame(frame) && !out->matchesFrame(stale) && !source.matchesFrame(frame) && !out->runtimeReady() && !out->tangentReady());
    assert(out->draws().size()==3 && out->instance()->id==FM::BAY && out->instance()->projected_fallback_ids==std::vector<std::string>{std::string(FM::FALLBACK)});
    assert(out->image(1,FMU::Channel::BaseSrgb,0)==base && out->image(2,FMU::Channel::NormalLinear,0)==normal && LLImageRaw::allocations-start==24);
    assert(out->encoding(0,FMU::Channel::BaseSrgb)==FMU::Encoding::SrgbRGB && out->encoding(2,FMU::Channel::BaseSrgb)==FMU::Encoding::SrgbRGBWithStraightLinearAlpha);
    assert(!out->encoding(3,FMU::Channel::BaseSrgb) && !out->encoding(0,static_cast<FMU::Channel>(99)));
    std::size_t corners=0,bytes=0;
    for (std::size_t m=0;m<3;++m)
    {
        const auto* c=out->corners(m);const auto& p=asset.primitives[m];assert(c && c->source_indices.size()==p.indices.size());corners+=c->source_indices.size();
        for (std::size_t j=0;j<c->source_indices.size();++j)
        {
            const auto idx=p.indices[j];assert(c->source_indices[j]==idx && c->local_indices[j]==j);
            const auto v=ForMeWorldLicensedLamp::Detail::toEnu(p.positions[idx]),n=ForMeWorldLicensedLamp::Detail::toEnu(p.normals[idx]);
            for (S32 k=0;k<3;++k) assert(c->positions[j][k]==v[k] && c->normals[j][k]==n[k]);
            assert(c->positions[j][3]==0.f && c->normals[j][3]==0.f && c->uv[j].mV[0]==p.uv[idx][0] && c->uv[j].mV[1]==p.uv[idx][1]);
        }
        for (std::size_t l=0;l<12;++l)
        {
            const auto* image=out->image(m,FMU::Channel::NeutralRoughMetalRGB,l);assert(image && image->getComponents()==3);
            LLImageDataLock lock(image);const auto n=static_cast<std::size_t>(image->getDataSize());const auto* p=image->getData();
            assert(nativeDigest(p,n)==hashes[m==0?1:0][l]);
            for (std::size_t j=0;j<n;j+=3) {assert(p[j]==255);if (m==0) assert(p[j+2]==0);}
            if(m<2) bytes+=n;
        }
    }
    for(std::size_t l=0;l<12;++l) assert(out->image(1,FMU::Channel::NeutralRoughMetalRGB,l)==out->image(2,FMU::Channel::NeutralRoughMetalRGB,l));
    assert(corners==FMU::CORNERS && bytes==FMU::REPACKED_IMAGE_BYTES && LLImageRaw::liveBytes==FMU::TOTAL_IMAGE_BYTES);
    assert(!out->corners(3) && !out->image(0,FMU::Channel::NeutralRoughMetalRGB,12) && !out->image(3,FMU::Channel::NeutralRoughMetalRGB,0));
    auto moved=std::move(*out);assert(moved.matchesFrame(frame) && !out->matchesFrame(frame) && out->draws().empty() && !out->corners(0) && !out->image(0,FMU::Channel::BaseSrgb,0));
    std::cout << "PASS test-only CPU upload prep 13869 triangle corners / 610236 B payload; 24 RGB rough/metal images / " << bytes << " B, neutral R, shared objects/glass; source intact on returned failures, no tangents/GL\n";
#ifdef FORME_FACADE_MIKK_REAL
    checkActualFacadeTangents(std::move(moved),asset,frame);
#endif
}
void checkActualFacadeDraw(FMN::Stage&& material,const City& input,const Details::Source& details,const Fac::Geometry& asset,const Fac::Binding& b,const Snapshot& frame)
{
    const Fac::ExpectedPins pins{Fac::MANIFEST_SHA,Fac::MASS_SHA,Fac::DETAILS_SHA,Fac::PROMENADE_SHA,Fac::STREET_SHA};
    auto geometry=FMD::Geo::Stage::build(asset,input,details,b,pins,frame);assert(geometry && geometry->matchesFrame(frame));
    const auto* image0=material.image(FMN::Map::ObjectsBaseSrgb,0);
    const auto* mesh0=geometry->meshes()[0].local_positions.data();
    const auto allocations=LLImageRaw::allocations;
    auto stale=frame;stale.origin.frame_sequence++;stale.origin.origin_generation++;stale.origin.render_origin={-6000,13000,200};
    assert(!FMD::Stage::build(std::move(*geometry),std::move(material),stale) && geometry->matchesFrame(frame) && material.matchesFrame(frame));
    auto stage=FMD::Stage::build(std::move(*geometry),std::move(material),frame);
    assert(stage && stage->matchesFrame(frame) && !stage->matchesFrame(stale) && !stage->runtimeReady() && !geometry->matchesFrame(frame) && !material.matchesFrame(frame));
    assert(stage->draws().size()==3 && stage->instance() && stage->instance()->id==FM::BAY && stage->instance()->parent_instance_id==FM::PARENT &&
        stage->instance()->projected_fallback_ids==std::vector<std::string>{std::string(FM::FALLBACK)});
    assert(stage->geometryPins()->manifest_sha256==Fac::MANIFEST_SHA && stage->materialPins()->manifest_sha256==Fac::MANIFEST_SHA);
    assert(stage->instance()->global_origin==b.bays[0].origin && stage->instance()->global_bounds==b.bays[0].world_bounds);
    const auto local=ForMeWorldCoordinates::toRenderLocal(b.bays[0].origin,frame.origin.render_origin);assert(local);
    for (std::size_t k=0;k<3;++k) assert(stage->instance()->render_origin[static_cast<S32>(k)]==(*local)[k]);
    assert(stage->instance()->render_origin[3]==0.f);
    assert(stage->mesh(0)->local_positions.data()==mesh0 && stage->image(1,FMD::Channel::BaseSrgb,0)==image0 && LLImageRaw::allocations==allocations);
    std::size_t vertices=0,indices=0,opaque=0,blend=0;
    for (std::size_t i=0;i<3;++i)
    {
        const auto& d=stage->draws()[i];const auto* mesh=stage->mesh(i);const auto* mp=stage->material(i);const auto& p=asset.primitives[i];
        assert(mesh && mp && d.primitive_index==i && d.material_index==p.material_index && d.vertex_count==p.positions.size() && d.index_count==p.indices.size());
        vertices+=d.vertex_count;indices+=d.index_count;opaque+=d.pass==FMD::Pass::Opaque;blend+=d.pass==FMD::Pass::Blend;
        assert(std::equal(mesh->indices.begin(),mesh->indices.end(),p.indices.begin()) && mp->double_sided && mp->neutral_occlusion==255);
        for (std::size_t j=0;j<p.positions.size();++j)
        {
            const auto v=Fac::Lamp::Detail::toEnu(p.positions[j]),n=Fac::Lamp::Detail::toEnu(p.normals[j]);
            for (std::size_t k=0;k<3;++k) {assert(mesh->local_positions[j][static_cast<S32>(k)]==v[k]);assert(mesh->local_normals[j][static_cast<S32>(k)]==n[k]);}
            assert(mesh->local_positions[j][3]==0.f && mesh->local_normals[j][3]==0.f && mesh->uv[j].mV[0]==p.uv[j][0] && mesh->uv[j].mV[1]==p.uv[j][1]);
        }
        for (std::size_t l=0;l<12;++l)
        {
            const auto* base=stage->image(i,FMD::Channel::BaseSrgb,l);const auto* normal=stage->image(i,FMD::Channel::NormalGL,l);const auto* rg=stage->image(i,FMD::Channel::RoughMetalRG,l);
            assert(base && normal && rg && base->getComponents()==(i==2?4:3) && normal->getComponents()==3 && rg->getComponents()==2);
        }
    }
    assert(vertices==3276 && indices==13869 && opaque==2 && blend==1);
    for (std::size_t l=0;l<12;++l)
    {
        assert(stage->image(1,FMD::Channel::NormalGL,l)==stage->image(2,FMD::Channel::NormalGL,l));
        assert(stage->image(1,FMD::Channel::RoughMetalRG,l)==stage->image(2,FMD::Channel::RoughMetalRG,l));
        assert(stage->image(1,FMD::Channel::BaseSrgb,l)!=stage->image(2,FMD::Channel::BaseSrgb,l));
    }
    assert(stage->mesh(3)==nullptr && stage->material(3)==nullptr && stage->image(3,FMD::Channel::BaseSrgb,0)==nullptr && stage->image(0,static_cast<FMD::Channel>(99),0)==nullptr && stage->image(0,FMD::Channel::BaseSrgb,12)==nullptr);
    auto moved=std::move(*stage);assert(moved.matchesFrame(frame) && !stage->matchesFrame(frame) && stage->draws().empty() && !stage->instance() && !stage->mesh(0) && !stage->material(0) && !stage->image(0,FMD::Channel::BaseSrgb,0));
    assert(moved.image(1,FMD::Channel::BaseSrgb,0)==image0 && LLImageRaw::allocations==allocations && LLImageRaw::liveBytes==FMN::Stage::MAX_NATIVE_BYTES);
    std::cout << "PASS test-only native draw preparation B01 3 meshes / 3276 local vertices / 13869 indices / 2 opaque + 1 BLEND; 84 images moved without copy, shared normal/RG, fallback retained\n";
    checkActualFacadeUploadPrep(std::move(moved),asset,frame);
}
void checkActualFacadeNative(FMM::Stage&& source,const Snapshot& frame,const City& input,const Details::Source& details,const Fac::Geometry& asset,const Fac::Binding& b)
{
    std::array<std::array<std::uint64_t,7>,FMM::LEVEL_COUNT> hashes{};
    for (std::size_t l=0;l<FMM::LEVEL_COUNT;++l) for (std::size_t i=0;i<7;++i)
    {
        const auto* img=i<3?source.base(i,l):i<5?source.normals(i-3,l):source.roughMetal(i-5,l);
        assert(img);hashes[l][i]=nativeDigest(img->pixels.data(),img->pixels.size());
    }
    auto stale=frame;stale.origin.frame_sequence++;stale.origin.origin_generation++;stale.origin.render_origin={-6000,13000,200};
    assert(!FMN::Stage::build(std::move(source),stale) && source.matchesFrame(frame) && LLImageRaw::allocations==0);
    LLImageRaw::failAt=LLImageRaw::allocations+1;assert(!FMN::Stage::build(std::move(source),frame) && source.matchesFrame(frame) && LLImageRaw::liveBytes==0);
    LLImageRaw::failAt=LLImageRaw::allocations+5;assert(!FMN::Stage::build(std::move(source),frame) && source.matchesFrame(frame) && LLImageRaw::liveBytes==0);
    LLImageRaw::throwAt=LLImageRaw::allocations+3;assert(!FMN::Stage::build(std::move(source),frame) && source.matchesFrame(frame) && LLImageRaw::liveBytes==0);
    auto stage=FMN::Stage::build(std::move(source),frame);
    assert(stage && stage->matchesFrame(frame) && !stage->matchesFrame(stale) && !stage->runtimeReady() && !source.source() && !source.matchesFrame(frame));
    assert(stage->levels()==12 && stage->bay()==FM::BAY && stage->parent()==FM::PARENT && stage->fallbacks()[0]==FM::FALLBACK && LLImageRaw::liveBytes==FMN::Stage::MAX_NATIVE_BYTES);
    assert(stage->image(static_cast<FMN::Map>(7),0)==nullptr && stage->image(FMN::Map::ObjectsBaseSrgb,12)==nullptr);
    std::size_t bytes=0;
    for (std::size_t l=0;l<12;++l) for (std::size_t i=0;i<7;++i)
    {
        const auto* image=stage->image(static_cast<FMN::Map>(i),l);assert(image && image->getComponents()==FMN::COMPONENTS[i]);
        LLImageDataLock lock(image);const auto n=static_cast<std::size_t>(image->getDataSize());bytes+=n;
        assert(nativeDigest(image->getData(),n)==hashes[l][i]);
    }
    assert(bytes==FMN::Stage::MAX_NATIVE_BYTES);
    auto moved=std::move(*stage);assert(moved.matchesFrame(frame) && !stage->matchesFrame(frame) && stage->levels()==0 && stage->image(FMN::Map::ObjectsBaseSrgb,0)==nullptr);
    std::cout << "PASS test-only LLImageRaw surrogate 84 exact byte digests / " << bytes << " bytes; stale & returned allocation failures preserve typed owner, successful transfer discards source\n";
    checkActualFacadeDraw(std::move(moved),input,details,asset,b,frame);
}
#endif
void checkActualFacadeMips(FM::Stage&& source,const Snapshot& frame,const City& input,const Details::Source& details,const Fac::Geometry& asset,const Fac::Binding& b)
{
    (void)input;(void)details;(void)asset;(void)b;
    const auto* original=source.base()[0].pixels.data();
    auto stale=frame;stale.origin.frame_sequence++;stale.origin.origin_generation++;stale.origin.render_origin={-6000,13000,200};
    assert(!FMM::Stage::build(std::move(source),stale) && source.matchesFrame(frame));
    auto stage=FMM::Stage::build(std::move(source),frame);
    assert(stage && stage->matchesFrame(frame) && !source.matchesFrame(frame) && !stage->matchesFrame(stale) && !stage->runtimeReady());
    assert(stage->base(0,0)->pixels.data()==original && stage->source()->bay()==FM::BAY && stage->source()->fallbacks()[0]==FM::FALLBACK);
    assert(stage->base(3,0)==nullptr && stage->normals(0,12)==nullptr && stage->roughMetal(2,0)==nullptr);
    std::size_t bytes=0,comparisons=0,ties=0;
    for (std::size_t m=0;m<7;++m)
    {
        auto get=[&](std::size_t l){return m<3?stage->base(m,l):m<5?stage->normals(m-3,l):stage->roughMetal(m-5,l);};
        const auto& base=*get(0);const auto mode=m<3?(m==1?1u:0u):m<5?2u:3u;
        for (std::size_t l=0;l<FMM::LEVEL_COUNT;++l)
        {
            const auto& q=*get(l);const auto side=FMM::SIDE>>l;
            assert(q.width==side && q.height==side && q.components==base.components && q.pixels.size()==side*side*q.components);
            bytes+=q.pixels.size();
            if (l==0) continue;
            const std::set<std::pair<std::size_t,std::size_t>> coords{{0,0},{side/2,side/2},{side-1,side-1}};
            for (const auto& [x,y]:coords)
            {
                const auto expected=directFacadeMip(base,mode,l,x,y);
                for (std::size_t k=0;k<q.components;++k)
                {
                    const auto v=std::clamp(expected[k],0.L,255.L);
                    const auto got=static_cast<int>(q.pixels[q.components*(y*side+x)+k]);
                    const auto rounded=static_cast<int>(std::floor(v+.5L));
                    if (got!=rounded) {assert(std::abs(got-rounded)==1 && std::abs(v-std::floor(v)-.5L)<1e-8L);++ties;}
                    ++comparisons;
                }
            }
            if (m==6) for (std::size_t i=1;i<q.pixels.size();i+=2) assert(q.pixels[i]==0);
        }
    }
    assert(bytes==FMM::MAX_OUTPUT_BYTES);
    auto moved=std::move(*stage);assert(moved.matchesFrame(frame) && !stage->matchesFrame(frame));
    std::cout << "PASS actual facade 12 levels / " << bytes << " bytes; " << comparisons << " direct numerical comparisons / " << ties << " half-byte tie differences\n";
#ifdef FORME_FACADE_NATIVE_SURROGATE
    checkActualFacadeNative(std::move(moved),frame,input,details,asset,b);
#endif
}
void checkActualFacadeMaterial(const City& input,const Details::Source& details,const Fac::Geometry& asset,const Fac::Binding& b,const Snapshot& frame,int argc,char** argv)
{
    assert(argc==8);
    const Fac::ExpectedPins pins{Fac::MANIFEST_SHA,Fac::MASS_SHA,Fac::DETAILS_SHA,Fac::PROMENADE_SHA,Fac::STREET_SHA};
    FM::Input source{};source.source_manifest_sha256=Fac::MANIFEST_SHA;
    std::array<std::vector<std::uint8_t>,7> bytes;
    std::size_t inputBytes=0;
    for (std::size_t i=0;i<7;++i)
    {
        bytes[i].resize(FM::PIXELS*FM::COMPONENTS[i]);inputBytes+=bytes[i].size();
        std::ifstream file(argv[i+1],std::ios::binary);assert(file.read(reinterpret_cast<char*>(bytes[i].data()),static_cast<std::streamsize>(bytes[i].size())));
        assert(file.peek()==std::char_traits<char>::eof());
        source.maps[i]={FM::PATHS[i],FM::DIGESTS[i],FM::SIDE,FM::SIDE,FM::COMPONENTS[i],bytes[i]};
    }
    assert(inputBytes==FM::INPUT_BYTES);
    const auto build=[&](const FM::Input& x,const Fac::Binding& y,const Snapshot& f){return FM::Stage::build(x,asset,input,details,y,pins,f);};
    auto bad=source;bad.maps[0].source_sha256=DIGEST;assert(!build(bad,b,frame));bad=source;bad.maps[1].components=3;assert(!build(bad,b,frame));
    bad=source;std::swap(bad.maps[2],bad.maps[0]);assert(!build(bad,b,frame));
    auto badBinding=b;badBinding.wall_plane_standoff_m=0;assert(!build(source,badBinding,frame));
    auto stage=build(source,b,frame);assert(stage && stage->matchesFrame(frame) && !stage->runtimeReady() && stage->bay()==FM::BAY && stage->parent()==FM::PARENT && stage->fallbacks()==std::vector<std::string>{std::string(FM::FALLBACK)});
    std::size_t outputBytes=0,partial=0,transparent=0;
    for (std::size_t i=0;i<3;++i) {assert(stage->base()[i].pixels==bytes[i]);outputBytes+=stage->base()[i].pixels.size();}
    for (std::size_t i=0;i<2;++i)
    {
        assert(stage->normals()[i].pixels==bytes[3+i]);outputBytes+=stage->normals()[i].pixels.size()+stage->roughMetal()[i].pixels.size();
        for (std::size_t j=0;j<FM::PIXELS;++j)
        {
            assert(stage->roughMetal()[i].pixels[2*j]==bytes[5+i][3*j+1]);
            assert(stage->roughMetal()[i].pixels[2*j+1]==(i==0?bytes[5+i][3*j+2]:0));
        }
    }
    for (std::size_t i=0;i<FM::PIXELS;++i) {const auto a=stage->base()[1].pixels[4*i+3];partial+=a>0 && a<255;transparent+=a==0;}
    assert(outputBytes==FM::OUTPUT_BYTES && partial==109035 && transparent==0);
    auto moved=std::move(*stage);assert(moved.matchesFrame(frame) && !stage->matchesFrame(frame));
    auto rebased=frame;rebased.origin.frame_sequence++;rebased.origin.origin_generation++;rebased.origin.render_origin={-6000,13000,200};
    assert(!moved.matchesFrame(rebased));
    std::cout << "PASS exact facade material source 7 maps / 83886080 owned bytes / 109035 partially transparent glass texels; one B01 bay and fallback retained\n";
    checkActualFacadeMips(std::move(moved),frame,input,details,asset,b);
}
#ifdef FORME_FACADE_SOURCE_BUNDLE
namespace FSB=ForMeWorldLicensedFacadeSource;
#ifdef FORME_FACADE_JSON_REAL
namespace FJ=ForMeWorldLicensedFacadeJson;
constexpr int json_args=2;
std::string jsonFile(const char* path){std::ifstream file(path,std::ios::binary);assert(file);return {std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};}
void checkActualFacadeJson(const FSB::Bundle& source,const Fac::Binding& independent,const Snapshot& frame,int argc,char** argv){
 auto mass_text=jsonFile(argv[argc-2]),details_text=jsonFile(argv[argc-1]);
 auto mass=FJ::City::decodeMass(mass_text,Fac::MASS_SHA);assert(mass);
 auto details=FJ::City::decodeDetails(details_text,*mass,Fac::DETAILS_SHA,frame);assert(details);
 mass_text[0]^=1;details_text[0]^=1;assert(!FJ::City::decodeMass(mass_text,Fac::MASS_SHA)&&!FJ::City::decodeDetails(details_text,*mass,Fac::DETAILS_SHA,frame));
 auto doc=FJ::decode(source,*mass,*details,frame);assert(doc&&doc->verifiedSourceSha256()==FSB::BINDING_SHA&&!doc->runtimeReady());
 auto moved=std::move(*doc);assert(!doc->verifiedSourceSha256()&&doc->view().bays.empty());
 const auto parsed=moved.view();assert(parsed.bays.size()==27&&parsed.sections.size()==3&&parsed.projected_fallback_component_count==21);
 const auto same=[](auto a,auto b){return a.size()==b.size()&&std::equal(a.begin(),a.end(),b.begin());};
 for (std::size_t i=0;i<27;++i){const auto& a=parsed.bays[i];const auto& b=independent.bays[i];assert(a.bay_id==b.bay_id&&a.parent_instance_id==b.parent_instance_id&&a.module_asset_id==b.module_asset_id&&a.anchor_face==b.anchor_face&&a.row==b.row&&a.column==b.column&&a.origin==b.origin&&a.quarter_turns_ccw==b.quarter_turns_ccw&&a.world_bounds==b.world_bounds&&same(a.projected_fallback_component_ids,b.projected_fallback_component_ids)&&a.expanded_building_clearance==b.expanded_building_clearance&&a.promenade_clearance==b.promenade_clearance&&a.street_furniture_clearance==b.street_furniture_clearance&&a.draft_exclusion_clearance==b.draft_exclusion_clearance);}
 for (std::size_t i=0;i<3;++i){const auto& a=parsed.sections[i];const auto& b=independent.sections[i];assert(a.parent_key==b.parent_key&&a.parent_instance_id==b.parent_instance_id&&a.fallback_mass_asset_id==b.fallback_mass_asset_id&&a.anchor_face==b.anchor_face&&same(a.replacement_bay_ids,b.replacement_bay_ids)&&same(a.projected_fallback_visual_component_ids,b.projected_fallback_visual_component_ids));}
 auto wrong=frame;wrong.identity.world_id="FORME-WORLD-OTHER";assert(!FJ::decode(source,*mass,*details,wrong));
 wrong=frame;wrong.origin.render_origin={1e20,1e20,1e20};assert(!FJ::decode(source,*mass,*details,wrong));
 const auto retained_mass=std::move(*mass);const auto retained_details=std::move(*details);
 assert(!FJ::decode(source,*mass,retained_details,frame)&&!FJ::decode(source,retained_mass,*details,frame));
 assert(Fac::project(source.geometry(),retained_mass.view(),retained_details.view(),moved.view(),FJ::PINS,frame));
 std::cout<<"PASS real strict Boost.JSON exact binding/parents / 27 bays 3 sections 21 fallbacks / typed numeric and ID parity / moved owners and bad frame or parent rejection\n";
}
#else
constexpr int json_args=0;
#endif

#ifdef FORME_FACADE_CODEC_SURROGATE
namespace FSD=ForMeWorldLicensedFacadeTextureDecode;
void checkActualFacadeTextureDecode(FSB::Bundle&& source,const City& mass,const Details::Source& details,const Fac::Binding& binding,const Snapshot& frame,int argc,char** argv)
{
    assert(argc==26+json_args);
    (void)mass;(void)details;(void)binding;(void)frame;(void)argv;
#if LL_ARM64
    assert(!FSD::Owner::supported() && !FSD::Owner::decode(std::move(source)) && source.verified() && FakeCodec::calls==0);
    std::cout << "PASS test-only ARM64 codec gate, original verified source retained, no decoder invocation\n";
#else
    assert(FSD::Owner::supported());
    for (std::size_t i=0;i<7;++i)
    {
        const auto m=source.encodedTexture(i);assert(m);FakeCodec::registerMap(i,m->bytes.data(),m->bytes.size(),argv[12+i]);
    }
    for (auto fault:{FakeCodec::Fault::AllocateNull,FakeCodec::Fault::AllocateThrow,FakeCodec::Fault::HeaderWrong,FakeCodec::Fault::HeaderError,
        FakeCodec::Fault::DecodeFalse,FakeCodec::Fault::DecodeTrueError,FakeCodec::Fault::RawShape})
    {
        FakeCodec::fault=fault;assert(!FSD::Owner::decode(std::move(source)) && source.verified() && source.encodedTexture(0));
    }
    FakeCodec::fault=FakeCodec::Fault::None;FakeCodec::calls=0;FakeCodec::error="stale test error";
    auto decoded=FSD::Owner::decode(std::move(source));assert(decoded && decoded->decoded() && !decoded->runtimeReady() && !source.verified() && FakeCodec::calls==21);
    const auto in=decoded->input();assert(in && decoded->source()->verified() && decoded->source()->bindingBytes());
    std::size_t total=0;std::array<std::uint64_t,7> hashes{};
    for (std::size_t i=0;i<7;++i)
    {
        const auto& m=in->maps[i];total+=m.pixels.size();
        const std::array<FSB::Integrity::DeclaredFile,1> expected{{{m.source_path,argv[19+i]}}};
        const std::array<FSB::Integrity::SuppliedFile,1> supplied{{{m.source_path,std::as_bytes(m.pixels)}}};
        assert(FSB::Integrity::contentsMatch(expected,supplied)); // independent top-down Pillow digest of genuine pinned source
        if(i<5) hashes[i]=FakeCodec::digest(m.pixels.data(),m.pixels.size());
        else
        {
            std::uint64_t h=14695981039346656037ull;
            for(std::size_t j=0;j<FSD::Material::PIXELS;++j) for(auto v:{m.pixels[3*j+1],i==6?std::uint8_t(0):m.pixels[3*j+2]}) {h^=v;h*=1099511628211ull;}
            hashes[i]=h;
        }
    }
    assert(total==FSD::Owner::DECODED_BYTES);
    auto moved=std::move(*decoded);assert(moved.decoded() && !decoded->decoded() && !decoded->source() && !decoded->input());
    const Fac::ExpectedPins pins{Fac::MANIFEST_SHA,Fac::MASS_SHA,Fac::DETAILS_SHA,Fac::PROMENADE_SHA,Fac::STREET_SHA};
    auto bad=binding;bad.wall_plane_standoff_m=0;assert(!moved.consumeRowsToMaterial(mass,details,bad,pins,frame) && moved.decoded());
#ifdef FORME_FACADE_JSON_REAL
    const auto verified_mass=FJ::City::decodeMass(jsonFile(argv[argc-2]),Fac::MASS_SHA);assert(verified_mass);
    const auto verified_details=FJ::City::decodeDetails(jsonFile(argv[argc-1]),*verified_mass,Fac::DETAILS_SHA,frame);assert(verified_details);
    auto wrong_frame=frame;wrong_frame.identity.world_id="FORME-WORLD-OTHER";
    assert(!moved.consumeVerifiedRowsToMaterial(*verified_mass,*verified_details,wrong_frame)&&moved.decoded());
    const auto stage=moved.consumeVerifiedRowsToMaterial(*verified_mass,*verified_details,frame);
#else
    const auto stage=moved.consumeRowsToMaterial(mass,details,binding,pins,frame);
#endif
    assert(stage && stage->matchesFrame(frame) && !moved.decoded() && !moved.input() && moved.source()->verified() && moved.source()->bindingBytes());
    for (std::size_t i=0;i<3;++i) assert(FakeCodec::digest(stage->base()[i].pixels.data(),stage->base()[i].pixels.size())==hashes[i]);
    for (std::size_t i=0;i<2;++i)
    {
        assert(FakeCodec::digest(stage->normals()[i].pixels.data(),stage->normals()[i].pixels.size())==hashes[3+i]);
        assert(FakeCodec::digest(stage->roughMetal()[i].pixels.data(),stage->roughMetal()[i].pixels.size())==hashes[5+i]);
    }
#ifdef FORME_FACADE_JSON_REAL
    assert(!moved.consumeVerifiedRowsToMaterial(*verified_mass,*verified_details,frame));
#else
    assert(!moved.consumeRowsToMaterial(mass,details,binding,pins,frame));
#endif
    std::cout << "PASS native codec API test-only surrogate / 7 genuine Pillow-decoded originals / 92274688 top-down source bytes (whole-map SHA parity) / 7 injected failure cases retain encoded owner; successful material stage consumes rows only\n";
#endif
}
#endif
void checkActualFacadeSourceBundle(const City& input,const Details::Source& details,const Fac::Geometry& independent,const Fac::Binding& b,const Snapshot& frame,int argc,char** argv)
{
#ifdef FORME_FACADE_CODEC_SURROGATE
    assert(argc==26+json_args);
#else
    assert(argc==12+json_args);
#endif
    using File=FSB::Integrity::SuppliedFile;
    std::array<std::vector<std::byte>,11> bytes;
    std::array<File,11> supplied{};
    for (std::size_t i=0;i<bytes.size();++i)
    {
        bytes[i].resize(FSB::FILES[i].size);
        std::ifstream file(argv[i+1],std::ios::binary);assert(file.read(reinterpret_cast<char*>(bytes[i].data()),static_cast<std::streamsize>(bytes[i].size())));
        assert(file.peek()==std::char_traits<char>::eof());supplied[i]={FSB::FILES[i].path,bytes[i]};
    }
    auto bad=supplied;bad[0].name="../asset.manifest.json";assert(!FSB::Bundle::decode(bad));
    bad=supplied;bad[1]=bad[0];assert(!FSB::Bundle::decode(bad));
    assert(!FSB::Bundle::decode(std::span<const File>(supplied).first(10)));
    bad=supplied;bad[2].bytes=bad[2].bytes.first(bad[2].bytes.size()-1);assert(!FSB::Bundle::decode(bad));
    for (std::size_t i=0;i<bytes.size();++i)
    {
        bytes[i][bytes[i].size()/2]^=std::byte{1};assert(!FSB::Bundle::decode(supplied));bytes[i][bytes[i].size()/2]^=std::byte{1};
    }
    std::reverse(supplied.begin(),supplied.end());auto bundle=FSB::Bundle::decode(supplied);
    assert(bundle && bundle->verified() && !bundle->runtimeReady() && bundle->bindingBytes());
    assert(std::equal(bundle->bindingBytes()->bytes.begin(),bundle->bindingBytes()->bytes.end(),bytes[3].begin()));
    for (std::size_t i=0;i<7;++i)
    {
        const auto texture=bundle->encodedTexture(i);assert(texture && texture->name==FSB::FILES[4+i].path && texture->bytes.size()==bytes[4+i].size());
        assert(texture->bytes.data()!=bytes[4+i].data() && std::equal(texture->bytes.begin(),texture->bytes.end(),bytes[4+i].begin()));
    }
    const auto asset=bundle->geometry();assert(asset.primitives.size()==6 && !bundle->encodedTexture(7));
    std::size_t vertices=0,triangles=0,scalars=0;
    const auto equalBits=[&](float a,float b){assert(std::bit_cast<std::uint32_t>(a)==std::bit_cast<std::uint32_t>(b));++scalars;};
    for (std::size_t i=0;i<6;++i)
    {
        const auto& a=asset.primitives[i];const auto& p=independent.primitives[i];
        assert(a.material_index==p.material_index && a.alpha==p.alpha && a.double_sided==p.double_sided && a.positions.size()==p.positions.size());
        assert(std::equal(a.indices.begin(),a.indices.end(),p.indices.begin(),p.indices.end()));
        vertices+=a.positions.size();triangles+=a.indices.size()/3;
        for (std::size_t j=0;j<a.positions.size();++j)
        {
            for (std::size_t k=0;k<3;++k) {equalBits(a.positions[j][k],p.positions[j][k]);equalBits(a.normals[j][k],p.normals[j][k]);}
            for (std::size_t k=0;k<2;++k) equalBits(a.uv[j][k],p.uv[j][k]);
        }
    }
    assert(vertices==7432 && triangles==9261 && scalars==59456);
    const auto before=bundle->encodedTexture(0)->bytes.front();bytes[4].front()^=std::byte{1};assert(bundle->encodedTexture(0)->bytes.front()==before);
    bytes[2].front()^=std::byte{1};bytes[3].front()^=std::byte{1};assert(bundle->bindingBytes()->bytes.front()!=bytes[3].front());
    auto moved=std::move(*bundle);assert(moved.verified() && !bundle->verified() && bundle->geometry().primitives.empty() && !bundle->bindingBytes() && !bundle->encodedTexture(0));
    const Fac::ExpectedPins pins{Fac::MANIFEST_SHA,Fac::MASS_SHA,Fac::DETAILS_SHA,Fac::PROMENADE_SHA,Fac::STREET_SHA};
    const auto projected=Fac::project(moved.geometry(),input,details,b,pins,frame); // independently supplied typed binding, not owner raw-JSON proof
    const auto reference=Fac::project(independent,input,details,b,pins,frame);assert(projected && reference && Fac::matchesFrame(*projected,frame));
    for (std::size_t i=0;i<6;++i) assert(projected->meshes[i].positions==reference->meshes[i].positions && projected->meshes[i].normals==reference->meshes[i].normals && projected->meshes[i].uv==reference->meshes[i].uv && projected->meshes[i].indices==reference->meshes[i].indices);
    for (std::size_t i=0;i<27;++i) assert(projected->instances[i].id==reference->instances[i].id && projected->instances[i].projected_fallback_ids==reference->instances[i].projected_fallback_ids);
    std::cout << "PASS fixed source bundle exact 11 file SHA pins / 21227484 bytes / 7432v 9261tri / 59456 bit-exact scalars, all file mutation negatives, owning encoded maps and binding bytes; typed facade projection unchanged\n";
#ifdef FORME_FACADE_JSON_REAL
    checkActualFacadeJson(moved,b,frame,argc,argv);
#endif
#ifdef FORME_FACADE_CODEC_SURROGATE
    checkActualFacadeTextureDecode(std::move(moved),input,details,b,frame,argc,argv);
#endif
}
#endif
int main(int argc,char** argv)
{
    (void)argc;(void)argv;
    Controller controller;auto idx=grid();auto owner=controller.attach("test",idx.identity(),idx);assert(owner);
    Inputs request{{3400,4400,200},{0,0},0,0,0,1,{}};
    assert(controller.update(*owner,1,request));auto frame=controller.snapshot();assert(frame);
    checkSyntheticPedestrian(*frame);
    checkSyntheticFacade();
    checkSyntheticFacadeMaterial();
    checkSyntheticFacadeMips();
    checkSyntheticEntrance();
    checkSyntheticRoof();
    std::array<Building,2> buildings{{building("B01","FORME-BUILDING-CENTRAL-B01-BLOCKOUT",
        "FORME-BUILDING-CENTRAL-B01-BLOCKOUT@T0403:B01",{3300,4400,3320,4420}),
        building("B02","FORME-BUILDING-CENTRAL-B02-BLOCKOUT","FORME-BUILDING-CENTRAL-B02-BLOCKOUT@T0403:B02",{3330,4400,3350,4420})}};
    auto input=city(buildings);check(input,*frame);checkDetails(input,*frame);checkSyntheticMaterials(input,*frame);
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

material_tokens = []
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
        if args.facade_dir:
            fa=args.facade_dir
            fm=(fa/'asset.manifest.json').read_bytes();fg=(fa/'urban_facade_subset.gltf').read_bytes();fb=(fa/'urban_facade_subset.bin').read_bytes();fq=args.facade_binding.read_bytes()
            assert hashlib.sha256(fm).hexdigest()=='da6321e914674419df9f30c5fc0966e81b92acc3b808a1e94ef6f4e28bb4b8f8'
            assert hashlib.sha256(fg).hexdigest()=='24a8d680747b74015bb512f2e90a9f104f219dded31e4222cb07a3b922f5c238'
            assert hashlib.sha256(fb).hexdigest()=='d0a145e0ebd767104905d4b553110a4da195267c87ae76f9d84a942b26641f4d'
            assert hashlib.sha256(fq).hexdigest()=='872755c8f16cef57ace35009a5ecaf5c0521c178885e80fe772580c328cf4b05'
            manifest=json.loads(fm);model=json.loads(fg);bind=json.loads(fq)
            assert manifest['asset_id']=='FORME-FACADE-POLYHAVEN-URBAN-SUBSET-01' and manifest['license']=='CC0-1.0'
            assert model['buffers']==[{'byteLength':len(fb),'uri':'urban_facade_subset.bin'}] and len(model['meshes'])==2
            def facade_accessor(index,ctype,typename,fmt,count):
                ac=model['accessors'][index];view=model['bufferViews'][ac['bufferView']]
                assert ac['componentType']==ctype and ac['type']==typename and ac['count']==count and not ac.get('sparse') and not ac.get('normalized')
                assert view['buffer']==0 and 'byteStride' not in view
                start=view.get('byteOffset',0)+ac.get('byteOffset',0);size=struct.calcsize('<'+fmt)*count
                assert start>=view.get('byteOffset',0) and start+size<=view.get('byteOffset',0)+view['byteLength']<=len(fb)
                for row in struct.iter_unpack('<'+fmt,fb[start:start+size]): material_tokens.extend(map(repr,row))
            vcounts=(2036,1212,28,1676,2424,56);tcounts=(3776,833,14,2944,1666,28)
            for i,mesh in enumerate(model['meshes']):
                assert mesh['name']==manifest['modules'][i]['asset_id'] and len(mesh['primitives'])==3
                for j,prim in enumerate(mesh['primitives']):
                    n=3*i+j;mi=(2,0,1)[j];assert prim['material']==mi and prim.get('mode',4)==4
                    mat=model['materials'][mi];assert mat['doubleSided'] and mat.get('alphaMode','OPAQUE')==('BLEND' if mi==1 else 'OPAQUE')
                    for name,typename,fmt in (('POSITION','VEC3','3f'),('NORMAL','VEC3','3f'),('TEXCOORD_0','VEC2','2f')):
                        facade_accessor(prim['attributes'][name],5126,typename,fmt,vcounts[n])
                    facade_accessor(prim['indices'],5123,'SCALAR','H',3*tcounts[n])
            assignments.append('FacadeFixture facadeFixture;facadeFixture.read('+('true' if args.entrance_dir else 'false')+');Fac::Binding actualFac{};')
            for name in ('schema_version','classification','world_id','tile_id','coordinate_system','source_asset_manifest_path','source_scope','source_asset_manifest_sha256','source_mass_sha256','source_details_sha256','source_promenades_sha256','source_street_sha256','source_inventory_sha256','terrain_sha256','scale','wall_plane_standoff_m','bay_width_m','bay_height_m','section_count','bay_count','expanded_vertex_count','expanded_triangle_count','projected_fallback_component_count'):
                assignments.append(f'actualFac.{name}={cpp(bind[name])};')
            assignments.append('actualFac.source_to_local_enu_transform_row_major={'+cpp(bind['source_to_local_enu_transform_row_major'])+'};')
            assignments.append('std::array<Fac::Section,3> facSections{};std::array<std::vector<std::string_view>,3> sectionBays,sectionFallbacks;')
            for n,s in enumerate(bind['sections']):
                for name in ('parent_key','parent_instance_id','fallback_mass_asset_id','anchor_face'):
                    assignments.append(f'facSections[{n}].{name}={cpp(s[name])};')
                assignments.append(f'sectionBays[{n}]={cpp(s["replacement_bay_ids"])};sectionFallbacks[{n}]={cpp(s["projected_fallback_visual_component_ids"])};')
                assignments.append(f'facSections[{n}].replacement_bay_ids=sectionBays[{n}];facSections[{n}].projected_fallback_visual_component_ids=sectionFallbacks[{n}];')
            assignments.append('std::array<Fac::Bay,27> facBays{};std::array<std::vector<std::string_view>,27> bayFallbacks;')
            for n,q in enumerate(bind['bays']):
                for name in ('bay_id','parent_instance_id','module_asset_id','anchor_face','row','column','quarter_turns_ccw'):
                    assignments.append(f'facBays[{n}].{name}={cpp(q[name])};')
                for name,field in (('origin','origin_m'),('world_bounds','world_bounds_m'),('expanded_building_clearance','expanded_building_clearance_m'),('promenade_clearance','promenade_clearance_m'),('street_furniture_clearance','street_furniture_clearance_m'),('draft_exclusion_clearance','draft_exclusion_clearance_m')):
                    assignments.append(f'facBays[{n}].{name}={cpp(q[field])};')
                assignments.append(f'bayFallbacks[{n}]={cpp(q["projected_fallback_component_ids"])};facBays[{n}].projected_fallback_component_ids=bayFallbacks[{n}];')
            assignments.append('actualFac.sections=facSections;actualFac.bays=facBays;')
            assignments.append('checkActualFacade(generated,actualDetails,facadeFixture.geometry(),actualFac,*frame);')
            if args.facade_source_bundle: assignments.append('checkActualFacadeSourceBundle(generated,actualDetails,facadeFixture.geometry(),actualFac,*frame,argc,argv);')
            if args.facade_materials: assignments.append('checkActualFacadeMaterial(generated,actualDetails,facadeFixture.geometry(),actualFac,*frame,argc,argv);')
            if args.entrance_dir:
                ea=args.entrance_dir
                em=(ea/'asset.manifest.json').read_bytes();eg=(ea/'urban_entrances.gltf').read_bytes();eb=(ea/'urban_entrances.bin').read_bytes();eq=args.entrance_binding.read_bytes()
                assert hashlib.sha256(em).hexdigest()=='c041f13ee11aea88bc5bf4d83c4f2f1591820975bca3eb67e187a641e41767a9'
                assert hashlib.sha256(eg).hexdigest()=='1a00d188e73416138fbce4e98875b84ce583a25b27737eeaca6088ad8b094ab3'
                assert hashlib.sha256(eb).hexdigest()=='fc763acdbd6272e0bc5e2da8f6ca2f2e9a9c9e11fc7831b8ed706978c47c1efb'
                assert hashlib.sha256(eq).hexdigest()=='f250f3cec58353d3b4540d506dd7c40f11a38461161e2f7d9af49af16c056cc4'
                # Reuse the exact accessor bridge; it closes over model/fb, now the second pinned file only.
                manifest=json.loads(em);model=json.loads(eg);fb=eb;entrance=json.loads(eq)
                assert manifest['asset_id']=='FORME-ENTRANCE-POLYHAVEN-URBAN-SUBSET-01' and manifest['license']=='CC0-1.0'
                assert manifest['shared_texture_asset_path']=='../urban_facade_subset/asset.manifest.json' and manifest['shared_texture_asset_manifest_sha256']==hashlib.sha256(fm).hexdigest()
                assert model['buffers']==[{'byteLength':len(fb),'uri':'urban_entrances.bin'}] and len(model['meshes'])==2
                vcounts=(1778,1758,16,1904,1004);tcounts=(3264,1352,8,3520,790);n=0
                for i,mesh in enumerate(model['meshes']):
                    assert mesh['name']==manifest['modules'][i]['asset_id'] and len(mesh['primitives'])==(3 if i==0 else 2)
                    for j,prim in enumerate(mesh['primitives']):
                        mi=(2,0,1)[j];assert prim['material']==mi and prim.get('mode',4)==4
                        mat=model['materials'][mi];assert mat['doubleSided'] and mat.get('alphaMode','OPAQUE')==('BLEND' if mi==1 else 'OPAQUE')
                        for name,typename,fmt in (('POSITION','VEC3','3f'),('NORMAL','VEC3','3f'),('TEXCOORD_0','VEC2','2f')):
                            facade_accessor(prim['attributes'][name],5126,typename,fmt,vcounts[n])
                        facade_accessor(prim['indices'],5123,'SCALAR','H',3*tcounts[n]);n+=1
                assert n==5
                assignments.append('EntranceFixture entranceFixture;entranceFixture.read('+('false' if args.roofline_dir else 'true')+');Ent::Binding actualEnt{};')
                for name in ('schema_version','classification','world_id','tile_id','coordinate_system','source_asset_manifest_path','source_prior_facade_binding_path','source_scope','source_asset_manifest_sha256','source_prior_facade_binding_sha256','source_mass_sha256','source_details_sha256','source_promenades_sha256','source_street_sha256','terrain_sha256','scale','wall_plane_standoff_m','instance_count','expanded_vertex_count','expanded_triangle_count'):
                    assignments.append(f'actualEnt.{name}={cpp(entrance[name])};')
                assignments.append('std::array<Ent::Placement,6> entPlacements{};std::array<std::vector<std::string_view>,6> entFallbacks;')
                for n,q in enumerate(entrance['instances']):
                    for name in ('instance_id','parent_instance_id','fallback_mass_asset_id','module_asset_id','anchor_face','quarter_turns_ccw','terrain_grid_intersections'):
                        assignments.append(f'entPlacements[{n}].{name}={cpp(q[name])};')
                    for name,field in (('origin','origin_m'),('world_bounds','world_bounds_m'),('terrain_min','terrain_min_m'),('terrain_max','terrain_max_m'),('expanded_building_clearance','expanded_building_clearance_m'),('promenade_clearance','promenade_clearance_m'),('street_furniture_clearance','street_furniture_clearance_m'),('draft_exclusion_clearance','draft_exclusion_clearance_m')):
                        assignments.append(f'entPlacements[{n}].{name}={cpp(q[field])};')
                    assignments.append(f'entFallbacks[{n}]={cpp(q["projected_fallback_component_ids"])};entPlacements[{n}].projected_fallback_component_ids=entFallbacks[{n}];')
                assignments.append('actualEnt.instances=entPlacements;')
                assignments.append('checkActualEntrance(generated,actualDetails,facadeFixture.geometry(),actualFac,entranceFixture.geometry(),actualEnt,*frame);')
                if args.roofline_dir:
                    ra=args.roofline_dir
                    rm=(ra/'asset.manifest.json').read_bytes();rg=(ra/'urban_roofline.gltf').read_bytes();rb=(ra/'urban_roofline.bin').read_bytes();rq=args.roofline_binding.read_bytes()
                    assert hashlib.sha256(rm).hexdigest()=='abf90fb9bfb143d636681f419a52e4dbae36c1f4d2d43a0c87c64e79d357fd4d'
                    assert hashlib.sha256(rg).hexdigest()=='44a987f3713b7abf41f132e5549e9f349c5d4a3645f64a44cfb7c374b8a636ce'
                    assert hashlib.sha256(rb).hexdigest()=='c274ce03c008e3496227f74b9785cb61620751f040ac1cdc12b837ef275b1506'
                    assert hashlib.sha256(rq).hexdigest()=='8def8cf1ae09eba6d611078624b33549fad94292a809b9b8d699e63b812d5c25'
                    manifest=json.loads(rm);model=json.loads(rg);fb=rb;roof=json.loads(rq)
                    assert manifest['asset_id']=='FORME-ROOFLINE-POLYHAVEN-URBAN-SUBSET-01' and manifest['license']=='CC0-1.0'
                    assert model['buffers']==[{'byteLength':len(fb),'uri':'urban_roofline.bin'}] and len(model['meshes'])==3
                    vcounts=(1003,631,631);tcounts=(684,442,442)
                    for n,mesh in enumerate(model['meshes']):
                        assert len(mesh['primitives'])==1
                        prim=mesh['primitives'][0];assert prim['material']==0 and model['materials'][0]['doubleSided'] and model['materials'][0].get('alphaMode','OPAQUE')=='OPAQUE'
                        for name,typename,fmt in (('POSITION','VEC3','3f'),('NORMAL','VEC3','3f'),('TEXCOORD_0','VEC2','2f')):
                            facade_accessor(prim['attributes'][name],5126,typename,fmt,vcounts[n])
                        facade_accessor(prim['indices'],5123,'SCALAR','H',3*tcounts[n])
                    assignments.append('RoofFixture roofFixture;roofFixture.read();Roof::Binding actualRoof{};')
                    for name in ('schema_version','classification','world_id','tile_id','coordinate_system','source_asset_manifest_path','source_prior_facade_binding_path','source_prior_entrance_binding_path','source_scope','source_asset_manifest_sha256','source_prior_facade_binding_sha256','source_prior_entrance_binding_sha256','source_mass_sha256','source_details_sha256','terrain_sha256','scale','wall_plane_standoff_m','section_count','instance_count','expanded_vertex_count','expanded_triangle_count'):
                        assignments.append(f'actualRoof.{name}={cpp(roof[name])};')
                    assignments.append('std::array<Roof::Section,3> roofSections{};std::array<std::vector<std::string_view>,3> roofIds;std::array<Roof::Placement,18> roofPlacements{};')
                    for n,q in enumerate(roof['sections']):
                        for name in ('parent_key','parent_instance_id','fallback_mass_asset_id','fallback_roof_crown_component_id'):
                            assignments.append(f'roofSections[{n}].{name}={cpp(q[name])};')
                        assignments.append(f'roofSections[{n}].section_width={cpp(q["section_width_m"])};roofIds[{n}]={cpp(q["instance_ids"])};roofSections[{n}].instance_ids=roofIds[{n}];')
                    for n,q in enumerate(roof['instances']):
                        for name in ('instance_id','parent_instance_id','fallback_roof_crown_component_id','module_asset_id','anchor_face','quarter_turns_ccw'):
                            assignments.append(f'roofPlacements[{n}].{name}={cpp(q[name])};')
                        for name,field in (('origin','origin_m'),('world_bounds','world_bounds_m'),('building_mass_clearance','building_mass_clearance_m'),('original_details_clearance','original_details_clearance_m'),('prior_facade_entrance_clearance','prior_facade_entrance_clearance_m')):
                            assignments.append(f'roofPlacements[{n}].{name}={cpp(q[field])};')
                        if q['preceding_bounds_seam_m'] is not None: assignments.append(f'roofPlacements[{n}].preceding_bounds_seam={cpp(q["preceding_bounds_seam_m"])};')
                    assignments.append('actualRoof.sections=roofSections;actualRoof.instances=roofPlacements;')
                    assignments.append('checkActualRoof(generated,actualDetails,facadeFixture.geometry(),actualFac,entranceFixture.geometry(),actualEnt,roofFixture.geometry(),actualRoof,*frame);')
        if args.materials:
            raw_materials = args.materials.read_bytes()
            assert hashlib.sha256(raw_materials).hexdigest() == 'e5ba17660b307527c3fd9e1b1e3b19c18a580a43473073426451008ec39ca15b'
            mat = json.loads(raw_materials)
            for identity, m in mat['materials'].items():
                material_tokens.extend([identity, *map(repr,m['base_color_linear_rgb']), repr(m['roughness']), repr(m['metallic'])])
            for solid in mat['solids']:
                material_tokens.extend([solid['source_solid_id'],solid['parent_instance_id'],solid['kind']])
                for face in solid['faces']:
                    material_tokens.extend([face['face'],face['material_id'],*map(str,face['triangle_indices']),*map(str,face['vertex_indices'])])
                    for uv in face['uv_m']:
                        material_tokens.extend(map(repr,uv))
            assignments.append('MaterialFixture materialFixture;materialFixture.read('+str(len(mat['solids']))+');')
            assignments.append('Materials::Source actualMaterials{};')
            for name in ('schema_version','classification','world_id','tile_id','coordinate_system','provenance','uv_units','material_count','solid_count','face_count','triangle_count','face_corner_count','source_mass_sha256','source_details_sha256','source_palette_sha256','terrain_sha256','source_inventory_sha256'):
                assignments.append(f'actualMaterials.{name}={cpp(mat[name])};')
            assignments.append('actualMaterials.materials=materialFixture.palette;actualMaterials.solids=materialFixture.solids;')
            assignments.append('checkActualMaterials(generated,actualDetails,actualMaterials,'+cpp(hashlib.sha256(data).hexdigest())+','+cpp(hashlib.sha256(raw).hexdigest())+',*frame);')
        if args.promenades:
            raw_ped=args.promenades.read_bytes()
            assert hashlib.sha256(raw_ped).hexdigest()=='5ce8f5a8b2748e2526b3ff97e9042c328e0b2bc6efa52d954dcde001ed99518a'
            ped=json.loads(raw_ped)
            for p in ped['pieces']:
                material_tokens.extend([p['piece_id'],p['kind'],p.get('destination_parent_instance_id') or '-',repr(p.get('facade_standoff_m') or 0),
                    *map(repr,p['bounds_xy_m']),repr(p['building_clearance_m']),repr(p['draft_exclusion_clearance_m']),*map(str,p['grid_shape']),
                    repr(p['max_triangle_grade_percent']),repr(p['max_bilinear_interpolation_difference_m']),repr(p['xy_area_m2']),str(len(p['route_keys'])),*p['route_keys'],
                    str(len(p['neighbours'])),*p['neighbours'],str(len(p['vertices']))])
                for v in p['vertices']: material_tokens.extend(map(repr,v))
                material_tokens.append(str(len(p['triangles'])))
                for t in p['triangles']: material_tokens.extend(map(str,t))
            assignments.append('PedestrianFixture pedestrianFixture;pedestrianFixture.read('+('true' if args.pavement else 'false')+');Ped::Source actualPed{};')
            for name in ('schema_version','classification','world_id','tile_id','coordinate_system','provenance','piece_count','vertex_count','triangle_count','shared_edge_count','shared_edge_vertex_comparisons','source_spec_sha256','source_mass_sha256','source_details_sha256','source_inventory_sha256','terrain_sha256'):
                assignments.append(f'actualPed.{name}={cpp(ped[name])};')
            for name,key in (('terrain_visual_offset','terrain_visual_offset_m'),('xy_area','xy_area_m2'),('max_grade','max_triangle_grade_percent'),('max_interpolation_error','max_bilinear_interpolation_difference_m')):
                assignments.append(f'actualPed.{name}={cpp(ped[key])};')
            assignments.append('actualPed.pieces=pedestrianFixture.pieces;')
            assignments.append('checkActualPedestrian(generated,actualDetails,actualPed,'+cpp(hashlib.sha256(data).hexdigest())+','+cpp(hashlib.sha256(raw).hexdigest())+',*frame);')
            if args.pavement:
                raw_pav=args.pavement.read_bytes()
                assert hashlib.sha256(raw_pav).hexdigest()=='2f981832dbc5ee03d8c03e740eb505d74f7d00b504b9249a838c8be567648bd9'
                pav=json.loads(raw_pav)
                for piece in pav['pieces']:
                    material_tokens.extend([piece['piece_id'],str(piece['parent_vertex_count']),str(piece['parent_triangle_count'])])
                    for uv in piece['source_vertex_uv']: material_tokens.extend(map(repr,uv))
                assignments.append('PavementFixture pavementFixture;pavementFixture.read();Pav::Binding actualPav{};')
                for name in ('schema_version','classification','world_id','tile_id','coordinate_system','material_id','material_manifest_path','uv_convention','fallback','source_promenade_sha256','source_material_manifest_sha256','piece_count','parent_vertex_count','parent_triangle_count','shared_edge_count','shared_edge_vertex_comparisons'):
                    assignments.append(f'actualPav.{name}={cpp(pav[name])};')
                for name in ('texture_repeat_m','uv_anchor_xy_m'):
                    assignments.append(f'actualPav.{name}={{{",".join(map(repr,pav[name]))}}};')
                assignments.append('actualPav.pieces=pavementFixture.pieces;')
                assignments.append('checkActualPavement(generated,actualDetails,actualPed,actualPav,'+cpp(hashlib.sha256(data).hexdigest())+','+cpp(hashlib.sha256(raw).hexdigest())+',*frame);')

    fixture = fixture.replace('// EXTERNAL_FIXTURE', '\n'.join(assignments))

with tempfile.TemporaryDirectory() as work:
    work = Path(work)
    source = work / 'city.cpp'
    executable = work / 'city'
    source.write_text(fixture, encoding='utf-8')
    compiler=['c++','-std=c++20','-Wall','-Wextra','-Werror']
    if args.facade_native_surrogate:
        surrogate=work/'surrogate';surrogate.mkdir()
        (surrogate/'linden_common.h').write_text(r'''
#pragma once
#include <cstdint>
using U8=std::uint8_t;using U16=std::uint16_t;using S8=std::int8_t;using S32=std::int32_t;
''')
        (surrogate/'llimage.h').write_text(r'''
#pragma once
#include "linden_common.h"
#include <vector>
#include <memory>
#include <new>
#include <limits>
#include <cstddef>
template<class T> class LLPointer
{
    std::shared_ptr<T> value;
public:
    LLPointer()=default;
    LLPointer(T* p):value(p){}
    T* get() const{return value.get();}
    T* operator->() const{return value.get();}
    explicit operator bool() const{return bool(value);}
};
class LLImageRaw
{
    U16 w,h;S8 c;std::vector<U8> bytes;
public:
    inline static std::size_t allocations=0,liveBytes=0,failAt=std::numeric_limits<std::size_t>::max(),throwAt=std::numeric_limits<std::size_t>::max();
    LLImageRaw(U16 width,U16 height,S8 components):w(width),h(height),c(components)
    {
        ++allocations;
        if(allocations==throwAt) throw std::bad_alloc();
        if(allocations!=failAt) {bytes.resize(std::size_t(w)*h*c);liveBytes+=bytes.size();}
    }
    ~LLImageRaw(){liveBytes-=bytes.size();}
    U16 getWidth() const{return w;}
    U16 getHeight() const{return h;}
    S8 getComponents() const{return c;}
    S32 getDataSize() const{return static_cast<S32>(bytes.size());}
    bool isBufferInvalid() const{return bytes.empty();}
    U8* getData(){return bytes.data();}
    const U8* getData() const{return bytes.data();}
};
class LLImageDataLock
{
public:
    explicit LLImageDataLock(const LLImageRaw*){}
    ~LLImageDataLock(){}
};
''')
        (surrogate/'llmath.h').write_text('#pragma once\n#include "linden_common.h"\n')
        (surrogate/'llsimdmath.h').write_text(r'''#pragma once
#include "linden_common.h"
class alignas(16) LLVector4a
{
    float v[4]{};
public:
    LLVector4a()=default;
    LLVector4a(float x,float y,float z,float w):v{x,y,z,w}{}
    float operator[](S32 i) const{return v[i];}
};
''')
        (surrogate/'v2math.h').write_text(r'''#pragma once
class LLVector2
{
public:
    float mV[2]{};
    LLVector2()=default;
    LLVector2(float x,float y):mV{x,y}{}
};
''')
        compiler.extend(['-DFORME_FACADE_NATIVE_SURROGATE','-I',str(surrogate),str(VIEW/'formeworldlicensedfacadematerialnative.cpp'),str(VIEW/'formeworldlicensedfacadenative.cpp'),str(VIEW/'formeworldlicensedfacadeuploadprep.cpp')])
    if args.facade_mikk_archive:
        archive=args.facade_mikk_archive.read_bytes()
        assert len(archive)==14679 and hashlib.sha1(archive).hexdigest()=='fa9dcee4584df7e7271fdf69c08e6fd3122a47fc'
        assert hashlib.sha256(archive).hexdigest()=='f347a17a4da51065f3d38be3e4aa0f19f5958a91a5daff1d1c4ce6dfa93b1277'
        verified=work/'mikktspace-pinned.tar.zst';verified.write_bytes(archive)
        include=work/'mikk-include';dest=include/'mikktspace';dest.mkdir(parents=True)
        header_pins={
            'mikk_atomic_hash_set.hh':'3bd9837e1d4ce9e72adf1b94ccf020da199905e0cf82fbdf087c927375c3a33f',
            'mikk_float3.hh':'9e189ee4934eddea4d0c0483cec581a502acac2adb4ab3ab757da90201d526ce',
            'mikk_util.hh':'8839d7d1e8cec8ea1e440d18af6348508f79a7a31633252209602996109b638f',
            'mikktspace.hh':'720751b7a6ac7795e62b517d1c05c04a5b8d9c79b875cbd2c5c934f12438325a'}
        for name,pin in header_pins.items():
            header=subprocess.check_output(['tar','--zstd','-xOf',str(verified),'include/mikktspace/'+name])
            assert hashlib.sha256(header).hexdigest()==pin
            (dest/name).write_bytes(header)
        compiler.extend(['-DFORME_FACADE_MIKK_REAL','-isystem',str(include),str(VIEW/'formeworldlicensedfacadetangents.cpp')])
    if args.facade_gpu_smoke_surrogate:
        compiler.extend(['-DFORME_FACADE_GPU_SMOKE_SURROGATE','-I',str(ROOT/'tests/forme/gpu_smoke_surrogate'),str(VIEW/'formeworldlicensedfacadegpusmoke.cpp')])
    if args.facade_source_bundle: compiler.extend(['-DFORME_FACADE_SOURCE_BUNDLE',str(VIEW/'formeworldlicensedfacadesource.cpp'),str(VIEW/'formeworldpackageintegrity.cpp')])
    if args.facade_codec_surrogate:
        compiler.extend(['-DFORME_FACADE_CODEC_SURROGATE','-DLL_ARM64='+('1' if args.facade_codec_arm_gate else '0'),'-I',str(ROOT/'tests/forme/facade_codec_surrogate'),str(VIEW/'formeworldlicensedfacadetexturedecode.cpp')])
    if args.facade_boost_prefix:
        boost=args.facade_boost_prefix.resolve()
        library=boost/'lib/release/libboost_json.a'
        assert hashlib.sha256(library.read_bytes()).hexdigest()=='077cf3d136235e6c6a6324bbda5c9c15d27d4dfe99872514af2253fff7e32702'
        assert hashlib.sha256((boost/'include/boost/json.hpp').read_bytes()).hexdigest()=='6615d6bc8171fa99bab1110c8d99decc5f6f3d15506d312becd9883df2e88372'
        compiler.extend(['-DFORME_FACADE_JSON_REAL','-isystem',str(boost/'include'),str(VIEW/'formeworldpackagejson.cpp')])
        if args.facade_codec_surrogate: compiler.append(str(VIEW/'formeworldlicensedfacadeverifiedmaterial.cpp'))
    compiler.extend(['-I',str(VIEW),str(source),'-o',str(executable)])
    if args.facade_boost_prefix: compiler.extend([str(library),'-pthread'])
    if args.facade_source_bundle: compiler.append('-lcrypto')
    subprocess.run(compiler,check=True)
    raw_paths=[]
    if args.facade_materials:
        from io import BytesIO
        from PIL import Image
        paths=(
            'textures/modular_urban_apartments_facade_objects_diff_2k.jpg','textures/objects_glass_rgba_2k.png',
            'textures/modular_urban_apartments_facade_plaster_diff_2k.jpg','textures/modular_urban_apartments_facade_objects_nor_gl_2k.jpg',
            'textures/modular_urban_apartments_facade_plaster_nor_gl_2k.jpg','textures/modular_urban_apartments_facade_objects_arm_2k.jpg',
            'textures/modular_urban_apartments_facade_plaster_arm_2k.jpg')
        pins=(
            '0fe0a7ef75c49a7f4f16699b6bfe99f8455f384aefe256d5d0f568fd730c4a26','98e4c9494889630004e252e6a80bd6f1a095b14389bbba117bf80385da0c4e60',
            '56189b59a07675924e8c82d2aa963f861c60191fef337e29cca8f09b47767f72','8c3cfb763c1343eed3082ba5f256f9d9c80775f6199aca9dc6434843e7b7a9dd',
            '582ac0de84d07e45d467ac898d2c14492db2258d06fbeba65644c25a346564ec','8573bb7a15e809f635aa71fb0348355f93195394f1788bf05ea68ca4daa2e887',
            '0658b150074321691cdd81e04d0c42966034f45f4c74b501ec497a29c4144375')
        for i,(p,pin) in enumerate(zip(paths,pins)):
            source=args.facade_dir/p
            raw=source.read_bytes()
            assert hashlib.sha256(raw).hexdigest()==pin
            with Image.open(BytesIO(raw)) as image:
                assert image.size==(2048,2048) and image.mode==('RGBA' if i==1 else 'RGB')
                decoded=image.tobytes()
            target=work/f'facade-map-{i}.raw';target.write_bytes(decoded);raw_paths.append(str(target))
    if args.facade_source_bundle:
        names=('asset.manifest.json','urban_facade_subset.gltf','urban_facade_subset.bin')
        textures=('textures/modular_urban_apartments_facade_objects_diff_2k.jpg','textures/objects_glass_rgba_2k.png',
            'textures/modular_urban_apartments_facade_plaster_diff_2k.jpg','textures/modular_urban_apartments_facade_objects_nor_gl_2k.jpg',
            'textures/modular_urban_apartments_facade_plaster_nor_gl_2k.jpg','textures/modular_urban_apartments_facade_objects_arm_2k.jpg',
            'textures/modular_urban_apartments_facade_plaster_arm_2k.jpg')
        raw_paths=[str(args.facade_dir/name) for name in names]+[str(args.facade_binding)]+[str(args.facade_dir/name) for name in textures]
    if args.facade_codec_surrogate:
        from io import BytesIO
        from PIL import Image
        pinned_manifest=json.loads((args.facade_dir/'asset.manifest.json').read_bytes())
        bottom_paths=[];top_hashes=[]
        for i,name in enumerate(textures):
            encoded=(args.facade_dir/name).read_bytes();spec=pinned_manifest['published_files'][name]
            assert len(encoded)==spec['size_bytes'] and hashlib.sha256(encoded).hexdigest()==spec['sha256']
            if i==1:
                offset=8;chunks=[]
                while offset<len(encoded):
                    n=int.from_bytes(encoded[offset:offset+4],'big');chunks.append(encoded[offset+4:offset+8]);offset+=12+n
                assert offset==len(encoded) and set(chunks)=={b'IHDR',b'IDAT',b'IEND'} and encoded[16:29].hex()=='00000800000008000806000000'
            with Image.open(BytesIO(encoded)) as image:
                assert image.size==(2048,2048) and image.mode==('RGBA' if i==1 else 'RGB')
                assert i==1 or image.getexif().get(274) is None
                top=image.tobytes()
            row=2048*(4 if i==1 else 3);bottom=b''.join(top[y*row:(y+1)*row] for y in range(2047,-1,-1))
            out=work/f'codec-bottom-up-{i}.raw';out.write_bytes(bottom);bottom_paths.append(str(out));top_hashes.append(hashlib.sha256(top).hexdigest())
        raw_paths.extend(bottom_paths+top_hashes)
    if args.facade_boost_prefix: raw_paths.extend([str(args.city.resolve()),str(args.details.resolve())])
    subprocess.run([str(executable),*raw_paths],input=' '.join(material_tokens),text=True,check=True)
