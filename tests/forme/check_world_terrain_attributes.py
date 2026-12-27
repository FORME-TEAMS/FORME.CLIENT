#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""CPU terrain normals/world-repeat UV; explicit neighbor source samples."""
import argparse
import hashlib
from pathlib import Path
import subprocess
import tempfile

ROOT=Path(__file__).resolve().parents[2]
VIEW=ROOT/"indra/newview"
assert "formeworldterrainattributes.h" in (VIEW/"CMakeLists.txt").read_text()
fixture=r'''
#include "formeworldterrainattributes.h"
#include <cassert>
#include <iostream>
using namespace ForMeWorldTerrainAttributes;
using namespace ForMeWorldPackageIndex;
using ForMeWorldTerrain::Heightfield;
using ForMeWorldFrame::Controller;
using ForMeWorldFrame::Inputs;
Index indexFor()
{
    Manifest m{1,"forme.world.base","FORME-WORLD-MAIN","0.1.0","source-bootstrap",
        "metre","right-handed",{"east","north","up"},{0,0,0},"FORME_WORLD_LOCAL_ZERO",true,10000,
        "camera-relative-render-origin; preserve authoritative global coordinates",
        {0,0,0},{8192,8192,1200},{8192,8192,1200},{},{}};
    Spatial s{1,m.world_id,"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP",1024,{}};
    for (auto xy:std::array<std::pair<int,int>,6>{{{0,0},{1,0},{0,1},{1,1},{2,1},{3,1}}})
    {
        std::string id="T0000"; id[2]=static_cast<char>('0'+xy.second); id[4]=static_cast<char>('0'+xy.first);
        const double x=xy.first*1024.0,y=xy.second*1024.0;
        m.tiles.push_back({id,xy.first,xy.second,{x,y},{1024,1024},"blockout",std::nullopt});
        s.tiles.push_back({id,xy.first,xy.second,{x,y,x+1024,y+1024},"blockout",std::nullopt});
    }
    auto index=Index::build(m,s); assert(index);return *index;
}
std::vector<std::byte> terrain(int tile_x,int tile_y,bool plane=false)
{
    constexpr std::size_t n=256;
    std::vector<std::byte> bytes(n*n*4);
    for (std::size_t row=0;row<n;++row)
        for (std::size_t col=0;col<n;++col)
        {
            const double x=tile_x*255.0+col,y=tile_y*255.0+row;
            const float height=static_cast<float>(plane ? 100+x*.125+y*.25 : 100+x*x/1024+y*y/2048);
            const auto bits=std::bit_cast<std::uint32_t>(height);
            for (unsigned k=0;k<4;++k) bytes[4*(row*n+col)+k]=static_cast<std::byte>((bits>>(8*k))&255u);
        }
    return bytes;
}
struct EdgeData
{
    std::string id;
    std::size_t resolution,stride;
    std::vector<GlobalPosition> shared,inward;
    EdgeSamples view() const { return {id,resolution,stride,shared,inward}; }
};
// Direction is the neighbor's border facing the current tile.
EdgeData edgeData(const Mesh& mesh,Edge edge)
{
    const std::size_t side=mesh.source_axis.size();
    EdgeData data{mesh.tile_id,mesh.source_axis.back()+1,mesh.stride,{},{}};
    for (std::size_t n=0;n<side;++n)
    {
        std::size_t row=n,col=0,inrow=n,incol=1;
        if (edge==Edge::East) {col=side-1;incol=side-2;}
        else if (edge==Edge::South) {row=0;col=n;inrow=1;incol=n;}
        else if (edge==Edge::North) {row=side-1;col=n;inrow=side-2;incol=n;}
        data.shared.push_back(mesh.vertices[row*side+col]);
        data.inward.push_back(mesh.vertices[inrow*side+incol]);
    }
    return data;
}
void unit(const Normal& n)
{
    assert(n[2]>0 && std::abs(std::hypot(static_cast<double>(n[0]),static_cast<double>(n[1]),static_cast<double>(n[2]))-1)<1e-6);
}
void basis(const Normal& n,const Tangent& t)
{
    unit(n);
    assert(t[0]>0 && t[1]==0 && t[3]==1);
    const double nx=n[0],ny=n[1],nz=n[2],tx=t[0],tz=t[2];
    assert(std::abs(std::hypot(tx,tz)-1)<1e-6 && std::abs(nx*tx+nz*tz)<1e-6);
    const double bx=ny*tz,by=nz*tx-nx*tz,bz=-ny*tx;
    assert(by>0 && std::abs(std::hypot(bx,by,bz)-1)<2e-6);
}
void sharedEast(const AttributedPacket& west,const AttributedPacket& east,std::size_t side)
{
    assert(west.attributes.size()==1 && east.attributes.size()==1);
    for (std::size_t row=0;row<side;++row)
    {
        const auto a=row*side+side-1,b=row*side;
        assert(west.attributes[0].normals[a]==east.attributes[0].normals[b]);
        assert(west.attributes[0].tangents[a]==east.attributes[0].tangents[b]);
        assert(west.attributes[0].world_uv[a]==east.attributes[0].world_uv[b]);
        basis(west.attributes[0].normals[a],west.attributes[0].tangents[a]);
    }
}
int main(int argc,char**)
{
    const auto index=indexFor();
    Controller controller; const auto session=controller.attach("attributes",index.identity(),index); assert(session);
    Inputs input{{512,512,50},{0,0},0,8192,8192,6,{}};
    assert(controller.update(*session,1,input)); const auto frame=controller.snapshot(); assert(frame);
    const UvProfile profile{{0,0},4};
    const auto flat=Detail::eastTangent({0,0,1});
    assert((flat && *flat==Tangent{1,0,0,1}));
    const Normal steep{0.9999995f,0,.001f};
    const auto steep_tangent=Detail::eastTangent(steep); assert(steep_tangent); basis(steep,*steep_tangent);
    const Normal tilted{.6f,0,.8f};
    const auto tilted_tangent=Detail::eastTangent(tilted); assert(tilted_tangent); basis(tilted,*tilted_tangent);
    const float nan=std::numeric_limits<float>::quiet_NaN(),inf=std::numeric_limits<float>::infinity();
    for (const Normal& invalid:std::array<Normal,6>{{{0,0,0},{0,0,-1},{0,0,2},{1,0,0},{nan,0,1},{0,inf,1}}})
        assert(!Detail::eastTangent(invalid));
    const auto field=Heightfield::decode(index,"T0000",256,terrain(0,0));
    const auto east_field=Heightfield::decode(index,"T0001",256,terrain(1,0));
    const auto north_field=Heightfield::decode(index,"T0100",256,terrain(0,1));
    const auto ne_field=Heightfield::decode(index,"T0101",256,terrain(1,1));
    assert(field && east_field && north_field && ne_field);
    const auto mesh=field->mesh(16), east=east_field->mesh(16), north=north_field->mesh(16), ne=ne_field->mesh(16);
    assert(mesh && east && north && ne && mesh->source_axis.size()==17);
    const auto east_edge=edgeData(*east,Edge::West), north_edge=edgeData(*north,Edge::South);
    const auto west_edge=edgeData(*mesh,Edge::East), ne_edge=edgeData(*ne,Edge::South);
    Neighbors neighbors{}, east_neighbors{};
    neighbors[1]=east_edge.view(); neighbors[3]=north_edge.view();
    east_neighbors[0]=west_edge.view(); east_neighbors[3]=ne_edge.view();
    const auto left=build(*mesh,*frame,profile,neighbors), right=build(*east,*frame,profile,east_neighbors);
    assert(left && right && !left->runtimeReady() && left->neighbor_used[1] && left->neighbor_used[3]);
    assert(ForMeWorldTerrainProjection::matchesFrame(left->projection,*frame));
    sharedEast(*left,*right,17); // includes corner where both east/north samples are explicit
    const auto one_sided=build(*mesh,*frame,profile); assert(one_sided && !one_sided->neighbor_used[1]);
    assert(one_sided->attributes[0].normals[8*17+16]!=left->attributes[0].normals[8*17+16]);
    assert((left->attributes[0].world_uv.back()==WorldUv{256,256}));
    assert(left->attributes[0].normals.size()==left->attributes[0].tangents.size());
    for (std::size_t n=0;n<left->attributes[0].normals.size();++n)
        basis(left->attributes[0].normals[n],left->attributes[0].tangents[n]);
    const auto planar=Heightfield::decode(index,"T0000",256,terrain(0,0,true)); assert(planar);
    const auto plane_mesh=planar->mesh(16); assert(plane_mesh);
    const auto plane=build(*plane_mesh,*frame,profile); assert(plane);
    const double sx=.125/(1024.0/255),sy=.25/(1024.0/255),length=std::hypot(sx,sy,1.0);
    const double tangent_length=std::hypot(1.0,sx);
    for (std::size_t i=0;i<plane->attributes[0].normals.size();++i)
    {
        const auto& n=plane->attributes[0].normals[i]; const auto& t=plane->attributes[0].tangents[i];
        basis(n,t); assert(std::abs(n[0]+sx/length)<1e-6 && std::abs(n[1]+sy/length)<1e-6 && std::abs(n[2]-1/length)<1e-6);
        assert(std::abs(t[0]-1/tangent_length)<1e-6 && std::abs(t[2]-sx/tangent_length)<1e-6);
    }
    auto invalid=neighbors; invalid[1]->neighbor_id="T0002"; assert(!build(*mesh,*frame,profile,invalid));
    invalid=neighbors; invalid[1]->stride=17; assert(!build(*mesh,*frame,profile,invalid));
    invalid=neighbors; invalid[1]->resolution=1024; assert(!build(*mesh,*frame,profile,invalid));
    auto bad=east_edge; bad.shared[0][2]+=1; invalid=neighbors; invalid[1]=bad.view(); assert(!build(*mesh,*frame,profile,invalid));
    bad=east_edge; bad.inward[0][0]+=1; invalid[1]=bad.view(); assert(!build(*mesh,*frame,profile,invalid));
    bad=east_edge; bad.inward[0][2]=std::numeric_limits<double>::infinity(); invalid[1]=bad.view(); assert(!build(*mesh,*frame,profile,invalid));
    invalid=neighbors; invalid[1]->shared=invalid[1]->shared.first(16); assert(!build(*mesh,*frame,profile,invalid));
    assert(!build(*mesh,*frame,{{0,0},0}) && !build(*mesh,*frame,{{0,0},-1}));
    assert(!build(*mesh,*frame,{{1e12,0},4})); // UV collapse, independent of render origin
    assert(!build(*mesh,*frame,{{0,0},std::numeric_limits<double>::quiet_NaN()}));
    const auto full=field->mesh(1); assert(full);
    const auto split=build(*full,*frame,profile); assert(split && split->attributes.size()==4);
    const auto& a=split->projection.batches[0]; const auto& b=split->projection.batches[1];
    for (std::size_t row=0;row<a.rows;++row)
    {
        assert(split->attributes[0].normals[row*a.columns+a.columns-1]==split->attributes[1].normals[row*b.columns]);
        assert(split->attributes[0].tangents[row*a.columns+a.columns-1]==split->attributes[1].tangents[row*b.columns]);
        assert(split->attributes[0].world_uv[row*a.columns+a.columns-1]==split->attributes[1].world_uv[row*b.columns]);
    }
    input.camera={13000,512,50}; input.enter_radius=20000;input.exit_radius=20000;
    assert(controller.update(*session,2,input)); const auto rebased=controller.snapshot();
    const auto stable=build(*mesh,*rebased,profile,neighbors); assert(stable);
    assert(stable->attributes[0].normals==left->attributes[0].normals && stable->attributes[0].tangents==left->attributes[0].tangents && stable->attributes[0].world_uv==left->attributes[0].world_uv);
    assert(!ForMeWorldTerrainProjection::matchesFrame(left->projection,*rebased));
    if (argc==2)
    {
        std::vector<std::byte> raw1(4194304),raw2(4194304);
        std::cin.read(reinterpret_cast<char*>(raw1.data()),static_cast<std::streamsize>(raw1.size()));
        assert(std::cin.gcount()==static_cast<std::streamsize>(raw1.size()));
        std::cin.read(reinterpret_cast<char*>(raw2.data()),static_cast<std::streamsize>(raw2.size()));
        assert(std::cin.gcount()==static_cast<std::streamsize>(raw2.size()) && std::cin.peek()==std::char_traits<char>::eof());
        const auto h1=Heightfield::decode(index,"T0102",1024,raw1),h2=Heightfield::decode(index,"T0103",1024,raw2); assert(h1&&h2);
        const auto m1=h1->mesh(64),m2=h2->mesh(64); assert(m1&&m2);
        const auto e1=edgeData(*m1,Edge::East),e2=edgeData(*m2,Edge::West);
        Neighbors n1{},n2{}; n1[1]=e2.view();n2[0]=e1.view();
        const auto p1=build(*m1,*frame,profile,n1),p2=build(*m2,*frame,profile,n2); assert(p1&&p2);
        sharedEast(*p1,*p2,m1->source_axis.size());
        std::cout << "Pinned generated T0102/T0103 seam normals, tangents and world UV PASS\n";
    }
    std::cout << "Terrain attributes: finite unit normals/tangent basis, explicit corner/seam, UV and chunk/rebase stability PASS\n";
}
'''
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument("--t0102-raw32",type=Path)
parser.add_argument("--t0103-raw32",type=Path)
args=parser.parse_args()
if (args.t0102_raw32 is None)!=(args.t0103_raw32 is None):
    raise RuntimeError("Both explicit generated RAW32 seam artifacts are required")
raw=None
if args.t0102_raw32 is not None:
    def pinned(path,expected):
        if path.is_symlink() or not path.is_file() or path.stat().st_size!=4194304:
            raise RuntimeError("Not the expected generated RAW32 fixture")
        data=path.read_bytes()
        if hashlib.sha256(data).hexdigest()!=expected:
            raise RuntimeError("Generated RAW32 seam SHA-256 mismatch")
        return data
    raw=pinned(args.t0102_raw32,"e98c0b505c4b1cb6a5bdef49b0466e2f3a073b715d856f435d3d4db952e58cce")+pinned(args.t0103_raw32,"c2808506b0a98f87c0b5bed94aa7499e69ef752f035bbaffd96587bad7e9f277")
with tempfile.TemporaryDirectory() as d:
    cpp=Path(d)/"attributes.cpp"; binary=Path(d)/"attributes"
    cpp.write_text(fixture)
    subprocess.run(["c++","-std=c++20","-Wall","-Wextra","-Werror","-I",str(VIEW),str(cpp),"-o",str(binary)],check=True)
    command=[str(binary)]
    if raw is not None: command.append("actual-generated-seam")
    subprocess.run(command,input=raw,check=True,timeout=60)
