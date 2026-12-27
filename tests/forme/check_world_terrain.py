#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Supplied RAW32 and bounded deterministic terrain source mesh checks."""
import argparse
import hashlib
from pathlib import Path
import subprocess
import tempfile

ROOT=Path(__file__).resolve().parents[2]
VIEW=ROOT/"indra/newview"
assert "formeworldterrain.h" in (VIEW/"CMakeLists.txt").read_text()
fixture=r'''
#include "formeworldterrain.h"
#include <cassert>
#include <iostream>
using namespace ForMeWorldTerrain;
using namespace ForMeWorldPackageIndex;
Index indexFor(double low=0, std::uint64_t size=1024)
{
    const double t=static_cast<double>(size);
    Manifest m{1,"forme.world.base","FORME-WORLD-MAIN","0.1.0","source-bootstrap",
        "metre","right-handed",{"east","north","up"},{0,0,0},"FORME_WORLD_LOCAL_ZERO",true,10000,
        "camera-relative-render-origin; preserve authoritative global coordinates",
        {0,0,low},{8192,8192,1200},{8192,8192,1200-low},{},
        {{"T0000",0,0,{0,0},{t,t},"blockout",std::nullopt},
         {"T0001",1,0,{t,0},{t,t},"blockout",std::nullopt},
         {"T0102",2,1,{2*t,t},{t,t},"blockout",std::nullopt}}};
    Spatial s{1,m.world_id,"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP",size,
        {{"T0000",0,0,{0,0,t,t},"blockout",std::nullopt},
         {"T0001",1,0,{t,0,2*t,t},"blockout",std::nullopt},
         {"T0102",2,1,{2*t,t,3*t,2*t},"blockout",std::nullopt}}};
    auto index=Index::build(m,s); assert(index);return *index;
}
void encode(std::vector<std::byte>& bytes,std::size_t sample,float value)
{
    const auto bits=std::bit_cast<std::uint32_t>(value);
    for (unsigned k=0;k<4;++k) bytes[4*sample+k]=static_cast<std::byte>((bits>>(8*k))&255u);
}
std::vector<std::byte> gradient(std::size_t size,int tile_x)
{
    std::vector<std::byte> bytes(size*size*4);
    for (std::size_t row=0;row<size;++row)
        for (std::size_t col=0;col<size;++col)
            encode(bytes,row*size+col,static_cast<float>(tile_x*(size-1)+col+2*row));
    return bytes;
}
int main(int argc,char**)
{
    const auto index=indexFor();
    assert((index.worldBounds().second==GlobalPosition{8192,8192,1200}));
    auto bytes=gradient(256,0);
    auto tile=Heightfield::decode(index,"T0000",256,bytes);
    assert(tile && tile->resolution()==256 && tile->tile().id=="T0000");
    assert(tile->sample(0,0)==0 && tile->sample(0,1)==1 && tile->sample(1,0)==2 && tile->sample(255,255)==765);
    assert(!tile->sample(256,0) && !tile->sample(0,256));
    assert(!Heightfield::decode(index,"T9999",256,bytes));
    assert(!Heightfield::decode(indexFor(0,512),"T0000",256,bytes));
    assert(!Heightfield::decode(index,"T0000",255,bytes) && !Heightfield::decode(index,"T0000",4097,bytes));
    assert(!Heightfield::decode(index,"T0000",256,std::span{bytes}.first(bytes.size()-1)));
    auto extra=bytes; extra.push_back(std::byte{}); assert(!Heightfield::decode(index,"T0000",256,extra));
    for (float invalid:{std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::infinity(),-std::numeric_limits<float>::infinity(),-1.f,1201.f})
    {
        extra=bytes; encode(extra,17,invalid); assert(!Heightfield::decode(index,"T0000",256,extra));
    }
    auto signed_bytes=bytes; encode(signed_bytes,0,-12.5f);
    assert(signed_bytes[0]==std::byte{0} && signed_bytes[1]==std::byte{0} && signed_bytes[2]==std::byte{0x48} && signed_bytes[3]==std::byte{0xc1});
    auto signed_tile=Heightfield::decode(indexFor(-100),"T0000",256,signed_bytes);
    assert(signed_tile && signed_tile->sample(0,0)==-12.5f);
    assert(!Heightfield::decode(index,"T0000",256,signed_bytes));
    auto moved=std::move(*signed_tile);
    assert(moved.sample(0,0)==-12.5f);
    auto mesh=tile->mesh(16);
    assert(mesh && !mesh->runtimeReady() && mesh->source_axis.size()==17 && mesh->source_axis.back()==255);
    assert(mesh->vertices.size()==17*17 && mesh->indices.size()==6*16*16);
    assert((mesh->vertices.front()==GlobalPosition{0,0,0} && mesh->vertices.back()==GlobalPosition{1024,1024,765}));
    assert((std::vector<std::uint32_t>(mesh->indices.begin(),mesh->indices.begin()+6)==std::vector<std::uint32_t>{0,1,17,1,18,17}));
    for (std::size_t i=0;i<mesh->indices.size();i+=3)
    {
        const auto& a=mesh->vertices[mesh->indices[i]], &b=mesh->vertices[mesh->indices[i+1]], &c=mesh->vertices[mesh->indices[i+2]];
        assert((b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0])>0);
    }
    auto east=Heightfield::decode(index,"T0001",256,gradient(256,1));
    assert(east); auto east_mesh=east->mesh(16); assert(east_mesh);
    for (std::size_t row=0;row<17;++row) assert(mesh->vertices[row*17+16]==east_mesh->vertices[row*17]);
    assert(!tile->mesh(0) && !tile->mesh(256));
    auto full=tile->mesh(1); assert(full && full->vertices.size()==65536 && full->indices.size()==6*255*255);
    std::vector<std::byte> zeros(4096u*4096u*4u);
    auto big=Heightfield::decode(index,"T0000",4096,zeros);
    assert(big && !big->mesh(1) && !big->mesh(4));
    auto coarse=big->mesh(257); assert(coarse && coarse->source_axis.back()==4095);
    assert((coarse->vertices.back()==GlobalPosition{1024,1024,0}));
    if (argc==2)
    {
        std::vector<std::byte> oar(1024u*1024u*4u);
        std::cin.read(reinterpret_cast<char*>(oar.data()),static_cast<std::streamsize>(oar.size()));
        assert(std::cin.gcount()==static_cast<std::streamsize>(oar.size()) && std::cin.peek()==std::char_traits<char>::eof());
        const auto actual=Heightfield::decode(index,"T0102",1024,oar); assert(actual);
        const auto lod=actual->mesh(256); assert(lod && lod->source_axis.size()==5 && lod->source_axis.back()==1023);
        assert((lod->vertices.front()==GlobalPosition{2048,1024,*actual->sample(0,0)}));
        assert((lod->vertices.back()==GlobalPosition{3072,2048,*actual->sample(1023,1023)}));
        std::cout << "Pinned generated OAR T0102 RAW32 and source LOD PASS\n";
    }
    std::cout << "RAW32 LE decode, finite bounds, same-LOD seam, winding and mesh limits PASS\n";
}
'''
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument("--t0102-raw32",type=Path,help="explicit generated OAR T0102 test artifact only")
args=parser.parse_args()
raw=None
if args.t0102_raw32 is not None:
    path=args.t0102_raw32
    if path.is_symlink() or not path.is_file() or path.stat().st_size!=4194304:
        raise RuntimeError("Not the expected generated T0102 RAW32 fixture")
    raw=path.read_bytes()
    if hashlib.sha256(raw).hexdigest()!="e98c0b505c4b1cb6a5bdef49b0466e2f3a073b715d856f435d3d4db952e58cce":
        raise RuntimeError("Generated T0102 fixture SHA-256 mismatch")
with tempfile.TemporaryDirectory() as d:
    cpp=Path(d)/"terrain.cpp"; binary=Path(d)/"terrain"
    cpp.write_text(fixture)
    subprocess.run(["c++","-std=c++20","-Wall","-Wextra","-Werror","-I",str(VIEW),str(cpp),"-o",str(binary)],check=True)
    command=[str(binary)]
    if raw is not None: command.append("actual-generated-fixture")
    subprocess.run(command,input=raw,check=True,timeout=60)
