#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Exact local coastal source package to verified CPU road corridor; no native viewer."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile
import zipfile

ROOT=Path(__file__).resolve().parents[2]
VIEW=ROOT/'indra/newview'
p=argparse.ArgumentParser();p.add_argument('--archive',type=Path,required=True);p.add_argument('--boost-prefix',type=Path,required=True);p.add_argument('--zlib-prefix',type=Path,required=True);p.add_argument('--materials',action='store_true');args=p.parse_args()
archive=args.archive.resolve();raw=archive.read_bytes()
v011=len(raw)==45063799 and hashlib.sha256(raw).hexdigest()=='36321760b63670802923490305984ee6b0ca25cae437cb6855cfcc66b4b7c511'
assert v011 or (len(raw)==43570616 and hashlib.sha256(raw).hexdigest()=='09137f8839671e22d83a18fe3e9f3fc26fe2624d7af9fa83bbc74df3f03359d8')
with zipfile.ZipFile(archive) as z:
    assert len(z.infolist())==(61 if v011 else 58) and z.testzip() is None
    m=json.loads(z.read('world/world.manifest.json'));expected={x['path']:x['sha256'] for x in m['integrity']['content_hashes']}
    assert len(expected)==(60 if v011 else 57) and set(expected)==set(z.namelist())-{'world/world.manifest.json'}
    assert m['version']==('0.1.1' if v011 else '0.1.0')
    assert all(hashlib.sha256(z.read(n)).hexdigest()==v for n,v in expected.items())
    if args.materials and v011:
        import io,struct
        from PIL import Image
        for folder in ('asphalt_01','sandy_gravel'):
            for name,mode in (('base-color-1k.png','RGB'),('normal-gl-1k.png','RGB'),('roughness-1k.png','L')):
                png=z.read('source-assets/textures/polyhaven/'+folder+'/'+name)
                with Image.open(io.BytesIO(png)) as image:
                    assert image.size==(1024,1024) and image.mode==mode
                    image.load()
                offset=8;chunks=[]
                while offset<len(png):
                    n=struct.unpack_from('>I',png,offset)[0];chunks.append(png[offset+4:offset+8]);offset+=12+n
                assert offset==len(png) and set(chunks)=={b'IHDR',b'IDAT',b'IEND'}
boost=args.boost_prefix.resolve();zlib=args.zlib_prefix.resolve()
b=boost/'lib/release/libboost_json.a';l=zlib/'lib/release/libz.a'
for path,digest in ((b,'077cf3d136235e6c6a6324bbda5c9c15d27d4dfe99872514af2253fff7e32702'),(boost/'include/boost/json.hpp','6615d6bc8171fa99bab1110c8d99decc5f6f3d15506d312becd9883df2e88372'),(l,'7a44a8c0e6ee923ec56006df258c2c90ea3bbc91fc2d18a4d8a4e1e234c91a6f'),(zlib/'include/zlib-ng/zlib.h','f867bbda51d7f3f4a8e5617509a26b771f68b2948408cf5bba6fdca41ae70282')):
    assert hashlib.sha256(path.read_bytes()).hexdigest()==digest
fixture=r'''
#include "formeworldcoastalarchive.h"
#ifdef FORME_COASTAL_MATERIALS
#include "formeworldcoastalmaterials.h"
#endif
#include <cassert>
#include <bit>
#include <fstream>
#include <iostream>
namespace A=ForMeWorldCoastalArchive;
int main(int argc,char** argv)
{
    assert(argc==3);const bool v011=std::string_view(argv[2])=="0.1.1";const auto tiles=A::tilesFor(v011?A::Revision::V011:A::Revision::V010);const auto pins=A::terrainPinsFor(v011?A::Revision::V011:A::Revision::V010);std::vector<std::byte> bytes(v011?A::ARCHIVE_V011_BYTES:A::ARCHIVE_BYTES);
    std::ifstream file(argv[1],std::ios::binary);assert(file.read(reinterpret_cast<char*>(bytes.data()),static_cast<std::streamsize>(bytes.size())));
    assert(file.peek()==std::char_traits<char>::eof());
    assert(!A::Owner::decode(std::span<const std::byte>(bytes).first(bytes.size()-1)));
    bytes.push_back(std::byte{});assert(!A::Owner::decode(bytes));bytes.pop_back();
    for (auto i:std::array<std::size_t,5>{0,147283,1034553,bytes.size()/2,bytes.size()-1})
    {bytes[i]^=std::byte{1};assert(!A::Owner::decode(bytes));bytes[i]^=std::byte{1};}
    auto owner=A::Owner::decode(bytes);assert(owner && owner->index() && !owner->runtimeReady());
    auto moved=std::move(*owner);assert(!owner->index() && !owner->sources() && !owner->terrain(A::TILES[0]));
#ifdef FORME_COASTAL_MATERIALS
    namespace M=ForMeWorldCoastalMaterials;
    auto materials=M::Owner::decode(bytes,moved);
    std::unique_ptr<M::Owner> retained_materials;
    if(v011){
        assert(materials && !materials->runtimeReady());
        for(auto offset:std::array<std::size_t,3>{32742796,32754705,35656808}){bytes[offset]^=std::byte{1};assert(!M::Owner::decode(bytes,moved));bytes[offset]^=std::byte{1};}
        retained_materials=std::make_unique<M::Owner>(std::move(*materials));assert(!materials->encodedMap(0,0));
        for(std::size_t m=0;m<2;++m)for(std::size_t k=0;k<3;++k){const auto f=retained_materials->encodedMap(m,k);const auto& spec=M::FILES[3+4*m+k];assert(f&&f->name==spec.path&&f->bytes.size()==spec.size);std::array<M::Coast::Integrity::DeclaredFile,1> e{{{spec.path,spec.sha}}};std::array<M::Coast::Integrity::SuppliedFile,1> s{{*f}};assert(M::Coast::Integrity::contentsMatch(e,s));}
        assert(!retained_materials->encodedMap(2,0)&&!retained_materials->encodedMap(0,3));
    }else assert(!materials);
#endif
    std::fill(bytes.begin(),bytes.end(),std::byte{});
    const auto identity=moved.index()->identity();assert(identity.package_id=="forme.world.coastal-source" && identity.version==(v011?"0.1.1":"0.1.0") && identity.scope=="source-bootstrap" && moved.index()->size()==tiles.size());
    const auto source=moved.sources();assert(source && (*source)[0].sha256==A::RIBBON_SHA && (*source)[1].sha256==A::SHOULDERS_SHA && (*source)[2].sha256==A::PAINT_SHA);
    assert((*source)[0].bytes.size()==477841 && (*source)[1].bytes.size()==551077 && (*source)[2].bytes.size()==3412512);
    assert(!moved.terrain("T0403"));assert(moved.terrain("T0006").has_value()==v011);
    ForMeWorldFrame::Controller c;auto attached=c.attach("test",identity,*moved.index());assert(attached);
    ForMeWorldFrame::Inputs full{{6000,4096,100},{0,0},0,8192,8192,tiles.size(),{}};
    assert(c.update(*attached,1,full));auto frame=c.snapshot();assert(frame && frame->plan.selected.size()==tiles.size());
    for (std::size_t i=0;i<tiles.size();++i)
    {
        const auto terrain=moved.terrain(tiles[i]);assert(terrain && terrain->tile==tiles[i] && terrain->sha256==pins[i] && terrain->resolution==1024 && terrain->bytes.size()==A::RAW_BYTES);
        assert(c.retainTerrainSource(*attached,1,terrain->tile,terrain->resolution,terrain->sha256,terrain->bytes));
        const auto field=c.copyTerrainSource(*attached,1,terrain->tile,terrain->resolution,terrain->sha256);
        assert(field && field->tile().id==terrain->tile && field->resolution()==1024);
        for (auto n:std::array<std::size_t,3>{0,512,1023})
        {
            const auto o=(n*1024+n)*4;std::uint32_t bits=0;for (unsigned k=0;k<4;++k) bits|=std::to_integer<std::uint32_t>(terrain->bytes[o+k])<<(8*k);
            assert(field->sample(n,n)==std::bit_cast<float>(bits));
        }
    }
    const auto packet=moved.project(*frame,0,v011?769:61,64,32);assert(packet && packet->matchesFrame(*frame));
    assert(packet->painted.chain.levels.size()==7);
    if (v011)
    {
        assert(packet->painted.ribbon.positions.size()==1540 && packet->painted.ribbon.indices.size()==4614);
        assert(packet->shoulders.left.positions.size()==1540 && packet->shoulders.right.positions.size()==1540);
        const auto section=moved.project(*frame,61,1,64,32);assert(section && section->matchesFrame(*frame));
        const auto& required=section->shoulders.right.required_tiles;
        assert(std::find(required.begin(),required.end(),"T0006")!=required.end());
    }
    else
    {
        assert(!moved.project(*frame,0,769,64,32) && !moved.project(*frame,61,1,64,32));
        const auto second=moved.project(*frame,62,707,64,32);assert(second && second->matchesFrame(*frame));
        assert(packet->painted.ribbon.positions.size()==124 && packet->painted.ribbon.indices.size()==366);
        assert(packet->shoulders.left.positions.size()==124 && packet->shoulders.right.positions.size()==124);
        assert(second->painted.ribbon.positions.size()==1416 && second->painted.ribbon.indices.size()==4242 && second->painted.chain.levels.size()==7);
        assert(second->shoulders.left.positions.size()==1416 && second->shoulders.right.positions.size()==1416);
    }
    auto wrong_version=*frame;wrong_version.identity.version=v011?"0.1.0":"0.1.1";assert(!moved.project(wrong_version,0,1,64,32) && !packet->matchesFrame(wrong_version));
    assert(packet->painted.chain.levels.front().width==64 && packet->painted.chain.levels.front().height==32 && packet->painted.chain.levels.back().rg.size()==2);
    assert(!moved.project(*frame,769,1,64,32) && !moved.project(*frame,0,770,64,32) && !moved.project(*frame,0,1,63,32));
    auto wrong=*frame;wrong.identity.package_id="forme.world.other";assert(!moved.project(wrong,0,1,64,32));
#ifdef FORME_COASTAL_MATERIALS
    if(v011){
        const auto p=retained_materials->project(moved,*frame,0,769,64,32);assert(p&&p->matchesFrame(*frame));
        assert(p->asphalt.texture_uv.size()==1540&&p->gravel_uv[0].size()==1540&&p->gravel_uv[1].size()==1540);
        assert(p->asphalt.ribbon.positions==packet->painted.ribbon.positions&&p->asphalt.ribbon.uv==packet->painted.ribbon.uv&&p->shoulders.left.positions==packet->shoulders.left.positions&&p->shoulders.right.positions==packet->shoulders.right.positions);
        assert(p->markings.levels.size()==packet->painted.chain.levels.size());for(std::size_t i=0;i<p->markings.levels.size();++i)assert(p->markings.levels[i].rg==packet->painted.chain.levels[i].rg);
        for(std::size_t i=0;i<1540;i+=2){assert(p->asphalt.texture_uv[i][0]<0&&p->asphalt.texture_uv[i+1][0]>0);assert(p->gravel_uv[0][i][0]<0&&p->gravel_uv[0][i+1][0]==0&&p->gravel_uv[1][i][0]==0&&p->gravel_uv[1][i+1][0]>0);assert(p->asphalt.texture_uv[i][1]==p->gravel_uv[0][i][1]&&p->asphalt.texture_uv[i][1]==p->gravel_uv[1][i][1]);}
        assert(!retained_materials->project(moved,wrong_version,0,1,64,32)&&!retained_materials->project(moved,*frame,769,1,64,32));
        std::cout<<"PASS v0.1.1 exact PBR encoded source + actual strict material binding / 4620 separate texture UVs / original geometry, marking UV and mip bytes unchanged / six encoded PNG SHA / mutation and frame rejection\n";
    }
#endif
    ForMeWorldFrame::Inputs partial{{6042,410,20},{0,0},0,0,0,1,{}};
    assert(c.update(*attached,2,partial));auto next=c.snapshot();assert(next && next->plan.selected.size()==1);
    assert(!packet->matchesFrame(*next) && !moved.project(*next,0,769,64,32));
    assert(moved.project(*next,0,1,64,32));
    const auto t=moved.terrain("T0705");assert(t && !c.copyTerrainSource(*attached,2,t->tile,t->resolution,t->sha256) && !c.retainTerrainSource(*attached,2,t->tile,t->resolution,t->sha256,t->bytes));
    assert(c.detach(*attached));
    std::cout<<(v011?"PASS v0.1.1 / 15 selected / 10 RAW / all769 incl section61 / 3 surfaces / 7 paint mip levels / frame and ownership rejection\n":"PASS v0.1.0 / 14 selected / 9 RAW / 768/769 two chunks, section61 rejected / 3 surfaces / 7 paint mip levels / frame and ownership rejection\n");
}
'''
with tempfile.TemporaryDirectory() as td:
    work=Path(td);source=work/'fixture.cpp';source.write_text(fixture);exe=work/'check'
    subprocess.run(['g++','-std=c++20','-O2','-Wall','-Wextra','-Werror','-I',str(VIEW),'-isystem',str(boost/'include'),'-isystem',str(zlib/'include/zlib-ng'),str(source),*[str(VIEW/name) for name in ('formeworldcoastalarchive.cpp','formeworldpackagejson.cpp','formeworldpackageintegrity.cpp','formeworldlicensedfacadesource.cpp')],*(['-DFORME_COASTAL_MATERIALS',str(VIEW/'formeworldcoastalmaterials.cpp')] if args.materials else []),str(b),str(l),'-lcrypto','-pthread','-o',str(exe)],check=True)
    subprocess.run([str(exe),str(archive),'0.1.1' if v011 else '0.1.0'],check=True)
print(f'PASS independent all {61 if v011 else 58} ZIP CRC / {60 if v011 else 57} inventory SHA; coastal reader decodes {15 if v011 else 14} selected members')
