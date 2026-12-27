#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Opt-in fixed RAW32 source basis at reciprocal mixed-LOD anchors."""
from pathlib import Path
import subprocess
import tempfile

ROOT=Path(__file__).resolve().parents[2]
VIEW=ROOT/"indra/newview"
fixture=r'''
#include "formeworldterrainattributes.h"
#include <cassert>
#include <iostream>
using namespace ForMeWorldTerrainAttributes;
using namespace ForMeWorldPackageIndex;
using ForMeWorldTerrain::Heightfield;

Index indexFor()
{
    Manifest m{1,"forme.world.base","FORME-WORLD-MAIN","0.1.0","source-bootstrap",
        "metre","right-handed",{"east","north","up"},{0,0,0},"FORME_WORLD_LOCAL_ZERO",true,10000,
        "camera-relative-render-origin; preserve authoritative global coordinates",
        {0,0,0},{8192,8192,1200},{8192,8192,1200},{},{}};
    Spatial s{1,m.world_id,"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP",1024,{}};
    for (int y=0;y<2;++y)
        for (int x=0;x<2;++x)
        {
            std::string id="T0000";id[2]=static_cast<char>('0'+y);id[4]=static_cast<char>('0'+x);
            const double a=x*1024.0,b=y*1024.0;
            m.tiles.push_back({id,x,y,{a,b},{1024,1024},"blockout",std::nullopt});
            s.tiles.push_back({id,x,y,{a,b,a+1024,b+1024},"blockout",std::nullopt});
        }
    auto index=Index::build(m,s);assert(index);return *index;
}
void encode(std::vector<std::byte>& raw,std::size_t sample,float height)
{
    const auto bits=std::bit_cast<std::uint32_t>(height);
    for (unsigned k=0;k<4;++k) raw[4*sample+k]=static_cast<std::byte>((bits>>(8*k))&255u);
}
std::vector<std::byte> terrain(int x,int y)
{
    constexpr std::size_t n=256;
    std::vector<std::byte> raw(n*n*4);
    for (std::size_t r=0;r<n;++r)
        for (std::size_t c=0;c<n;++c)
        {
            const double gx=x*255.0+c,gy=y*255.0+r;
            encode(raw,r*n+c,static_cast<float>(100+gx*gx/2048+gy*gy/4096));
        }
    return raw;
}
void sameBasis(const AttributedPacket& a,std::size_t i,const AttributedPacket& b,std::size_t j)
{
    assert(a.attributes[0].normals[i]==b.attributes[0].normals[j]);
    assert(a.attributes[0].tangents[i]==b.attributes[0].tangents[j]);
    assert(a.attributes[0].world_uv[i]==b.attributes[0].world_uv[j]);
}
int main()
{
    const auto index=indexFor();
    ForMeWorldFrame::Controller controller;
    const auto session=controller.attach("raw-lod-basis",index.identity(),index);assert(session);
    ForMeWorldFrame::Inputs input{{512,512,50},{0,0},0,8192,8192,4,{}};
    assert(controller.update(*session,1,input));
    const auto frame=controller.snapshot();assert(frame);
    const auto west=Heightfield::decode(index,"T0000",256,terrain(0,0));
    const auto east=Heightfield::decode(index,"T0001",256,terrain(1,0));
    const auto north=Heightfield::decode(index,"T0100",256,terrain(0,1));
    const auto ne=Heightfield::decode(index,"T0101",256,terrain(1,1));
    assert(west && east && north && ne);
    const UvProfile profile{{17,42},4};
    RawLodNeighbors left{},right{};
    left[1]=RawLodNeighbor{&*east,64};left[3]=RawLodNeighbor{&*north,16};
    right[0]=RawLodNeighbor{&*west,16};right[3]=RawLodNeighbor{&*ne,64};
    const auto fine=buildRawLod(*west,16,*frame,profile,left);
    const auto coarse=buildRawLod(*east,64,*frame,profile,right);
    assert(fine && coarse && !fine->runtimeReady() && !coarse->runtimeReady());
    assert(fine->basis_source==BasisSource::RawSampleSlope && coarse->basis_source==BasisSource::RawSampleSlope);
    assert(fine->neighbor_used[1] && fine->neighbor_used[3] && coarse->neighbor_used[0] && coarse->neighbor_used[3]);
    assert(ForMeWorldTerrainProjection::matchesFrame(fine->projection,*frame));
    const auto& fb=fine->projection.batches[0];
    const auto& cb=coarse->projection.batches[0];
    assert(fb.rows==17 && fb.columns==17 && cb.rows==5 && cb.columns==5);
    // Both endpoints and the three interior coarse anchors. The north corner
    // uses matched orthogonal explicit neighbors; the south corner uses the
    // same one-sided policy on both tiles.
    for (std::size_t k=0;k<5;++k)
    {
        const auto i=(k==4 ? 16 : k*4)*17+16,j=k*5;
        assert(fb.positions[i]==cb.positions[j]);
        sameBasis(*fine,i,*coarse,j);
    }
    const auto old=west->mesh(16);assert(old);
    const auto default_basis=build(*old,*frame,profile);
    assert(default_basis && default_basis->basis_source==BasisSource::MeshSlope);
    // Fine edge intermediate has conformed geometry but its basis comes from
    // original samples at a one-RAW-step stencil, not conformed geometry.
    const std::size_t mid=17+16;
    assert(fb.positions[mid][2]!=default_basis->projection.batches[0].positions[mid][2]);
    const double step=1024.0/255;
    const double sx=(*east->sample(16,1)-*west->sample(16,254))/(2*step);
    const double sy=(*west->sample(17,255)-*west->sample(15,255))/(2*step);
    const double len=std::sqrt(sx*sx+sy*sy+1);
    const auto n=fine->attributes[0].normals[mid];
    assert(std::abs(n[0]+sx/len)<1e-6 && std::abs(n[1]+sy/len)<1e-6 && std::abs(n[2]-1/len)<1e-6);
    // Different corner derivative policy need not match; the interior anchor still does.
    auto absent=right;absent[3].reset();
    const auto one_sided=buildRawLod(*east,64,*frame,profile,absent);assert(one_sided);
    sameBasis(*fine,8*17+16,*one_sided,2*5);
    assert(fine->attributes[0].normals[16*17+16]!=one_sided->attributes[0].normals[4*5]);
    // Same tile at two LODs, even away from shared edges, has identical RAW basis
    // at identical raw sample coordinates.
    const auto fine_plain=buildRawLod(*west,16,*frame,profile);
    const auto coarse_plain=buildRawLod(*west,64,*frame,profile);
    assert(fine_plain && coarse_plain);
    for (std::size_t r=0;r<5;++r)
        for (std::size_t c=0;c<5;++c)
            sameBasis(*fine_plain,(r==4 ? 16 : 4*r)*17+(c==4 ? 16 : 4*c),*coarse_plain,r*5+c);
    auto invalid=left;invalid[1]=RawLodNeighbor{&*east,17};
    assert(!buildRawLod(*west,16,*frame,profile,invalid));
    invalid=left;invalid[1]=RawLodNeighbor{&*north,64};
    assert(!buildRawLod(*west,16,*frame,profile,invalid));
    invalid=left;invalid[1]=RawLodNeighbor{nullptr,64};
    assert(!buildRawLod(*west,16,*frame,profile,invalid));
    auto mismatch=terrain(0,0);encode(mismatch,7*256+255,777.f);
    const auto wrong=Heightfield::decode(index,"T0000",256,mismatch);assert(wrong);
    invalid=right;invalid[0]=RawLodNeighbor{&*wrong,16};
    // Reject even a finer-side mismatch outside either mesh's represented anchors.
    assert(!buildRawLod(*east,64,*frame,profile,invalid));
    const auto split=buildRawLod(*west,1,*frame,profile,left);
    assert(split && split->attributes.size()==4);
    const auto& a=split->projection.batches[0]; const auto& b=split->projection.batches[1];
    for (std::size_t r=0;r<a.rows;++r)
    {
        const auto i=r*a.columns+a.columns-1,j=r*b.columns;
        assert(split->attributes[0].normals[i]==split->attributes[1].normals[j]);
        assert(split->attributes[0].tangents[i]==split->attributes[1].tangents[j]);
        assert(split->attributes[0].world_uv[i]==split->attributes[1].world_uv[j]);
    }
    input.camera={13000,512,50};input.enter_radius=26000;input.exit_radius=26000;
    assert(controller.update(*session,2,input));
    const auto rebased=controller.snapshot();assert(rebased);
    const auto fresh=buildRawLod(*west,16,*rebased,profile,left);assert(fresh);
    assert(fresh->attributes[0].normals==fine->attributes[0].normals &&
        fresh->attributes[0].tangents==fine->attributes[0].tangents &&
        fresh->attributes[0].world_uv==fine->attributes[0].world_uv);
    assert(!ForMeWorldTerrainProjection::matchesFrame(fine->projection,*rebased));
    std::cout << "RAW32 mixed-LOD basis: reciprocal anchors, corner policy, raw derivatives, rejection, chunks/rebase PASS\n";
}
'''
with tempfile.TemporaryDirectory() as d:
    cpp=Path(d)/"lodattrs.cpp"; binary=Path(d)/"lodattrs"
    cpp.write_text(fixture)
    subprocess.run(["c++","-std=c++20","-Wall","-Wextra","-Werror","-I",str(VIEW),str(cpp),"-o",str(binary)],check=True)
    subprocess.run([str(binary)],check=True,timeout=60)
