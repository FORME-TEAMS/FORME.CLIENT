#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Exact local T0403 source package to B01 CPU ownership; no native viewer."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile
import zipfile

ROOT=Path(__file__).resolve().parents[2]
VIEW=ROOT/'indra/newview'
p=argparse.ArgumentParser();p.add_argument('--archive',type=Path,required=True);p.add_argument('--boost-prefix',type=Path,required=True);p.add_argument('--zlib-prefix',type=Path,required=True);p.add_argument('--road-dir',type=Path);args=p.parse_args()
archive=args.archive.resolve();raw=archive.read_bytes()
assert len(raw)==42442458 and hashlib.sha256(raw).hexdigest()=='b3c34f1ae33179c8872ef2636a16d66422e2ee374096bc92bd486d599eb14e02'
with zipfile.ZipFile(archive) as z:
    assert len(z.infolist())==52 and z.testzip() is None
    m=json.loads(z.read('world/world.manifest.json'));expected={x['path']:x['sha256'] for x in m['integrity']['content_hashes']}
    assert len(expected)==51 and set(expected)==set(z.namelist())-{'world/world.manifest.json'}
    assert all(hashlib.sha256(z.read(n)).hexdigest()==v for n,v in expected.items())
boost=args.boost_prefix.resolve();zlib=args.zlib_prefix.resolve()
b=boost/'lib/release/libboost_json.a';l=zlib/'lib/release/libz.a'
for path,digest in ((b,'077cf3d136235e6c6a6324bbda5c9c15d27d4dfe99872514af2253fff7e32702'),(boost/'include/boost/json.hpp','6615d6bc8171fa99bab1110c8d99decc5f6f3d15506d312becd9883df2e88372'),(l,'7a44a8c0e6ee923ec56006df258c2c90ea3bbc91fc2d18a4d8a4e1e234c91a6f'),(zlib/'include/zlib-ng/zlib.h','f867bbda51d7f3f4a8e5617509a26b771f68b2948408cf5bba6fdca41ae70282')):
    assert hashlib.sha256(path.read_bytes()).hexdigest()==digest
road_paths=[]
if args.road_dir:
    for name,pin in (('strip.json','bb181101753bbb3f24f3308098d5759c695035f607649705df58ae87de328d7d'),('shoulders.json','899c5bf713a69e3c4cf734b6c45706430f322b50404c9a727582a82918a76ec3'),('markings.json','c26367a54b3b349b3c73d4d7916cce115a8dd7fe0af9d9a9ffcbc8755b1d6991')):
        path=(args.road_dir/name).resolve();assert hashlib.sha256(path.read_bytes()).hexdigest()==pin;road_paths.append(str(path))
fixture=r'''
#include "formeworldt0403archive.h"
#include "formeworldroadjson.h"
#include <iterator>
#include <cassert>
#include <fstream>
#include <iostream>
namespace A=ForMeWorldT0403Archive;
int main(int argc,char** argv)
{
    assert(argc==2||argc==5);std::vector<std::byte> bytes(A::ARCHIVE_BYTES);
    std::ifstream file(argv[1],std::ios::binary);assert(file.read(reinterpret_cast<char*>(bytes.data()),static_cast<std::streamsize>(bytes.size())));
    assert(file.peek()==std::char_traits<char>::eof());
    assert(!A::Owner::decode(std::span<const std::byte>(bytes).first(bytes.size()-1)));
    bytes.push_back(std::byte{});assert(!A::Owner::decode(bytes));bytes.pop_back();
    for (auto i:std::array<std::size_t,5>{0,61,3706949,bytes.size()/2,bytes.size()-1})
    {bytes[i]^=std::byte{1};assert(!A::Owner::decode(bytes));bytes[i]^=std::byte{1};}
    auto owner=A::Owner::decode(bytes);assert(owner && owner->index() && !owner->runtimeReady());
    auto moved=std::move(*owner);assert(!owner->index() && moved.index());
    std::fill(bytes.begin(),bytes.end(),std::byte{}); // no archive borrowing
    const auto identity=moved.index()->identity();assert(identity.package_id=="forme.world.t0403-source" && identity.version=="0.1.0" && identity.scope=="source-bootstrap" && moved.index()->size()==1);
    ForMeWorldFrame::Controller controller;auto attachment=controller.attach("test",identity,*moved.index());assert(attachment);
    ForMeWorldFrame::Inputs request{{3400,4400,200},{0,0},0,0,0,1,{}};
    assert(controller.update(*attachment,1,request));auto frame=controller.snapshot();assert(frame);
    auto bad=*frame;bad.identity.package_id="forme.world.other";assert(!moved.prepare(bad) && moved.index());
    bad=*frame;bad.plan.selected.clear();assert(!moved.prepare(bad) && moved.index());
    bad=*frame;bad.origin.render_origin={1e20,1e20,1e20};assert(!moved.prepare(bad) && moved.index());
    auto prepared=moved.prepare(*frame);assert(prepared && !moved.index() && !moved.prepare(*frame));
    assert(prepared->mass().verifiedSourceSha256()==A::Fac::MASS_SHA && prepared->details().verifiedSourceSha256()==A::Fac::DETAILS_SHA && prepared->binding().verifiedSourceSha256()==A::Source::BINDING_SHA);
    const auto packet=A::Fac::project(prepared->source().geometry(),prepared->mass().view(),prepared->details().view(),prepared->binding().view(),A::Json::PINS,*frame);
    assert(packet && packet->instances.size()==27 && packet->sections.size()==3 && A::Fac::matchesFrame(*packet,*frame));
    auto source=std::move(*prepared).takeSource();assert(source.verified() && !prepared->source().verified() && prepared->mass().verifiedSourceSha256());
    assert(A::Json::decode(source,prepared->mass(),prepared->details(),*frame));
    std::cout<<"PASS fixed exact FWP / 15 selected members / real pinned Boost.JSON+zlib-ng / 27 bays 3 sections / owned source after input destruction / size, archive mutation, frame, moved-owner rejection\n";
    if(argc==5)
    {
        namespace R=ForMeWorldRoadJson;
        const auto read=[](const char* path){std::ifstream f(path,std::ios::binary);assert(f);return std::string(std::istreambuf_iterator<char>(f),std::istreambuf_iterator<char>());};
        const std::string_view pin="bb181101753bbb3f24f3308098d5759c695035f607649705df58ae87de328d7d";
        auto strip=read(argv[2]),shoulders=read(argv[3]),paint=read(argv[4]);
        auto unpinned=R::decode(strip);assert(unpinned&&!unpinned->verifiedSourceSha256());
        auto moved_unpinned=std::move(*unpinned);assert(!moved_unpinned.verifiedSourceSha256()&&moved_unpinned.view().vertices.size()==1540&&unpinned->view().vertices.empty()&&unpinned->view().triangles.empty());
        auto pinned=R::decode(strip,pin);assert(pinned&&pinned->verifiedSourceSha256()==pin);
        auto moved_pinned=std::move(*pinned);assert(moved_pinned.verifiedSourceSha256()==pin&&moved_pinned.view().vertices.size()==1540&&moved_pinned.view().triangles.size()==1538&&!pinned->verifiedSourceSha256()&&pinned->view().vertices.empty()&&pinned->view().triangles.empty());
        assert(R::decodeShoulders(shoulders,moved_pinned,"899c5bf713a69e3c4cf734b6c45706430f322b50404c9a727582a82918a76ec3"));
        assert(R::decodePaint(paint,moved_pinned,"c26367a54b3b349b3c73d4d7916cce115a8dd7fe0af9d9a9ffcbc8755b1d6991"));
        assert(!R::decodeShoulders(shoulders,moved_unpinned)&&!R::decodeShoulders(shoulders,*pinned));
        strip[0]^=1;assert(!R::decode(strip,pin));
        std::cout<<"PASS fixed real coast strip pin/no-pin owner move and linked shoulder/paint decoding\n";
    }
}
'''
with tempfile.TemporaryDirectory() as td:
    work=Path(td);source=work/'fixture.cpp';source.write_text(fixture);exe=work/'check'
    subprocess.run(['g++','-std=c++20','-O2','-Wall','-Wextra','-Werror','-I',str(VIEW),'-isystem',str(boost/'include'),'-isystem',str(zlib/'include/zlib-ng'),str(source),*[str(VIEW/name) for name in ('formeworldt0403archive.cpp','formeworldpackagejson.cpp','formeworldpackageintegrity.cpp','formeworldlicensedfacadesource.cpp')],str(b),str(l),'-lcrypto','-pthread','-o',str(exe)],check=True)
    subprocess.run([str(exe),str(archive),*road_paths],check=True)
print('PASS independent all 52 ZIP CRC / 51 inventory SHA; only 15 selected production members decoded')
