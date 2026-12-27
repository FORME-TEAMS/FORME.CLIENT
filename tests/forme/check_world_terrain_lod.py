#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Nested terrain LOD source seam conformance, without renderer or GL."""
import argparse
import hashlib
from pathlib import Path
import subprocess
import tempfile

ROOT=Path(__file__).resolve().parents[2]
VIEW=ROOT/"indra/newview"
assert "formeworldterrainlod.h" in (VIEW/"CMakeLists.txt").read_text()
fixture=r'''
#include "formeworldterrainlod.h"
#include "formeworldterrainattributes.h"
#include <cassert>
#include <iostream>
using namespace ForMeWorldTerrainLod;
using namespace ForMeWorldPackageIndex;

Index indexFor()
{
    Manifest m{1,"forme.world.base","FORME-WORLD-MAIN","0.1.0","source-bootstrap",
        "metre","right-handed",{"east","north","up"},{0,0,0},"FORME_WORLD_LOCAL_ZERO",true,10000,
        "camera-relative-render-origin; preserve authoritative global coordinates",
        {0,0,0},{8192,8192,1200},{8192,8192,1200},{},{}};
    Spatial s{1,m.world_id,"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP",1024,{}};
    for (int y=0;y<3;++y)
        for (int x=0;x<4;++x)
        {
            std::string id="T0000"; id[2]=static_cast<char>('0'+y);id[4]=static_cast<char>('0'+x);
            const double a=x*1024.0,b=y*1024.0;
            m.tiles.push_back({id,x,y,{a,b},{1024,1024},"blockout",std::nullopt});
            s.tiles.push_back({id,x,y,{a,b,a+1024,b+1024},"blockout",std::nullopt});
        }
    auto index=Index::build(m,s); assert(index);return *index;
}
void encode(std::vector<std::byte>& bytes,std::size_t sample,float value)
{
    const auto bits=std::bit_cast<std::uint32_t>(value);
    for (unsigned k=0;k<4;++k) bytes[4*sample+k]=static_cast<std::byte>((bits>>(8*k))&255u);
}
std::vector<std::byte> terrain(int x,int y,std::size_t n=256)
{
    std::vector<std::byte> raw(n*n*4);
    for (std::size_t r=0;r<n;++r)
        for (std::size_t c=0;c<n;++c)
        {
            const double gx=x*255.0+255.0*c/(n-1),gy=y*255.0+255.0*r/(n-1);
            encode(raw,r*n+c,static_cast<float>(100+gx*gx/2048+gy*gy/4096));
        }
    return raw;
}
std::size_t vertex(const Mesh& mesh,Edge edge,std::size_t n)
{
    const auto side=mesh.source_axis.size();
    if (edge==Edge::West) return n*side;
    if (edge==Edge::East) return n*side+side-1;
    if (edge==Edge::South) return n;
    return (side-1)*side+n;
}
Edge opposite(Edge edge)
{
    switch(edge)
    {
    case Edge::West: return Edge::East;
    case Edge::East: return Edge::West;
    case Edge::South: return Edge::North;
    case Edge::North: return Edge::South;
    }
    assert(false); return Edge::West;
}
void compareCoarseEdge(const Mesh& fine,const Mesh& coarse,Edge edge)
{
    const std::size_t axis=(edge==Edge::West || edge==Edge::East) ? 1 : 0;
    const auto other=opposite(edge);
    for (std::size_t n=0;n<fine.source_axis.size();++n)
    {
        const auto i=fine.source_axis[n];
        auto upper=std::lower_bound(coarse.source_axis.begin(),coarse.source_axis.end(),i);
        assert(upper!=coarse.source_axis.end());
        const auto hi=static_cast<std::size_t>(upper-coarse.source_axis.begin());
        const auto& p=fine.vertices[vertex(fine,edge,n)];
        const auto& b=coarse.vertices[vertex(coarse,other,hi)];
        if (*upper==i)
        {
            assert(p==b);
            continue;
        }
        assert(hi>0);
        const auto& a=coarse.vertices[vertex(coarse,other,hi-1)];
        const double f=(p[axis]-a[axis])/(b[axis]-a[axis]);
        assert(f>0 && f<1);
        assert(p[1-axis]==a[1-axis] && p[1-axis]==b[1-axis]);
        assert(std::abs(p[2]-(a[2]+(b[2]-a[2])*f))<1e-10);
    }
}
int main(int argc,char**)
{
    const auto index=indexFor();
    const auto field=Heightfield::decode(index,"T0101",256,terrain(1,1));
    const auto west=Heightfield::decode(index,"T0100",256,terrain(0,1));
    const auto east=Heightfield::decode(index,"T0102",256,terrain(2,1));
    const auto south=Heightfield::decode(index,"T0001",256,terrain(1,0));
    const auto north=Heightfield::decode(index,"T0201",256,terrain(1,2));
    assert(field && west && east && south && north);
    const auto raw=field->mesh(16);
    const auto wc=west->mesh(32),ec=east->mesh(64),sc=south->mesh(32),nc=north->mesh(64);
    assert(raw && wc && ec && sc && nc);
    Neighbors neighbors{};
    neighbors[0]=CoarseNeighbor{&*west,32};neighbors[1]=CoarseNeighbor{&*east,64};
    neighbors[2]=CoarseNeighbor{&*south,32};neighbors[3]=CoarseNeighbor{&*north,64};
    const auto adjusted=conform(*field,16,neighbors);
    assert(adjusted && !adjusted->runtimeReady());
    assert(adjusted->tile_id==raw->tile_id && adjusted->stride==raw->stride &&
        adjusted->source_axis==raw->source_axis && adjusted->indices==raw->indices);
    assert(raw->source_axis.back()==255 && raw->source_axis.size()==17);
    const auto side=raw->source_axis.size();
    std::size_t changed=0;
    for (std::size_t r=0;r<side;++r)
        for (std::size_t c=0;c<side;++c)
        {
            const auto& a=raw->vertices[r*side+c];
            const auto& b=adjusted->vertices[r*side+c];
            assert(a[0]==b[0] && a[1]==b[1]);
            if ((r>0 && r+1<side && c>0 && c+1<side) ||
                ((r==0 || r+1==side) && (c==0 || c+1==side))) assert(a==b);
            if (a[2]!=b[2]) ++changed;
        }
    assert(changed>0);
    compareCoarseEdge(*adjusted,*wc,Edge::West);
    compareCoarseEdge(*adjusted,*ec,Edge::East);
    compareCoarseEdge(*adjusted,*sc,Edge::South);
    compareCoarseEdge(*adjusted,*nc,Edge::North);
    const auto plain=conform(*field,16,{});
    assert(plain && plain->vertices==raw->vertices);
    assert(!conform(*field,0,neighbors));
    auto invalid=neighbors; invalid[1]=CoarseNeighbor{&*east,17};
    assert(!conform(*field,16,invalid));
    invalid=neighbors; invalid[1]=CoarseNeighbor{&*east,16};
    assert(!conform(*field,16,invalid));
    invalid=neighbors; invalid[1]=CoarseNeighbor{&*west,64};
    assert(!conform(*field,16,invalid));
    invalid=neighbors; invalid[1]=CoarseNeighbor{nullptr,64};
    assert(!conform(*field,16,invalid));
    auto changed_raw=terrain(2,1);
    // Mismatch at a RAW sample intentionally absent from both coarse and fine LOD.
    encode(changed_raw,7*256,777.f);
    const auto mismatch=Heightfield::decode(index,"T0102",256,changed_raw); assert(mismatch);
    invalid=neighbors; invalid[1]=CoarseNeighbor{&*mismatch,64};
    assert(!conform(*field,16,invalid));
    const auto different=Heightfield::decode(index,"T0102",512,terrain(2,1,512));assert(different);
    invalid=neighbors; invalid[1]=CoarseNeighbor{&*different,64};
    assert(!conform(*field,16,invalid));
    assert(field->mesh(16)->vertices==raw->vertices);
    // Canonical source conformance can traverse the existing frame-bound
    // CPU attribute pipeline using one-sided normals (no mixed-LOD normals claim).
    ForMeWorldFrame::Controller controller;
    const auto session=controller.attach("lod-seam",index.identity(),index);assert(session);
    ForMeWorldFrame::Inputs input{{1536,1536,50},{0,0},0,8192,8192,12,{}};
    assert(controller.update(*session,1,input));
    const auto frame=controller.snapshot();assert(frame);
    const auto attributes=ForMeWorldTerrainAttributes::build(*adjusted,*frame,{{0,0},4});
    assert(attributes && ForMeWorldTerrainProjection::matchesFrame(attributes->projection,*frame));
    assert(attributes->attributes.size()==1 && attributes->attributes[0].normals.size()==adjusted->vertices.size());
    if (argc==2)
    {
        std::vector<std::byte> one(4194304),two(4194304);
        std::cin.read(reinterpret_cast<char*>(one.data()),static_cast<std::streamsize>(one.size()));
        assert(std::cin.gcount()==static_cast<std::streamsize>(one.size()));
        std::cin.read(reinterpret_cast<char*>(two.data()),static_cast<std::streamsize>(two.size()));
        assert(std::cin.gcount()==static_cast<std::streamsize>(two.size()) && std::cin.peek()==std::char_traits<char>::eof());
        const auto f1=Heightfield::decode(index,"T0102",1024,one),f2=Heightfield::decode(index,"T0103",1024,two);
        assert(f1 && f2);
        Neighbors real{};real[1]=CoarseNeighbor{&*f2,64};
        const auto fine=conform(*f1,16,real),coarse=f2->mesh(64);
        assert(fine && coarse);
        compareCoarseEdge(*fine,*coarse,Edge::East);
        std::cout << "Pinned generated T0102/T0103 nested LOD edge PASS\n";
    }
    std::cout << "Nested LOD source conformance: four edges, anchors, rollback, interior, CPU pipeline PASS\n";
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
    cpp=Path(d)/"lod.cpp"; binary=Path(d)/"lod"
    cpp.write_text(fixture)
    subprocess.run(["c++","-std=c++20","-Wall","-Wextra","-Werror","-I",str(VIEW),str(cpp),"-o",str(binary)],check=True)
    command=[str(binary)]
    if raw is not None: command.append("actual-generated-seam")
    subprocess.run(command,input=raw,check=True,timeout=60)
