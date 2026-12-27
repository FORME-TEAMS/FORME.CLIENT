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
parser.add_argument("--shoulders",type=Path)

args=parser.parse_args()
if args.shoulders is not None and args.coast_strip is None:
    parser.error("--shoulders requires --coast-strip")
fixture=r'''
#include "formeworldroadprojection.h"
#include <bit>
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
    assert(!projectShoulders(source,shbad,sha,*frame,0,2) && !projectAttributedShoulders(source,shbad,sha,*frame,0,2));
    shbad=shoulders;shbad.max_abs_design_offset_m=0;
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
#ifdef ACTUAL_SHOULDERS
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
#endif
#endif
    std::cout << "Road ribbon and linked shoulders canonical topology, selected coverage, F32 orientation/UV, stale/rebase, max U16 and opt-in source basis PASS\n";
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
        fixture=fixture.replace("int main()",bridge+"\n#define ACTUAL_OAR\nint main()")
    cpp=root/"road.cpp";binary=root/"road"
    cpp.write_text(fixture)
    subprocess.run(["c++","-std=c++20","-Wall","-Wextra","-Werror","-I",str(VIEW),str(cpp),"-o",str(binary)],check=True)
    subprocess.run([str(binary)],check=True)
