#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Pure C++ road ribbon projection, optional exact OAR generated artifact bridge."""
import argparse
import hashlib
import json
import math
from fractions import Fraction
from pathlib import Path
import subprocess
import tempfile

ROOT=Path(__file__).resolve().parents[2]
VIEW=ROOT/"indra/newview"
assert all(name in (VIEW/"CMakeLists.txt").read_text() for name in ("formeworldroadprojection.h","formeworldroadpaint.h","formeworldroadasphalt.h"))
parser=argparse.ArgumentParser()
parser.add_argument("--coast-strip",type=Path)
parser.add_argument("--shoulders",type=Path)
parser.add_argument("--markings",type=Path)

parser.add_argument("--asphalt",type=Path)
args=parser.parse_args()
if args.asphalt is not None and args.coast_strip is None: parser.error("--asphalt requires --coast-strip")
if (args.shoulders is not None or args.markings is not None) and args.coast_strip is None:
    parser.error("--shoulders or --markings requires --coast-strip")
fixture=r'''
#include "formeworldroadpaint.h"
#include "formeworldroadasphalt.h"
#include <bit>
#include <cassert>
#include <fstream>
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
// Portable test-only equivalent of the actual native source factory's typed
// composition. Does not execute Boost.JSON or allocate native LLImageRaw.
struct CorridorProof
{
    ForMeWorldRoadPaint::PaintedMipRibbon ribbon;
    ShoulderPackets shoulders;
};
std::optional<CorridorProof> typedCorridor(const Strip& road,const Shoulders& sides,
    const ForMeWorldRoadPaint::Profile& paint,std::string_view pin,const ForMeWorldFrame::Snapshot& snapshot,
    std::size_t first,std::size_t count,std::size_t width=256,std::size_t height=128)
{
    auto a=ForMeWorldRoadPaint::buildMipChain(road,paint,pin,snapshot,first,count,width,height);
    if (!a) return std::nullopt;
    auto b=projectAttributedShoulders(road,sides,pin,snapshot,first,count);
    if (!b) return std::nullopt;
    for (const auto* packet:{&a->ribbon,&b->left,&b->right})
        if (!matchesFrame(*packet,snapshot) || packet->first_section!=first || packet->section_count!=count)
            return std::nullopt;
    return CorridorProof{std::move(*a),std::move(*b)};
}
// Independent whole-surface face accumulation verifies selected attributes,
// rather than reusing the production per-vertex incident-section traversal.
template<class V>
void checkBasis(const Packet& packet,const std::vector<V>& vertices,const std::vector<Triangle>& triangles)
{
    assert(packet.positions.size()==packet.normals.size() && packet.normals.size()==packet.tangents.size());
    std::vector<std::array<double,3>> sums(vertices.size()),forwards(vertices.size());
    for (std::size_t k=0;k<triangles.size();++k)
    {
        const auto& face=triangles[k];
        const auto& a=vertices[face[0]].position;const auto& b=vertices[face[1]].position;
        const auto& c=vertices[face[2]].position;
        const double x=b[0]-a[0],y=b[1]-a[1],z=b[2]-a[2];
        const double u=c[0]-a[0],v=c[1]-a[1],w=c[2]-a[2];
        const std::array<double,3> n{y*w-z*v,z*u-x*w,x*v-y*u};
        const auto& forward_start=vertices[k].position;
        const auto& forward_end=vertices[k+2].position;
        const std::array<double,3> forward{forward_end[0]-forward_start[0],
            forward_end[1]-forward_start[1],forward_end[2]-forward_start[2]};
        const double weight=std::sqrt(n[0]*n[0]+n[1]*n[1]+n[2]*n[2])/
            std::sqrt(forward[0]*forward[0]+forward[1]*forward[1]+forward[2]*forward[2]);
        for (auto index:face) for (std::size_t j=0;j<3;++j)
        {
            sums[index][j]+=n[j];forwards[index][j]+=forward[j]*weight;
        }
    }
    for (std::size_t i=0;i<packet.normals.size();++i)
    {
        const auto index=i+2*packet.first_section;
        const auto& n=packet.normals[i];const auto& t=packet.tangents[i];const auto& expected=sums[index];
        const double length=std::sqrt(expected[0]*expected[0]+expected[1]*expected[1]+expected[2]*expected[2]);
        assert(n[2]>0 && t[3]==1 && std::abs(std::hypot(n[0],n[1],n[2])-1)<1e-6 &&
            std::abs(std::hypot(t[0],t[1],t[2])-1)<1e-6 &&
            std::abs(double(n[0])*t[0]+double(n[1])*t[1]+double(n[2])*t[2])<1e-6);
        for (std::size_t j=0;j<3;++j) assert(std::abs(n[j]-expected[j]/length)<1e-6);
        const auto& left=vertices[index-index%2].position;
        const auto& right=vertices[index-index%2+1].position;
        const double along=(right[0]-left[0])*t[0]+(right[1]-left[1])*t[1]+(right[2]-left[2])*t[2];
        assert(along>0);
        const auto& forward=forwards[index];
        const double bx=double(n[1])*t[2]-double(n[2])*t[1],by=double(n[2])*t[0]-double(n[0])*t[2],bz=double(n[0])*t[1]-double(n[1])*t[0];
        assert(bx*forward[0]+by*forward[1]+bz*forward[2]>0);
    }
}
void checkSlice(const Packet& full,const Packet& part)
{
    assert(part.first_section>=full.first_section);
    const auto offset=2*(part.first_section-full.first_section);
    assert(offset+part.normals.size()<=full.normals.size());
    for (std::size_t i=0;i<part.normals.size();++i)
    {
        for (std::size_t j=0;j<3;++j) assert(std::bit_cast<std::uint32_t>(part.normals[i][j])==
            std::bit_cast<std::uint32_t>(full.normals[i+offset][j]));
        for (std::size_t j=0;j<4;++j) assert(std::bit_cast<std::uint32_t>(part.tangents[i][j])==
            std::bit_cast<std::uint32_t>(full.tangents[i+offset][j]));
    }
}
ForMeWorldRoadPaint::Profile paintProfile(const Strip& road,std::string_view digest)
{
    using ForMeWorldRoadPaint::Band;
    return {1,"draft-road-paint-source-geometry",road.road_id,road.coordinate_system,digest,road.triangles.size(),3,{
        Band{"left-accent","FORME-ROAD-EDGE-PAINT",{.045,.055},std::nullopt,std::nullopt},
        Band{"centre-accent","FORME-ROAD-CENTRE-PAINT",{.495,.505},4,10},
        Band{"right-accent","FORME-ROAD-EDGE-PAINT",{.945,.955},std::nullopt,std::nullopt}}};
}
double intersection(double a,double b,double low,double high)
{
    return std::max(0.0,std::min(b,high)-std::max(a,low));
}
void checkPaint(const ForMeWorldRoadPaint::Mask& mask)
{
    // Independent floating area oracle for every texel; production uses exact
    // integer overlap and round-half-up. Quantization error <= half a U8 step.
    assert(mask.rg.size()==2*mask.width*mask.height && mask.periodMetres()==10 && !mask.runtimeReady());
    double edge=0,centre=0;
    for (std::size_t y=0;y<mask.height;++y)
        for (std::size_t x=0;x<mask.width;++x)
        {
            const double a=double(x)/mask.width,b=double(x+1)/mask.width;
            const double c=double(y)/mask.height,d=double(y+1)/mask.height;
            const double e=(intersection(a,b,.045,.055)+intersection(a,b,.945,.955))*mask.width;
            const double m=intersection(a,b,.495,.505)*mask.width*intersection(c,d,0,.4)*mask.height;
            const auto offset=2*(y*mask.width+x);
            const double r=mask.rg[offset]/255.0,g=mask.rg[offset+1]/255.0;
            assert(std::abs(r-e)<=.5/255+1e-12 && std::abs(g-m)<=.5/255+1e-12);
            const auto mirrored=2*(y*mask.width+mask.width-1-x);
            assert(mask.rg[offset]==mask.rg[mirrored] && mask.rg[offset+1]==mask.rg[mirrored+1]);
            assert(mask.rg[offset]==mask.rg[2*x]); // continuous edge bands
            edge+=r;centre+=g;
        }
    const double count=mask.width*mask.height;
    assert(std::abs(edge/count-.02)<=.5/255+1e-12 && std::abs(centre/count-.004)<=.5/255+1e-12);
}
std::size_t checkMipChain(const ForMeWorldRoadPaint::MipChain& chain,std::size_t w,std::size_t h)
{
    assert(!chain.levels.empty() && chain.levels.size()<=ForMeWorldRoadPaint::MAX_MIP_LEVELS && !chain.runtimeReady());
    std::size_t bytes=0;
    for (std::size_t i=0;i<chain.levels.size();++i)
    {
        const auto& level=chain.levels[i];
        assert(level.width==w && level.height==h && level.road_id==chain.levels.front().road_id &&
            level.source_strip_sha256==chain.levels.front().source_strip_sha256);
        assert((w==1 && h==1)==(i+1==chain.levels.size()));
        checkPaint(level);bytes+=level.rg.size();
        w=std::max<std::size_t>(1,w/2);h=std::max<std::size_t>(1,h/2);
    }
    assert(bytes<=ForMeWorldRoadPaint::MAX_MIP_RG_BYTES &&
        (chain.levels.back().rg==std::vector<std::uint8_t>{5,1}));
    return bytes;
}
void checkSameMips(const ForMeWorldRoadPaint::MipChain& a,const ForMeWorldRoadPaint::MipChain& b)
{
    assert(a.levels.size()==b.levels.size());
    for (std::size_t i=0;i<a.levels.size();++i)
        assert(a.levels[i].width==b.levels[i].width && a.levels[i].height==b.levels[i].height &&
            a.levels[i].rg==b.levels[i].rg);
}
namespace Asphalt=ForMeWorldRoadAsphalt;
void checkAsphalt(const Asphalt::Packet& packet,const Packet& original,const Asphalt::Binding& binding,
    const ForMeWorldFrame::Snapshot& frame)
{
    assert(!packet.runtimeReady() && Asphalt::matchesFrame(packet,frame) && packet.ribbon.positions==original.positions &&
        packet.ribbon.uv==original.uv && packet.ribbon.indices==original.indices && packet.ribbon.normals==original.normals &&
        packet.ribbon.tangents==original.tangents && packet.ribbon.required_tiles==original.required_tiles &&
        packet.material_id==binding.material_id && packet.material_manifest_path==binding.material_manifest_path &&
        packet.source_road_sha256==binding.source_road_sha256 && packet.source_material_manifest_sha256==binding.source_material_manifest_sha256 &&
        packet.texture_repeat_m==binding.texture_repeat_m && packet.texture_uv.size()==original.positions.size());
    const auto start=2*original.first_section;
    for (std::size_t i=0;i<packet.texture_uv.size();++i)
        for (std::size_t k=0;k<2;++k) assert(packet.texture_uv[i][k]==static_cast<float>(binding.source_vertex_uv[start+i][k]));
    for (std::size_t i=0;i<packet.ribbon.indices.size();i+=3)
    {
        const auto& a=packet.texture_uv[packet.ribbon.indices[i]],&b=packet.texture_uv[packet.ribbon.indices[i+1]],&c=packet.texture_uv[packet.ribbon.indices[i+2]];
        assert((double(b[0])-a[0])*(double(c[1])-a[1])-(double(b[1])-a[1])*(double(c[0])-a[0])>0);
    }
}

int main(int argc,char** argv)
{
    assert(argc==3);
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
    assert(all->normals.empty() && all->tangents.empty());
    const auto shaded=projectAttributed(source,*frame,0,2);
    const auto shaded_tail=projectAttributed(source,*frame,1,1);
    assert(shaded && shaded_tail && shaded->positions==all->positions && shaded->uv==all->uv &&
        shaded->indices==all->indices && matchesFrame(*shaded,*frame) && !matchesFrame(*shaded,*other_frame));
    checkBasis(*shaded,vertices,triangles);checkSlice(*shaded,*shaded_tail);
    for (std::size_t i=0;i<shaded->normals.size();++i)
    {
        assert(std::abs(shaded->normals[i][1]+.1/std::sqrt(1.01))<1e-6);
        assert(std::abs(shaded->normals[i][2]-1/std::sqrt(1.01))<1e-6);
        assert((shaded->tangents[i]==std::array<float,4>{1,0,0,1}));
    }
    // A non-planar section changes the area-weighted normals at its shared
    // endpoints. Compute both subintervals from the full supplied geometry.
    auto twisted=vertices;twisted[3].position[2]+=4;
    const auto curved=projectAttributed(strip(twisted,triangles),*frame,0,2);
    const auto curved_head=projectAttributed(strip(twisted,triangles),*frame,0,1);
    const auto curved_tail=projectAttributed(strip(twisted,triangles),*frame,1,1);
    assert(curved && curved_head && curved_tail && curved->normals!=shaded->normals);
    checkBasis(*curved,twisted,triangles);checkSlice(*curved,*curved_head);checkSlice(*curved,*curved_tail);
    // Pathological extreme twist: geometry remains valid but its authored
    // tangent cannot have positive handedness at every vertex. Old entry
    // point still succeeds; only the additional basis request rejects it.
    auto extreme=vertices;
    constexpr std::array<double,6> heights{-598,-849,-867,-479,688,105};
    for (std::size_t i=0;i<extreme.size();++i)
        extreme[i].position={100.0+4.0*(i%2),100.0+10.0*(i/2),heights[i]};
    assert(project(strip(extreme,triangles),*frame,0,2) &&
        !projectAttributed(strip(extreme,triangles),*frame,0,2));
    auto tail=project(source,*frame,1,1);
    assert(tail && tail->positions.size()==4 && tail->positions[0]==all->positions[2] &&
        tail->uv[0][1]==10.f && tail->uv[3][1]==20.f);
    assert((tail->required_tiles==std::vector<std::string>{"T0000"}));
    assert(!project(source,*frame,2,1) && !project(source,*frame,0,0) &&
        !project(source,*frame,1,std::numeric_limits<std::size_t>::max()));
    constexpr std::string_view sha="bb181101753bbb3f24f3308098d5759c695035f607649705df58ae87de328d7d";
    std::vector<Pair> synthetic_asphalt_uv;
    for (std::size_t i=0;i<vertices.size();i+=2)
    {
        const auto& a=vertices[i];const auto& b=vertices[i+1];
        const double w=std::hypot(b.position[0]-a.position[0],b.position[1]-a.position[1]);
        synthetic_asphalt_uv.push_back({-w/4.2,a.uv[1]/2.1});synthetic_asphalt_uv.push_back({w/4.2,a.uv[1]/2.1});
    }
    const Asphalt::Binding asphalt{1,"licensed-road-visual-material-source-binding",source.road_id,source.coordinate_system,
        Asphalt::MATERIAL_ID,Asphalt::MANIFEST_PATH,Asphalt::UV_CONVENTION,sha,Asphalt::MANIFEST_SHA,{2.1,2.1},vertices.size(),triangles.size(),10,24,synthetic_asphalt_uv};
    auto asphalt_full=Asphalt::build(source,asphalt,sha,Asphalt::MANIFEST_SHA,*frame,0,2);
    const auto asphalt_tail=Asphalt::build(source,asphalt,sha,Asphalt::MANIFEST_SHA,*frame,1,1);
    assert(asphalt_full && asphalt_tail && !Asphalt::matchesFrame(*asphalt_full,*other_frame));
    checkAsphalt(*asphalt_full,*shaded,asphalt,*frame);checkAsphalt(*asphalt_tail,*shaded_tail,asphalt,*frame);
    assert(asphalt_tail->texture_uv.front()==asphalt_full->texture_uv[2] && asphalt_full->ribbon.uv[0][0]==0 && asphalt_full->texture_uv[0][0]<0);
    auto malformed_asphalt=asphalt;malformed_asphalt.texture_repeat_m[0]=4;assert(!Asphalt::build(source,malformed_asphalt,sha,Asphalt::MANIFEST_SHA,*frame,0,2));
    malformed_asphalt=asphalt;malformed_asphalt.transverse_width_min_m=11;assert(!Asphalt::build(source,malformed_asphalt,sha,Asphalt::MANIFEST_SHA,*frame,0,2));
    malformed_asphalt=asphalt;malformed_asphalt.source_material_manifest_sha256=sha;assert(!Asphalt::build(source,malformed_asphalt,sha,sha,*frame,0,2));
    malformed_asphalt=asphalt;malformed_asphalt.source_road_sha256=Asphalt::MANIFEST_SHA;assert(!Asphalt::build(source,malformed_asphalt,sha,Asphalt::MANIFEST_SHA,*frame,0,2));
    auto wrong_uv=synthetic_asphalt_uv;wrong_uv[0][0]-=1;malformed_asphalt=asphalt;malformed_asphalt.source_vertex_uv=wrong_uv;
    assert(!Asphalt::build(source,malformed_asphalt,sha,Asphalt::MANIFEST_SHA,*frame,1,1)); // full-source validation
    auto asphalt_twist=vertices;asphalt_twist[3].position[2]+=1;
    assert(!Asphalt::build(strip(asphalt_twist,triangles),asphalt,sha,Asphalt::MANIFEST_SHA,*frame,0,2));
    assert(!Asphalt::build(source,asphalt,sha,Asphalt::MANIFEST_SHA,*frame,2,1));
    asphalt_full->ribbon.surface=SurfaceKind::LeftShoulder;assert(!Asphalt::matchesFrame(*asphalt_full,*frame));
    std::cout << "PASS synthetic signed asphalt UV, marking/basis preservation, interval and malformed source rejection\n";
    const auto paint=paintProfile(source,sha);
    const auto painted=ForMeWorldRoadPaint::build(source,paint,sha,*frame,0,2,256,128);
    const auto paint_part=ForMeWorldRoadPaint::build(source,paint,sha,*frame,1,1,256,128);
    assert(painted && paint_part && !painted->runtimeReady() && painted->ribbon.positions==all->positions &&
        painted->ribbon.normals==shaded->normals && painted->mask.rg==paint_part->mask.rg &&
        painted->mask.road_id==source.road_id && painted->mask.source_strip_sha256==sha &&
        matchesFrame(painted->ribbon,*frame) && !matchesFrame(painted->ribbon,*other_frame));
    checkPaint(painted->mask);
    {
        std::ofstream output(argv[1],std::ios::binary);
        output.write(reinterpret_cast<const char*>(painted->mask.rg.data()),
            static_cast<std::streamsize>(painted->mask.rg.size()));
        output.close();assert(output);
    }
    assert(painted->mask.rg[2*11]==122 && painted->mask.rg[2*12]==255 &&
        painted->mask.rg[2*14]==20 && painted->mask.rg[2*127+1]==255 &&
        painted->mask.rg[2*(127*256+127)+1]==0);
    const auto mips=ForMeWorldRoadPaint::buildMipChain(source,paint,sha,*frame,0,2,256,128);
    const auto mips_part=ForMeWorldRoadPaint::buildMipChain(source,paint,sha,*frame,1,1,256,128);
    assert(mips && mips_part && mips->chain.levels.size()==9 && !mips->runtimeReady() &&
        mips->ribbon.positions==painted->ribbon.positions && mips->chain.levels.front().rg==painted->mask.rg &&
        matchesFrame(mips->ribbon,*frame) && !matchesFrame(mips->ribbon,*other_frame));
    assert(checkMipChain(mips->chain,256,128)==87382);
    checkSameMips(mips->chain,mips_part->chain);
    // Exact integration differs from rounding an average of already-rounded
    // texels: centre of level 4, row 0 / x7: [0,41,0,41] -> 21, exact -> 20.
    const auto& preceding=mips->chain.levels[3];const auto& direct=mips->chain.levels[4];
    assert(preceding.width==32 && preceding.height==16 && direct.width==16 && direct.height==8);
    const unsigned avg=(preceding.rg[2*14+1]+preceding.rg[2*15+1]+
        preceding.rg[2*(32+14)+1]+preceding.rg[2*(32+15)+1]+2)/4;
    assert(avg==21 && direct.rg[2*7+1]==20);
    {
        std::ofstream output(argv[2],std::ios::binary);
        for (const auto& level:mips->chain.levels)
            output.write(reinterpret_cast<const char*>(level.rg.data()),static_cast<std::streamsize>(level.rg.size()));
        output.close();assert(output);
    }
    const auto min_mips=ForMeWorldRoadPaint::buildMipChain(source,paint,sha,*frame,0,1,16,16);
    const auto max_mips=ForMeWorldRoadPaint::buildMipChain(source,paint,sha,*frame,0,1,1024,1024);
    const auto narrow_mips=ForMeWorldRoadPaint::buildMipChain(source,paint,sha,*frame,0,1,16,1024);
    const auto flat_mips=ForMeWorldRoadPaint::buildMipChain(source,paint,sha,*frame,0,1,1024,16);
    assert(min_mips && max_mips && narrow_mips && flat_mips && min_mips->chain.levels.size()==5 &&
        max_mips->chain.levels.size()==11 && narrow_mips->chain.levels.size()==11 && flat_mips->chain.levels.size()==11);
    assert(checkMipChain(min_mips->chain,16,16)==682);
    assert(checkMipChain(max_mips->chain,1024,1024)==ForMeWorldRoadPaint::MAX_MIP_RG_BYTES);
    assert(checkMipChain(narrow_mips->chain,16,1024)==checkMipChain(flat_mips->chain,1024,16));
    assert(!ForMeWorldRoadPaint::buildMipChain(source,paint,sha,*frame,0,2,15,16) &&
        !ForMeWorldRoadPaint::buildMipChain(source,paint,sha,*frame,0,2,16,48) &&
        !ForMeWorldRoadPaint::buildMipChain(source,paint,sha,*frame,0,2,2048,16) &&
        !ForMeWorldRoadPaint::buildMipChain(source,paint,sha,*frame,0,2,16,std::numeric_limits<std::size_t>::max()));
    const auto min_mask=ForMeWorldRoadPaint::build(source,paint,sha,*frame,0,1,16,16);
    const auto max_mask=ForMeWorldRoadPaint::build(source,paint,sha,*frame,0,1,1024,1024);
    assert(min_mask && max_mask && max_mask->mask.rg.size()==2*1024*1024);
    checkPaint(min_mask->mask);checkPaint(max_mask->mask);
    auto wrong_paint=paint;wrong_paint.bands[1].dash_period_m=9;
    assert(!ForMeWorldRoadPaint::build(source,wrong_paint,sha,*frame,0,2,256,128) &&
        !ForMeWorldRoadPaint::buildMipChain(source,wrong_paint,sha,*frame,0,2,256,128));
    wrong_paint=paint;wrong_paint.bands[0].u_bounds[0]=.04;
    assert(!ForMeWorldRoadPaint::build(source,wrong_paint,sha,*frame,0,2,256,128));
    wrong_paint=paint;wrong_paint.bands[2].material_id="unknown";
    assert(!ForMeWorldRoadPaint::build(source,wrong_paint,sha,*frame,0,2,256,128));
    wrong_paint=paint;wrong_paint.source_face_count=3;
    assert(!ForMeWorldRoadPaint::build(source,wrong_paint,sha,*frame,0,2,256,128));
    wrong_paint=paint;wrong_paint.surface_count=2;
    assert(!ForMeWorldRoadPaint::build(source,wrong_paint,sha,*frame,0,2,256,128));
    wrong_paint=paint;wrong_paint.source_strip_sha256="bad";
    assert(!ForMeWorldRoadPaint::build(source,wrong_paint,sha,*frame,0,2,256,128));
    assert(!ForMeWorldRoadPaint::build(source,paint,"bad",*frame,0,2,256,128) &&
        !ForMeWorldRoadPaint::build(source,paint,sha,*frame,0,2,15,16) &&
        !ForMeWorldRoadPaint::build(source,paint,sha,*frame,0,2,16,48) &&
        !ForMeWorldRoadPaint::build(source,paint,sha,*frame,0,2,2048,16) &&
        !ForMeWorldRoadPaint::build(source,paint,sha,*frame,0,2,16,std::numeric_limits<std::size_t>::max()));
    auto long_step=vertices;long_step[2].uv[1]=long_step[3].uv[1]=129;
    long_step[4].uv[1]=long_step[5].uv[1]=130;
    assert(project(strip(long_step,triangles),*frame,0,2) &&
        !ForMeWorldRoadPaint::build(strip(long_step,triangles),paint,sha,*frame,0,2,256,128));
    std::vector<ShoulderVertex> sl,sr;
    for (std::size_t n=0;n<vertices.size();n+=2)
    {
        const auto& l=vertices[n];const auto& r=vertices[n+1];
        auto lo=l.position,ro=r.position;
        lo[0]-=3;ro[0]+=3;lo[2]+=1;ro[2]+=1;
        sl.push_back({lo,l.uv[1],ShoulderRole::TerrainOuter,std::nullopt,"T0000",-1});
        sl.push_back({l.position,l.uv[1],ShoulderRole::RoadInner,static_cast<std::uint32_t>(n),std::nullopt,std::nullopt});
        sr.push_back({r.position,r.uv[1],ShoulderRole::RoadInner,static_cast<std::uint32_t>(n+1),std::nullopt,std::nullopt});
        sr.push_back({ro,r.uv[1],ShoulderRole::TerrainOuter,std::nullopt,n==0?"T0001":"T0000",-1});
    }
    const Shoulders shoulders{1,"ROAD-COAST-01","draft-road-shoulder-source-geometry",
        "FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP",sha,3,20,1,3,{sl,triangles},{sr,triangles}};
    assert(validShoulders(source,shoulders,sha));
    const auto combined=typedCorridor(source,shoulders,paint,sha,*frame,0,2);
    assert(combined && combined->ribbon.ribbon.surface==SurfaceKind::Ribbon &&
        combined->shoulders.left.surface==SurfaceKind::LeftShoulder &&
        combined->shoulders.right.surface==SurfaceKind::RightShoulder &&
        combined->ribbon.chain.levels.size()==9);
    auto invalid_combined=shoulders;invalid_combined.source_strip_sha256="bad";
    assert(!typedCorridor(source,invalid_combined,paint,sha,*frame,0,2) &&
        !typedCorridor(source,shoulders,paint,"bad",*frame,0,2) &&
        !typedCorridor(source,shoulders,paint,sha,*frame,0,0) &&
        !typedCorridor(source,shoulders,paint,sha,*frame,0,2,255,128));
    const auto shoulders_full=projectShoulders(source,shoulders,sha,*frame,0,2);
    assert(shoulders_full && shoulders_full->left.surface==SurfaceKind::LeftShoulder &&
        shoulders_full->right.surface==SurfaceKind::RightShoulder && all->surface==SurfaceKind::Ribbon);
    for (std::size_t i=0;i<vertices.size()/2;++i)
    {
        assert(shoulders_full->left.positions[2*i+1]==all->positions[2*i] &&
            shoulders_full->right.positions[2*i]==all->positions[2*i+1]);
        assert(shoulders_full->left.uv[2*i+1][0]==1 && shoulders_full->right.uv[2*i][0]==0 &&
            shoulders_full->left.uv[2*i+1][1]==all->uv[2*i][1]);
    }
    const auto shaded_sides=projectAttributedShoulders(source,shoulders,sha,*frame,0,2);
    const auto shaded_part=projectAttributedShoulders(source,shoulders,sha,*frame,1,1);
    assert(shaded_sides && shaded_part && shoulders_full->left.normals.empty() &&
        shaded_sides->left.positions==shoulders_full->left.positions && shaded_sides->right.indices==shoulders_full->right.indices);
    checkBasis(shaded_sides->left,sl,triangles);checkBasis(shaded_sides->right,sr,triangles);
    checkSlice(shaded_sides->left,shaded_part->left);checkSlice(shaded_sides->right,shaded_part->right);
    // Geometry anchors coincide, but distinct surfaces retain their own basis.
    assert(shaded_sides->left.normals[1]!=shaded->normals[0] &&
        shaded_sides->right.normals[0]!=shaded->normals[1]);
    auto shbad=shoulders;shbad.source_strip_sha256="bad";
    assert(!validShoulders(source,shbad,sha));
    assert(!projectShoulders(source,shbad,sha,*frame,0,2) && !projectAttributedShoulders(source,shbad,sha,*frame,0,2));
    shbad=shoulders;shbad.max_abs_design_offset_m=0;
    assert(!validShoulders(source,shbad,sha));
    assert(!projectShoulders(source,shbad,sha,*frame,0,2));
    shbad=shoulders;shbad.left=shoulders.right;
    assert(!projectShoulders(source,shbad,sha,*frame,0,2));
    auto bad_side=sl;bad_side.back().road_vertex_index=0;shbad=shoulders;shbad.left.vertices=bad_side;
    assert(!projectShoulders(source,shbad,sha,*frame,0,1)); // full linked geometry, not interval only
    bad_side=sl;bad_side[0].tile_id="T0001";shbad.left.vertices=bad_side;
    assert(!projectShoulders(source,shbad,sha,*frame,0,2));
    bad_side=sl;bad_side[0].design_offset_m=0;shbad.left.vertices=bad_side;
    assert(!projectShoulders(source,shbad,sha,*frame,0,2));
    bad_side=sl;bad_side[0].position[1]+=1;shbad.left.vertices=bad_side;
    assert(!projectShoulders(source,shbad,sha,*frame,0,2));
    bad_side=sl;bad_side[0].position[0]=1005;shbad.left.vertices=bad_side;
    assert(!projectShoulders(source,shbad,sha,*frame,0,2));
    bad_side=sl;bad_side[1].position[2]+=1;shbad.left.vertices=bad_side;
    assert(!projectShoulders(source,shbad,sha,*frame,0,2));
    bad_side=sl;bad_side[0].road_vertex_index=0;shbad.left.vertices=bad_side;
    assert(!projectShoulders(source,shbad,sha,*frame,0,2));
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
    assert(!typedCorridor(source,shoulders,paint,sha,*narrow,0,2));
    assert(!matchesFrame(combined->ribbon.ribbon,*narrow));
    assert(!project(source,*narrow,0,1) && project(source,*narrow,1,1));
    assert(!projectShoulders(source,shoulders,sha,*narrow,0,1) && projectShoulders(source,shoulders,sha,*narrow,1,1)); // exact max edge coverage
    input.camera={13000,512,50};input.enter_radius=26000;input.exit_radius=26000;input.max_tiles=64;
    assert(controller.update(*owner,3,input));
    const auto rebased=controller.snapshot();assert(rebased && rebased->origin.origin_generation==2);
    auto fresh=project(source,*rebased,0,2);
    assert(fresh && fresh->uv==all->uv && fresh->indices==all->indices &&
        fresh->positions[0]!=all->positions[0] && matchesFrame(*fresh,*rebased) && !matchesFrame(*all,*rebased));
    const auto shoulder_rebase=projectShoulders(source,shoulders,sha,*rebased,0,2);
    assert(shoulder_rebase && matchesFrame(shoulder_rebase->left,*rebased) &&
        !matchesFrame(shoulders_full->right,*rebased) &&
        shoulder_rebase->left.uv==shoulders_full->left.uv &&
        shoulder_rebase->right.positions[0]!=shoulders_full->right.positions[0]);
    const auto fresh_basis=projectAttributed(source,*rebased,0,2);
    const auto fresh_sides=projectAttributedShoulders(source,shoulders,sha,*rebased,0,2);
    assert(fresh_basis && fresh_sides && fresh_basis->positions!=shaded->positions &&
        fresh_basis->normals==shaded->normals && fresh_basis->tangents==shaded->tangents &&
        fresh_sides->left.normals==shaded_sides->left.normals &&
        fresh_sides->right.tangents==shaded_sides->right.tangents);
    checkSlice(*shaded,*fresh_basis);checkSlice(shaded_sides->left,fresh_sides->left);
    checkSlice(shaded_sides->right,fresh_sides->right);
    const auto shifted_paint=ForMeWorldRoadPaint::build(source,paint,sha,*rebased,0,2,256,128);
    assert(shifted_paint && shifted_paint->mask.rg==painted->mask.rg &&
        shifted_paint->ribbon.uv==painted->ribbon.uv && !matchesFrame(painted->ribbon,*rebased));
    assert(!ForMeWorldRoadPaint::build(source,paint,sha,*narrow,0,1,256,128) &&
        !ForMeWorldRoadPaint::buildMipChain(source,paint,sha,*narrow,0,1,256,128));
    const auto shifted_mips=ForMeWorldRoadPaint::buildMipChain(source,paint,sha,*rebased,0,2,256,128);
    assert(shifted_mips && shifted_mips->ribbon.uv==mips->ribbon.uv && !matchesFrame(mips->ribbon,*rebased));
    checkSameMips(mips->chain,shifted_mips->chain);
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
    const auto maximum_basis=projectAttributed(strip(long_vertices,long_triangles),*frame,0,MAX_STATIONS-1);
    assert(maximum_basis && maximum_basis->normals.size()==2*MAX_STATIONS &&
        (maximum_basis->normals.back()==std::array<float,3>{0,0,1}));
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
    const auto road_basis=projectAttributed(generated,*frame,0,769);
    const auto part_basis=projectAttributed(generated,*frame,100,200);
    const auto shifted_basis=projectAttributed(generated,*rebased,0,769);
    assert(road_basis && part_basis && shifted_basis && road_basis->positions==road->positions &&
        shifted_basis->normals==road_basis->normals && shifted_basis->tangents==road_basis->tangents);
    checkBasis(*road_basis,oar_vertices,oar_triangles);checkSlice(*road_basis,*part_basis);
    checkSlice(*road_basis,*shifted_basis);
    std::cout << "Pinned ROAD-COAST-01: 770 stations / 1538 triangles, full and interval projection + 1540 source bases PASS\n";
#ifdef ACTUAL_ASPHALT
    const auto actual_asphalt=Asphalt::build(generated,oar_asphalt,sha,Asphalt::MANIFEST_SHA,*frame,0,769);
    const auto partial_asphalt=Asphalt::build(generated,oar_asphalt,sha,Asphalt::MANIFEST_SHA,*frame,100,200);
    const auto rebased_asphalt=Asphalt::build(generated,oar_asphalt,sha,Asphalt::MANIFEST_SHA,*rebased,0,769);
    assert(actual_asphalt && partial_asphalt && rebased_asphalt && actual_asphalt->texture_uv.size()==1540 &&
        partial_asphalt->texture_uv.size()==402 && actual_asphalt->texture_uv==rebased_asphalt->texture_uv &&
        !Asphalt::matchesFrame(*actual_asphalt,*rebased) && !Asphalt::build(generated,oar_asphalt,sha,Asphalt::MANIFEST_SHA,missing,0,769));
    checkAsphalt(*actual_asphalt,*road_basis,oar_asphalt,*frame);
    checkAsphalt(*partial_asphalt,*part_basis,oar_asphalt,*frame);
    checkAsphalt(*rebased_asphalt,*shifted_basis,oar_asphalt,*rebased);
    std::cout << "PASS exact licensed CC0 asphalt source: 1540 distinct texture UVs, full/interval/rebase and unchanged marking/basis\n";
#endif
#ifdef ACTUAL_MARKINGS
    const auto real_paint=ForMeWorldRoadPaint::build(generated,oar_paint,sha,*frame,0,769,256,128);
    const auto real_part=ForMeWorldRoadPaint::build(generated,oar_paint,sha,*frame,100,200,256,128);
    const auto real_shift=ForMeWorldRoadPaint::build(generated,oar_paint,sha,*rebased,0,769,256,128);
    assert(real_paint && real_part && real_shift && real_paint->ribbon.positions==road->positions &&
        real_paint->mask.rg==painted->mask.rg && real_paint->mask.rg==real_part->mask.rg &&
        real_paint->mask.rg==real_shift->mask.rg && real_paint->ribbon.uv==real_shift->ribbon.uv &&
        !ForMeWorldRoadPaint::build(generated,oar_paint,sha,missing,0,769,256,128));
    checkPaint(real_paint->mask);
    const auto real_mips=ForMeWorldRoadPaint::buildMipChain(generated,oar_paint,sha,*frame,0,769,256,128);
    const auto real_mips_part=ForMeWorldRoadPaint::buildMipChain(generated,oar_paint,sha,*frame,100,200,256,128);
    const auto real_mips_shift=ForMeWorldRoadPaint::buildMipChain(generated,oar_paint,sha,*rebased,0,769,256,128);
    assert(real_mips && real_mips_part && real_mips_shift && real_mips->ribbon.positions==road->positions &&
        !ForMeWorldRoadPaint::buildMipChain(generated,oar_paint,sha,missing,0,769,256,128));
    checkSameMips(mips->chain,real_mips->chain);checkSameMips(real_mips->chain,real_mips_part->chain);
    checkSameMips(real_mips->chain,real_mips_shift->chain);
    std::cout << "Pinned ROAD-COAST-01 original marking metadata + 256x128 linear RG coverage + 9 analytic mips, source interval/rebase PASS\n";
#endif
#ifdef ACTUAL_SHOULDERS
    assert(validShoulders(generated,oar_shoulders,sha));
    assert(!validShoulders(generated,oar_shoulders,"bad"));
    auto shoulder=projectShoulders(generated,oar_shoulders,sha,*frame,0,769);
    assert(shoulder && shoulder->left.section_count==769 && shoulder->right.section_count==769 &&
        shoulder->left.positions.size()==1540 && shoulder->right.positions.size()==1540 &&
        shoulder->left.indices.size()==4614 && shoulder->right.indices.size()==4614);
    for (std::size_t i=0;i<770;++i)
    {
        assert(shoulder->left.positions[2*i+1]==road->positions[2*i] &&
            shoulder->right.positions[2*i]==road->positions[2*i+1]);
        assert(shoulder->left.uv[2*i+1][1]==road->uv[2*i][1] &&
            shoulder->right.uv[2*i][1]==road->uv[2*i+1][1]);
    }
    const auto subsection=projectShoulders(generated,oar_shoulders,sha,*frame,100,200);
    assert(subsection && subsection->left.positions.front()==shoulder->left.positions[200] &&
        subsection->right.positions.back()==shoulder->right.positions[601]);
    const auto shifted_shoulders=projectShoulders(generated,oar_shoulders,sha,*rebased,0,769);
    assert(shifted_shoulders && shifted_shoulders->left.uv==shoulder->left.uv &&
        shifted_shoulders->right.indices==shoulder->right.indices);
    assert(!projectShoulders(generated,oar_shoulders,sha,missing,0,769));
    std::set<std::string> shoulder_tiles(shoulder->left.required_tiles.begin(),shoulder->left.required_tiles.end());
    shoulder_tiles.insert(shoulder->right.required_tiles.begin(),shoulder->right.required_tiles.end());
    assert((shoulder_tiles==std::set<std::string>{
        "T0005","T0006","T0105","T0106","T0205","T0305","T0405","T0505","T0605","T0705"}));
    auto missing_shoulder_only=*frame;
    std::erase_if(missing_shoulder_only.plan.selected,[](const auto& candidate){return candidate.tile.id=="T0106";});
    assert(project(generated,missing_shoulder_only,0,769) &&
        !projectShoulders(generated,oar_shoulders,sha,missing_shoulder_only,0,769));
    auto missing_conservative_corner=*frame;
    std::erase_if(missing_conservative_corner.plan.selected,[](const auto& candidate){return candidate.tile.id=="T0006";});
    // AABB coverage is deliberately more conservative than the nine RAW32
    // tiles sampled by OAR at the outer vertices.
    assert(project(generated,missing_conservative_corner,0,769) &&
        !projectShoulders(generated,oar_shoulders,sha,missing_conservative_corner,0,769));


    const auto sides_basis=projectAttributedShoulders(generated,oar_shoulders,sha,*frame,0,769);
    const auto partial_basis=projectAttributedShoulders(generated,oar_shoulders,sha,*frame,100,200);
    const auto rebase_basis=projectAttributedShoulders(generated,oar_shoulders,sha,*rebased,0,769);
    assert(sides_basis && partial_basis && rebase_basis &&
        sides_basis->left.positions==shoulder->left.positions && sides_basis->right.positions==shoulder->right.positions &&
        sides_basis->left.normals==rebase_basis->left.normals && sides_basis->left.tangents==rebase_basis->left.tangents &&
        sides_basis->right.normals==rebase_basis->right.normals && sides_basis->right.tangents==rebase_basis->right.tangents &&
        !projectAttributedShoulders(generated,oar_shoulders,sha,missing_shoulder_only,0,769));
    checkBasis(sides_basis->left,oar_left,oar_left_triangles);checkBasis(sides_basis->right,oar_right,oar_right_triangles);
    checkSlice(sides_basis->left,partial_basis->left);checkSlice(sides_basis->right,partial_basis->right);
    checkSlice(sides_basis->left,rebase_basis->left);checkSlice(sides_basis->right,rebase_basis->right);
    std::cout << "Pinned ROAD-COAST-01 shoulders: 1540 exact linked inner anchors / 3076 triangles, full/interval/rebase + 3080 source bases PASS\n";
#ifdef ACTUAL_MARKINGS
    const auto exact_corridor=typedCorridor(generated,oar_shoulders,oar_paint,sha,*frame,0,769);
    const auto part_corridor=typedCorridor(generated,oar_shoulders,oar_paint,sha,*frame,100,200);
    const auto shift_corridor=typedCorridor(generated,oar_shoulders,oar_paint,sha,*rebased,0,769);
    assert(exact_corridor && part_corridor && shift_corridor &&
        exact_corridor->ribbon.ribbon.positions.size()==1540 &&
        exact_corridor->shoulders.left.positions.size()==1540 && exact_corridor->shoulders.right.positions.size()==1540 &&
        exact_corridor->ribbon.ribbon.positions==road_basis->positions &&
        exact_corridor->shoulders.left.positions==sides_basis->left.positions &&
        exact_corridor->shoulders.right.positions==sides_basis->right.positions);
    checkSameMips(exact_corridor->ribbon.chain,part_corridor->ribbon.chain);
    checkSameMips(exact_corridor->ribbon.chain,shift_corridor->ribbon.chain);
    assert(!typedCorridor(generated,oar_shoulders,oar_paint,sha,missing_shoulder_only,0,769) &&
        !typedCorridor(generated,oar_shoulders,oar_paint,sha,missing_conservative_corner,0,769) &&
        !matchesFrame(exact_corridor->ribbon.ribbon,*rebased) &&
        !matchesFrame(exact_corridor->shoulders.left,*rebased));
    std::cout << "Exact three-source portable typed corridor composition + stale/missing-shoulder-only no-partial checks PASS (not native source factory)\n";
#endif
#endif
#endif
    std::cout << "Road ribbon and linked shoulders canonical topology, selected coverage, F32 orientation/UV, stale/rebase, max U16, opt-in source basis, linear RG paint mask + analytic mip chain PASS\n";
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
        if args.shoulders is not None:
            with args.shoulders.open('rb') as file:
                shoulder_bytes=file.read(1024*1024+1)
            assert len(shoulder_bytes)<=1024*1024
            assert hashlib.sha256(shoulder_bytes).hexdigest()=="899c5bf713a69e3c4cf734b6c45706430f322b50404c9a727582a82918a76ec3"
            sh=json.loads(shoulder_bytes)
            assert sh["source_strip_sha256"]==hashlib.sha256(data).hexdigest()
            assert sh["schema_version"]==1 and sh["road_id"]=="ROAD-COAST-01"
            assert sh["classification"]=="draft-road-shoulder-source-geometry"
            assert sh["coordinate_system"]==road["coordinate_system"] and sh["station_count"]==770
            assert sh["nominal_shoulder_width_m"]==3 and sh["authoring_max_offset_m"]==20
            for side in ("left","right"):
                raw=sh["sides"][side]
                assert len(raw["vertices"])==1540 and len(raw["triangles"])==1538
                rows=[]
                for v in raw["vertices"]:
                    if v["role"]=="road-inner":
                        suffix="ShoulderRole::RoadInner,"+str(v["road_vertex_index"])+",std::nullopt,std::nullopt"
                    else:
                        assert v["role"]=="terrain-outer"
                        suffix="ShoulderRole::TerrainOuter,std::nullopt,"+json.dumps(v["tile_id"])+","+repr(v["design_offset_m"])
                    rows.append("{{"+values(v["position_m"])+"},"+repr(v["chainage_m"])+","+suffix+"}")
                bridge+="const std::vector<ShoulderVertex> oar_"+side+"{"+",\n".join(rows)+"};\n"
                bridge+="const std::vector<Triangle> oar_"+side+"_triangles{"+",\n".join("{"+values(v)+"}" for v in raw["triangles"])+"};\n"
            bridge+=("const Shoulders oar_shoulders{1,"+json.dumps(sh["road_id"])+","+json.dumps(sh["classification"])+","
                     +json.dumps(sh["coordinate_system"])+","+json.dumps(sh["source_strip_sha256"])+",3,20,"
                     +repr(sh["max_abs_design_offset_m"])+",770,{oar_left,oar_left_triangles},{oar_right,oar_right_triangles}};\n#define ACTUAL_SHOULDERS\n")
        if args.asphalt is not None:
            with args.asphalt.open('rb') as f:
                asphalt_bytes=f.read(1024*1024+1)
            assert len(asphalt_bytes)<=1024*1024
            assert hashlib.sha256(asphalt_bytes).hexdigest()=="c7b928a01285118fbb3a381b94f30e01cd46c557c309491ca0007005840553fe"
            asphalt=json.loads(asphalt_bytes)
            assert asphalt['source_road_sha256']==hashlib.sha256(data).hexdigest()
            assert asphalt['source_material_manifest_sha256']=="0edf6556b27238e48406a61e106887304d40eabcedb2eba04c8ca7b4e488671f"
            assert len(asphalt['source_vertex_uv'])==1540
            bridge+='const std::vector<Pair> oar_asphalt_uv{'+','.join('{'+values(v)+'}' for v in asphalt['source_vertex_uv'])+'};\n'
            bridge+=('const Asphalt::Binding oar_asphalt{'+str(asphalt['schema_version'])+','+
                     ','.join(json.dumps(asphalt[k]) for k in ('classification','road_id','coordinate_system','material_id','material_manifest_path','uv_convention','source_road_sha256','source_material_manifest_sha256'))+
                     ',{'+values(asphalt['texture_repeat_m'])+'},'+str(asphalt['parent_vertex_count'])+','+str(asphalt['parent_triangle_count'])+','+
                     repr(asphalt['transverse_width_min_m'])+','+repr(asphalt['transverse_width_max_m'])+',oar_asphalt_uv};\n#define ACTUAL_ASPHALT\n')
        if args.markings is not None:
            with args.markings.open("rb") as f:
                paint_bytes=f.read(4*1024*1024+1)
            assert len(paint_bytes)==3412512
            assert hashlib.sha256(paint_bytes).hexdigest()=="c26367a54b3b349b3c73d4d7916cce115a8dd7fe0af9d9a9ffcbc8755b1d6991"
            markings=json.loads(paint_bytes)
            assert markings["source_strip_sha256"]==hashlib.sha256(data).hexdigest()
            assert markings["source_face_count"]==len(road["triangles"]) and markings["surface_count"]==3
            assert len(markings["surfaces"])==3 and markings["vertex_count"]==26208 and markings["triangle_count"]==8736
            expected=[("left-accent","FORME-ROAD-EDGE-PAINT",.045,.055,None,None),
                      ("centre-accent","FORME-ROAD-CENTRE-PAINT",.495,.505,4,10),
                      ("right-accent","FORME-ROAD-EDGE-PAINT",.945,.955,None,None)]
            total_length=road["vertices"][-1]["uv"][1]
            bands=[]
            def optional(v):
                return "std::nullopt" if v is None else repr(v)
            for surface,contract in zip(markings["surfaces"],expected):
                name,material,low,high,on,period=contract
                assert (surface["id"],surface["material_id"],*surface["u_bounds"],
                        surface["dash_on_m"],surface["dash_period_m"])==contract
                area_list=[]
                for triangle in surface["triangles"]:
                    a,b,c=(surface["vertices"][i]["uv"] for i in triangle)
                    area=((b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0]))/2
                    assert area>0 and all(low-1e-12<=p[0]<=high+1e-12 for p in (a,b,c))
                    if period is not None:
                        # One closed on-window contains the triangle (at exact
                        # boundaries, adjacent off windows have zero area).
                        phase=math.floor(min(p[1] for p in (a,b,c))/period)
                        assert max(p[1] for p in (a,b,c))<=phase*period+on+1e-10
                    area_list.append(area)
                cycles=math.floor(total_length/period) if period else 0
                on_length=(cycles*on+min(on,total_length-cycles*period)) if period else total_length
                assert math.isclose(math.fsum(area_list),on_length*(high-low),rel_tol=1e-10,abs_tol=1e-9)
                assert math.isclose(math.fsum(area_list),surface["uv_area"],rel_tol=1e-10,abs_tol=1e-9)
                bands.append("ForMeWorldRoadPaint::Band{"+json.dumps(surface["id"])+","+json.dumps(surface["material_id"])+
                             ",{"+values(surface["u_bounds"])+"},"+optional(surface["dash_on_m"])+","+optional(surface["dash_period_m"])+"}")
            bridge+=("const ForMeWorldRoadPaint::Profile oar_paint{"+str(markings["schema_version"])+","+
                     ",".join(json.dumps(markings[k]) for k in ("classification","road_id","coordinate_system","source_strip_sha256"))+
                     ","+str(markings["source_face_count"])+","+str(markings["surface_count"])+",{"+",".join(bands)+"}};\n#define ACTUAL_MARKINGS\n")
            print("Pinned OAR marking UV areas and authored bands verified on 8736 triangles")
        fixture=fixture.replace("int main(int argc,char** argv)",bridge+"\n#define ACTUAL_OAR\nint main(int argc,char** argv)")
    cpp=root/"road.cpp";binary=root/"road"
    cpp.write_text(fixture)
    subprocess.run(["c++","-std=c++20","-Wall","-Wextra","-Werror","-I",str(VIEW),str(cpp),"-o",str(binary)],check=True)
    mask_file=root/"paint-mask.rg8"
    mip_file=root/"paint-mips.rg8"
    subprocess.run([str(binary),str(mask_file),str(mip_file)],check=True)
    mask_bytes=mask_file.read_bytes()
    assert len(mask_bytes)==65536
    # Independent rational pixel-box integration with exact Fraction arithmetic.
    def overlap(a,b,low,high):
        return max(Fraction(0),min(b,high)-max(a,low))
    expected_chain=bytearray()
    w,h=256,128
    while True:
        for y in range(h):
            c,d=Fraction(y,h),Fraction(y+1,h)
            dash=h*overlap(c,d,Fraction(0),Fraction(4,10))
            for x in range(w):
                a,b=Fraction(x,w),Fraction(x+1,w)
                r=w*(overlap(a,b,Fraction(45,1000),Fraction(55,1000))+
                     overlap(a,b,Fraction(945,1000),Fraction(955,1000)))
                g=w*dash*overlap(a,b,Fraction(495,1000),Fraction(505,1000))
                expected_chain.extend((int(r*255+Fraction(1,2)),int(g*255+Fraction(1,2))))
        if w==h==1:
            break
        w,h=max(1,w//2),max(1,h//2)
    expected_mask=expected_chain[:65536]
    mip_bytes=mip_file.read_bytes()
    assert len(mip_bytes)==87382 and mip_bytes==expected_chain
    assert hashlib.sha256(mip_bytes).hexdigest()=="d080dc82ceeddd925fbf2f7f5fc3d45fa19626ec78e3acd87ababec12d2829df"
    print("Actual C++ 256x128..1x1 analytic 9-level RG8 chain: 87382 bytes, exact per-level Fraction + SHA-256 PASS")
    assert mask_bytes==expected_mask
    assert hashlib.sha256(mask_bytes).hexdigest()=="896d22202f717bd1c23748c087c5edf15ded52189e4ff02e221cdb5607f2bd3d"
    print("Actual C++ 256x128 RG8 mask: 65536 bytes, exact SHA-256 PASS")
