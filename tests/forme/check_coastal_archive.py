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
p=argparse.ArgumentParser();p.add_argument('--archive',type=Path,required=True);p.add_argument('--boost-prefix',type=Path,required=True);p.add_argument('--zlib-prefix',type=Path,required=True);p.add_argument('--materials',action='store_true');p.add_argument('--png-prefix',type=Path);p.add_argument('--native-surrogate',action='store_true');args=p.parse_args()
if args.native_surrogate and not args.png_prefix: p.error('--native-surrogate requires --png-prefix')
if args.png_prefix and not args.materials: p.error('--png-prefix requires --materials')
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
                    if args.png_prefix:
                        raw_pins={
                            ('asphalt_01','base-color-1k.png'):'321e32472a263a5130a6be703e34f0e0d66f60c0b8c03d73bdf207f9b8d58ebe',
                            ('asphalt_01','normal-gl-1k.png'):'d6f0a1d22a83e208dc2448383e63e145f5dbf478b4eb5d7f0be73a8f3112af25',
                            ('asphalt_01','roughness-1k.png'):'c23056bebb8579878de992eaae96406debe782e13b8699148ee346cc6231417c',
                            ('sandy_gravel','base-color-1k.png'):'7ade75bb00a0936b4bcf977eb8710111a7bafb023515d19d1d526226109d2892',
                            ('sandy_gravel','normal-gl-1k.png'):'23f617440c3fcfd7130ffdbb157261c36b1f63489aed87e96da882406cdb3491',
                            ('sandy_gravel','roughness-1k.png'):'89b5cc36e879e600b6c6bc500cc6db349e324b4222acbf5ad07abf3d70a20a12'}
                        assert hashlib.sha256(image.tobytes()).hexdigest()==raw_pins[(folder,name)]
                offset=8;chunks=[]
                while offset<len(png):
                    n=struct.unpack_from('>I',png,offset)[0];chunks.append(png[offset+4:offset+8]);offset+=12+n
                assert offset==len(png) and set(chunks)=={b'IHDR',b'IDAT',b'IEND'}
boost=args.boost_prefix.resolve();zlib=args.zlib_prefix.resolve()
b=boost/'lib/release/libboost_json.a';l=zlib/'lib/release/libz.a'
for path,digest in ((b,'077cf3d136235e6c6a6324bbda5c9c15d27d4dfe99872514af2253fff7e32702'),(boost/'include/boost/json.hpp','6615d6bc8171fa99bab1110c8d99decc5f6f3d15506d312becd9883df2e88372'),(l,'7a44a8c0e6ee923ec56006df258c2c90ea3bbc91fc2d18a4d8a4e1e234c91a6f'),(zlib/'include/zlib-ng/zlib.h','f867bbda51d7f3f4a8e5617509a26b771f68b2948408cf5bba6fdca41ae70282')):
    assert hashlib.sha256(path.read_bytes()).hexdigest()==digest
if args.png_prefix:
    png=args.png_prefix.resolve()
    png_lib=png/'lib/release/libpng16.a'
    for path,pin in ((png_lib,'e6f3b3b6d363975d9bfdce415cdf61b758fbcf7b2ea4f5a96d1d767dbb703918'),(png/'include/libpng16/png.h','2689685b19935b98100a4fddc6917b69efe064707aaf44c9b06902c237b54e6c'),(png/'include/libpng16/pngconf.h','ae420b1e62447b5faa8ceb7c242534dcb636d4ed1055e465ce48a4f58485f5ff'),(png/'include/libpng16/pnglibconf.h','d1c5e535e2b22da17f72fe4cf534fb66d40e513d39b6611ebeffcfcd3d4c126b')):
        assert hashlib.sha256(path.read_bytes()).hexdigest()==pin
fixture=r'''
#include "formeworldcoastalarchive.h"
#ifdef FORME_COASTAL_MATERIALS
#include "formeworldcoastalmaterials.h"
#endif
#ifdef FORME_COASTAL_PNG_REAL
#include "formeworldcoastaltexturedecode.h"
#endif
#ifdef FORME_COASTAL_NATIVE_SURROGATE
#include "formeworldcoastalnative.h"
#include "formeworldroadnativeselected.h"
#include "formeworldcoastalnativeselected.h"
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
    // Real selected-corridor CPU assembly: one marking chain even when
    // missing tile T0006 splits the same verified source strip.
    ForMeWorldFrame::Controller stream;const auto streamOwner=stream.attach("selected-road",identity,*moved.index());assert(streamOwner);
    assert(stream.update(*streamOwner,1,full));
    const auto streamed=moved.projectSelected(stream,*streamOwner,1,769,2,64,32);
    assert(streamed&&streamed->matchesFrame(*stream.snapshot())&&!streamed->runtimeReady());
    assert(streamed->sections.size()==(v011?1u:2u)&&streamed->markings.levels.size()==7);
    auto samePacket=[](const A::Road::Packet& a,const A::Road::Packet& b)
    {
        assert(a.first_section==b.first_section&&a.section_count==b.section_count&&a.required_tiles==b.required_tiles&&
            a.positions==b.positions&&a.uv==b.uv&&a.indices==b.indices&&a.normals==b.normals&&a.tangents==b.tangents&&a.surface==b.surface);
    };
    auto sameSections=[&](const A::SelectedCorridor& actual,const ForMeWorldFrame::Snapshot& sourceFrame)
    {
        for(const auto& part:actual.sections)
        {
            const auto reference=moved.project(sourceFrame,part.ribbon.first_section,part.ribbon.section_count,64,32);
            assert(reference);
            samePacket(part.ribbon,reference->painted.ribbon);samePacket(part.shoulders.left,reference->shoulders.left);
            samePacket(part.shoulders.right,reference->shoulders.right);
            for(std::size_t k=0;k<actual.markings.levels.size();++k)assert(actual.markings.levels[k].rg==reference->painted.chain.levels[k].rg);
        }
    };
    const auto streamedFrame=stream.snapshot();assert(streamedFrame);
    sameSections(*streamed,*streamedFrame);
    assert(streamed->sections[0].ribbon.first_section==0&&streamed->sections[0].ribbon.section_count==(v011?769u:61u));
    if(!v011)assert(streamed->sections[1].ribbon.first_section==62&&streamed->sections[1].ribbon.section_count==707);
    assert(!owner->projectSelected(stream,*streamOwner,1,769,2,64,32));
    assert(!moved.projectSelected(stream,*attached,1,769,2,64,32)&&!moved.projectSelected(stream,*streamOwner,2,769,2,64,32));
    assert(!moved.projectSelected(stream,*streamOwner,1,v011?768:767,2,64,32));
    assert(!moved.projectSelected(stream,*streamOwner,1,769,0,64,32)&&!moved.projectSelected(stream,*streamOwner,1,769,2,63,32));
    auto wrongStreamFrame=*streamedFrame;wrongStreamFrame.identity.version="0.9.9";assert(!streamed->matchesFrame(wrongStreamFrame));
    wrongStreamFrame=*streamedFrame;wrongStreamFrame.plan.selected.pop_back();assert(!streamed->matchesFrame(wrongStreamFrame));
#ifdef FORME_COASTAL_NATIVE_SURROGATE
    namespace SN=ForMeWorldRoadNative;
    auto nativeParity=[](const SN::SelectedStage& native,const A::SelectedCorridor& portable,const ForMeWorldFrame::Snapshot& sourceFrame)
    {
        assert(native.matchesFrame(sourceFrame)&&!native.runtimeReady()&&native.intervals().size()==portable.sections.size());
        for(std::size_t n=0;n<portable.sections.size();++n)
        {
            const auto& group=native.intervals()[n];const auto& expected=portable.sections[n];
            assert(group.surfaces().size()==3&&!group.paintImages()&&!group.paintMask());
            const std::array<const A::Road::Packet*,3> src{&expected.ribbon,&expected.shoulders.left,&expected.shoulders.right};
            for(std::size_t k=0;k<3;++k)
            {
                const auto& surface=group.surfaces()[k];const auto& p=*src[k];
                assert(surface.kind()==p.surface&&surface.roadId()==p.road_id&&surface.firstSection()==p.first_section&&
                    surface.sectionCount()==p.section_count&&surface.requiredTiles()==p.required_tiles&&surface.indices()==p.indices);
                assert(surface.positions().size()==p.positions.size()&&surface.uv().size()==p.uv.size()&&
                    surface.normals().size()==p.normals.size()&&surface.tangents().size()==p.tangents.size());
                for(std::size_t i=0;i<p.positions.size();++i)
                {
                    for(int j=0;j<3;++j)assert(surface.positions()[i][j]==p.positions[i][j]&&surface.normals()[i][j]==p.normals[i][j]);
                    assert(surface.positions()[i][3]==0&&surface.normals()[i][3]==0);
                    for(int j=0;j<4;++j)assert(surface.tangents()[i][j]==p.tangents[i][j]);
                    for(int j=0;j<2;++j)assert(surface.uv()[i].mV[j]==p.uv[i][j]);
                }
            }
        }
        if(portable.sections.empty()){assert(!native.paintImages());return;}
        const auto& images=native.paintImages();assert(images&&images->levels()==portable.markings.levels.size()&&
            images->roadId()==A::Json::ROAD_ID&&images->sourceStripSha256()==A::RIBBON_SHA);
        for(std::size_t k=0;k<images->levels();++k)
        {
            const auto* image=images->level(k);const auto& mask=portable.markings.levels[k];
            assert(image&&image->getWidth()==mask.width&&image->getHeight()==mask.height&&image->getComponents()==4&&
                image->getDataSize()==static_cast<S32>(2*mask.rg.size()));
            const auto* pixels=image->getData();assert(pixels);
            for(std::size_t i=0;i<mask.rg.size()/2;++i)
                assert(pixels[4*i]==mask.rg[2*i]&&pixels[4*i+1]==mask.rg[2*i+1]&&pixels[4*i+2]==0&&pixels[4*i+3]==255);
        }
        assert(!images->level(images->levels()));
    };
    auto allocBefore=FakeNative::allocations;
    auto nativeFull=SN::SelectedStage::build(moved,stream,*streamOwner,1,769,2,64,32);
    assert(nativeFull&&FakeNative::allocations==allocBefore+7);
    nativeParity(*nativeFull,*streamed,*streamedFrame);
    auto movedNative=std::move(*nativeFull);
    assert(!nativeFull->matchesFrame(*streamedFrame)&&nativeFull->intervals().empty()&&!nativeFull->paintImages());
    nativeParity(movedNative,*streamed,*streamedFrame);
    allocBefore=FakeNative::allocations;
    assert(!SN::SelectedStage::build(moved,stream,*attached,1,769,2,64,32)&&FakeNative::allocations==allocBefore);
    assert(!SN::SelectedStage::build(moved,stream,*streamOwner,2,769,2,64,32)&&FakeNative::allocations==allocBefore);
    assert(!SN::SelectedStage::build(moved,stream,*streamOwner,1,v011?768:767,2,64,32)&&FakeNative::allocations==allocBefore);
#endif
    ForMeWorldFrame::Inputs gap{{0,4096,100},{0,0},0,8192,8192,9,{}};
    assert(stream.update(*streamOwner,2,gap));
    const auto gapFrame=stream.snapshot();assert(gapFrame&&gapFrame->plan.selected.size()==9);
    assert(!ForMeWorldTerrainProjection::selectedTile(*gapFrame,"T0006"));
    const auto split=moved.projectSelected(stream,*streamOwner,2,768,2,64,32);
    assert(split&&split->sections.size()==2&&split->markings.levels.size()==7);
    assert(!streamed->matchesFrame(*gapFrame)&&split->matchesFrame(*gapFrame));
    assert(split->sections[0].ribbon.first_section==0&&split->sections[0].ribbon.section_count==61);
    assert(split->sections[1].ribbon.first_section==62&&split->sections[1].ribbon.section_count==707);
    sameSections(*split,*gapFrame);
    assert(!moved.projectSelected(stream,*streamOwner,2,768,1,64,32));
    assert(!moved.project(*gapFrame,61,1,64,32));
#ifdef FORME_COASTAL_NATIVE_SURROGATE
    assert(!movedNative.matchesFrame(*gapFrame));
    allocBefore=FakeNative::allocations;
    auto nativeSplit=SN::SelectedStage::build(moved,stream,*streamOwner,2,768,2,64,32);
    assert(nativeSplit&&nativeSplit->intervals().size()==2&&FakeNative::allocations==allocBefore+7);
    nativeParity(*nativeSplit,*split,*gapFrame);
    auto modifiedGap=*gapFrame;modifiedGap.plan.selected.pop_back();assert(!nativeSplit->matchesFrame(modifiedGap));
    allocBefore=FakeNative::allocations;
    assert(!SN::SelectedStage::build(moved,stream,*streamOwner,2,768,1,64,32)&&FakeNative::allocations==allocBefore);
    const auto* retainedImage=nativeSplit->paintImages()->level(0);
    FakeNative::fail_after=0;
    assert(!SN::SelectedStage::build(moved,stream,*streamOwner,2,768,2,64,32));
    FakeNative::fail_after=4;
    assert(!SN::SelectedStage::build(moved,stream,*streamOwner,2,768,2,64,32));
    FakeNative::fail_after=-1;
    assert(nativeSplit->paintImages()->level(0)==retainedImage&&moved.index()&&stream.snapshot()->origin.frame_sequence==2);
    nativeParity(*nativeSplit,*split,*gapFrame);
#endif
    ForMeWorldFrame::Inputs partialRoad{{5600,512,100},{0,0},0,0,0,1,{}};
    assert(stream.update(*streamOwner,3,partialRoad));
    auto one=moved.projectSelected(stream,*streamOwner,3,61,1,64,32);
    assert(one&&one->sections.size()==1&&one->sections[0].ribbon.first_section==0&&one->sections[0].ribbon.section_count==61);
    assert(!split->matchesFrame(*stream.snapshot()));sameSections(*one,*stream.snapshot());
#ifdef FORME_COASTAL_NATIVE_SURROGATE
    auto nativeOne=SN::SelectedStage::build(moved,stream,*streamOwner,3,61,1,64,32);
    assert(nativeOne&&!nativeSplit->matchesFrame(*stream.snapshot()));
    nativeParity(*nativeOne,*one,*stream.snapshot());
#endif
    ForMeWorldFrame::Inputs farRoad{{30000,30000,100},{0,0},0,0,0,1,{}};
    assert(stream.update(*streamOwner,4,farRoad));
    auto empty=moved.projectSelected(stream,*streamOwner,4,1,1,64,32);
    assert(empty&&empty->sections.empty()&&empty->markings.levels.empty()&&empty->matchesFrame(*stream.snapshot()));
#ifdef FORME_COASTAL_NATIVE_SURROGATE
    allocBefore=FakeNative::allocations;
    auto nativeEmpty=SN::SelectedStage::build(moved,stream,*streamOwner,4,1,1,64,32);
    assert(nativeEmpty&&FakeNative::allocations==allocBefore&&!nativeOne->matchesFrame(*stream.snapshot()));
    nativeParity(*nativeEmpty,*empty,*stream.snapshot());
    auto movedEmpty=std::move(*nativeEmpty);assert(!nativeEmpty->matchesFrame(*stream.snapshot())&&movedEmpty.matchesFrame(*stream.snapshot()));
    std::cout<<"PASS selected native CPU road: 3-surface exact lanes/U16 per interval, exactly 7 shared RGBA images, returned-invalid image refusal, moved/stale/empty (test-only LL stand-ins)\n";
#endif
    assert(stream.detach(*streamOwner)&&!moved.projectSelected(stream,*streamOwner,4,769,2,64,32));
    std::cout<<"PASS selected corridor: full and split exact indexed 3-surface geometry/attribute parity, one shared marking chain, selected gap, budgets, frame ownership, empty and stale\n";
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
        // Exact selected PBR bindings across complete, split and empty frames.
        ForMeWorldFrame::Controller mstream;const auto materialOwner=mstream.attach("selected-pbr",identity,*moved.index());assert(materialOwner&&mstream.update(*materialOwner,1,full));
        const auto mFullFrame=mstream.snapshot();assert(mFullFrame);
        auto mfull=retained_materials->projectSelected(moved,mstream,*materialOwner,1,769,2,64,32);
        assert(mfull&&mfull->matchesFrame(*mFullFrame)&&mfull->intervals().size()==1&&mfull->markings().levels.size()==7&&!mfull->runtimeReady());
        auto mOwned=std::move(*mfull);assert(!mfull->matchesFrame(*mFullFrame)&&mfull->intervals().empty()&&mfull->markings().levels.empty());
        auto verifySelectedMaterials=[&](const M::SelectedPacket& selected,const ForMeWorldFrame::Snapshot& sourceFrame,std::size_t count)
        {
            assert(selected.matchesFrame(sourceFrame));
            std::size_t uvCount=0;
            for(const auto& part:selected.intervals())
            {
                const auto ref=retained_materials->project(moved,sourceFrame,part.asphalt.ribbon.first_section,part.asphalt.ribbon.section_count,64,32);
                assert(ref&&part.matchesFrame(sourceFrame)&&part.markings.levels.empty()&&ref->markings.levels.size()==selected.markings().levels.size());
                samePacket(part.asphalt.ribbon,ref->asphalt.ribbon);samePacket(part.shoulders.left,ref->shoulders.left);samePacket(part.shoulders.right,ref->shoulders.right);
                assert(part.asphalt.material_id==ref->asphalt.material_id&&part.asphalt.material_manifest_path==ref->asphalt.material_manifest_path&&
                    part.asphalt.source_material_manifest_sha256==ref->asphalt.source_material_manifest_sha256&&part.asphalt.source_road_sha256==ref->asphalt.source_road_sha256&&
                    part.asphalt.texture_repeat_m==ref->asphalt.texture_repeat_m&&part.asphalt.texture_uv==ref->asphalt.texture_uv&&part.gravel_uv==ref->gravel_uv);
                const auto first=2*part.asphalt.ribbon.first_section;
                for(std::size_t i=0;i<part.asphalt.texture_uv.size();++i)
                {
                    assert(part.asphalt.texture_uv[i]==p->asphalt.texture_uv[first+i]);
                    for(std::size_t side=0;side<2;++side)assert(part.gravel_uv[side][i]==p->gravel_uv[side][first+i]);
                }
                for(std::size_t i=0;i<selected.markings().levels.size();++i)assert(selected.markings().levels[i].rg==ref->markings.levels[i].rg);
                uvCount+=part.asphalt.texture_uv.size()+part.gravel_uv[0].size()+part.gravel_uv[1].size();
            }
            assert(uvCount==count&&selected.intervals().empty()==selected.markings().levels.empty());
        };
        verifySelectedMaterials(mOwned,*mFullFrame,4620);
        assert(!materials->projectSelected(moved,mstream,*materialOwner,1,769,2,64,32));
        assert(!retained_materials->projectSelected(moved,mstream,*attached,1,769,2,64,32)&&!retained_materials->projectSelected(moved,mstream,*materialOwner,1,768,2,64,32));
        assert(mstream.update(*materialOwner,2,gap));const auto mGapFrame=mstream.snapshot();assert(mGapFrame);
        const auto mSplit=retained_materials->projectSelected(moved,mstream,*materialOwner,2,768,2,64,32);
        assert(mSplit&&mSplit->matchesFrame(*mGapFrame)&&mSplit->intervals().size()==2&&!mOwned.matchesFrame(*mGapFrame));
        assert(mSplit->intervals()[0].asphalt.ribbon.section_count==61&&mSplit->intervals()[1].asphalt.ribbon.first_section==62&&mSplit->intervals()[1].asphalt.ribbon.section_count==707);
        verifySelectedMaterials(*mSplit,*mGapFrame,4620);
        assert(!retained_materials->projectSelected(moved,mstream,*materialOwner,2,768,1,64,32));
        assert(mstream.update(*materialOwner,3,partialRoad));const auto mPartialFrame=mstream.snapshot();assert(mPartialFrame);
        const auto mOne=retained_materials->projectSelected(moved,mstream,*materialOwner,3,61,1,64,32);
        assert(mOne&&mOne->intervals().size()==1&&!mSplit->matchesFrame(*mPartialFrame));verifySelectedMaterials(*mOne,*mPartialFrame,372);
        assert(mstream.update(*materialOwner,4,farRoad));const auto mEmptyFrame=mstream.snapshot();assert(mEmptyFrame);
        const auto mEmpty=retained_materials->projectSelected(moved,mstream,*materialOwner,4,1,1,64,32);
        assert(mEmpty&&!mOne->matchesFrame(*mEmptyFrame));verifySelectedMaterials(*mEmpty,*mEmptyFrame,0);
        assert(mstream.detach(*materialOwner)&&!retained_materials->projectSelected(moved,mstream,*materialOwner,4,769,2,64,32));
        std::cout<<"PASS selected PBR source UVs: full/gap 4620, partial 372, empty zero / original exact source interval parity / single shared markings / stale, moved and budget guards\n";
        std::cout<<"PASS v0.1.1 exact PBR encoded source + actual strict material binding / 4620 separate texture UVs / original geometry, marking UV and mip bytes unchanged / six encoded PNG SHA / mutation and frame rejection\n";
#ifdef FORME_COASTAL_PNG_REAL
        namespace D=ForMeWorldCoastalTextureDecode;
        assert(!D::Owner::decode(*materials)); // previous moved-from encoded source
        auto decoded=D::Owner::decode(*retained_materials);assert(decoded&&decoded->decoded()&&!decoded->runtimeReady());
        auto rows=std::move(*decoded);assert(!decoded->decoded()&&!decoded->input(0)&&rows.decoded()&&!rows.input(2));
        assert(retained_materials->encodedMap(0,0)&&retained_materials->encodedMap(1,2));
        assert(!rows.buildMips(*p,wrong_version)&&rows.decoded());
        const auto chains=rows.buildMips(*p,*frame);assert(chains&&rows.decoded()&&chains->asphalt.levels.size()==11&&chains->gravel.levels.size()==11);
        const auto sameSelectedMips=[&](const M::SelectedPacket& selected,const ForMeWorldFrame::Snapshot& sourceFrame)
        {
            auto shared=rows.buildSelectedMips(selected,sourceFrame);assert(shared&&rows.decoded());
            const std::array<const M::Mips::Chain*,2> got{&shared->asphalt,&shared->gravel},expected{&chains->asphalt,&chains->gravel};
            for(std::size_t material=0;material<2;++material)
            {
                const auto& a=*got[material];const auto& b=*expected[material];
                assert(a.material_id==b.material_id&&a.manifest_sha256==b.manifest_sha256&&a.levels.size()==11&&a.levels.size()==b.levels.size());
                for(std::size_t level=0;level<a.levels.size();++level)
                {
                    const auto& x=a.levels[level];const auto& y=b.levels[level];
                    assert(x.width==y.width&&x.height==y.height&&x.base_srgb==y.base_srgb&&x.normal_gl==y.normal_gl&&x.roughness_linear==y.roughness_linear);
                }
            }
        };
        sameSelectedMips(mOwned,*mFullFrame);sameSelectedMips(*mSplit,*mGapFrame);
        assert(!rows.buildSelectedMips(*mSplit,*mEmptyFrame)&&!rows.buildSelectedMips(*mEmpty,*mEmptyFrame)&&!rows.buildSelectedMips(*mfull,*mFullFrame));
        std::cout<<"PASS selected PBR exact shared asphalt/gravel pair: 66 maps, byte-identical across full and split selection, no empty/stale chain\n";
        for(std::size_t m=0;m<2;++m)
        {
            const auto input=rows.input(m);assert(input);const auto& chain=m==0?chains->asphalt:chains->gravel;
            const std::array<std::span<const std::uint8_t>,3> original{input->base_srgb,input->normal_gl,input->roughness_linear};
            for(std::size_t k=0;k<3;++k){const auto& spec=M::FILES[3+4*m+k];std::array<M::Coast::Integrity::DeclaredFile,1> e{{{spec.path,D::RAW_SHA[3*m+k]}}};std::array<M::Coast::Integrity::SuppliedFile,1> s{{{spec.path,std::as_bytes(original[k])}}};assert(M::Coast::Integrity::contentsMatch(e,s));}
            assert(std::equal(chain.levels[0].base_srgb.begin(),chain.levels[0].base_srgb.end(),original[0].begin(),original[0].end())&&std::equal(chain.levels[0].normal_gl.begin(),chain.levels[0].normal_gl.end(),original[1].begin(),original[1].end())&&std::equal(chain.levels[0].roughness_linear.begin(),chain.levels[0].roughness_linear.end(),original[2].begin(),original[2].end()));
            for(std::size_t i=0;i<11;++i){const auto n=1024u>>i;const auto& level=chain.levels[i];assert(level.width==n&&level.height==n&&level.base_srgb.size()==3*n*n&&level.normal_gl.size()==3*n*n&&level.roughness_linear.size()==n*n);}
            const auto linear=[](double x){x/=255;return x<=.04045?x/12.92:std::pow((x+.055)/1.055,2.4);};
            const auto byte=[](double x){return int(std::floor(255*std::clamp(x,0.,1.)+.5));};
            for(std::size_t level=1;level<11;++level)
            {
                const auto block=1u<<level,n=1024u/block;const auto& dest=chain.levels[level];
                for(const auto xy:std::array<std::array<unsigned,2>,2>{{{0,0},{n-1,n-1}}})
                {
                    std::array<double,3> base{},norm{};double rough=0;
                    for(unsigned y=xy[1]*block;y<(xy[1]+1)*block;++y)for(unsigned x=xy[0]*block;x<(xy[0]+1)*block;++x)
                    {
                        const auto i=y*1024+x;std::array<double,3> v{};
                        for(unsigned k=0;k<3;++k){base[k]+=linear(original[0][3*i+k]);v[k]=2.*original[1][3*i+k]/255-1;}
                        const auto len=std::hypot(v[0],v[1],v[2]);for(unsigned k=0;k<3;++k)norm[k]+=v[k]/len;
                        rough+=original[2][i];
                    }
                    const auto i=xy[1]*n+xy[0];const double count=double(block)*block,len=std::hypot(norm[0],norm[1],norm[2]);
                    for(unsigned k=0;k<3;++k){const auto a=base[k]/count;assert(std::abs(int(dest.base_srgb[3*i+k])-byte(a<=.0031308?12.92*a:1.055*std::pow(a,1./2.4)-.055))<=1);assert(std::abs(int(dest.normal_gl[3*i+k])-byte((norm[k]/len+1)/2))<=1);}
                    assert(std::abs(int(dest.roughness_linear[i])-int(std::floor(rough/count+.5)))<=1);
                }
            }
        }
#ifdef FORME_COASTAL_NATIVE_SURROGATE
        namespace N=ForMeWorldCoastalNative;
        const auto before=FakeNative::allocations;
        assert(!N::Stage::build(moved,*retained_materials,rows,wrong_version,0,769,64,32)&&FakeNative::allocations==before);
        FakeNative::fail_after=0;assert(!N::Stage::build(moved,*retained_materials,rows,*frame,0,769,64,32)&&rows.decoded()&&retained_materials->encodedMap(0,0));
        FakeNative::fail_after=9;assert(!N::Stage::build(moved,*retained_materials,rows,*frame,0,769,64,32)&&rows.decoded()&&retained_materials->encodedMap(1,2));
        FakeNative::fail_after=-1;
        auto native=N::Stage::build(moved,*retained_materials,rows,*frame,0,769,64,32);assert(native&&native->matchesFrame(*frame)&&!native->runtimeReady());
        auto owned=std::move(*native);assert(!native->matchesFrame(*frame)&&owned.matchesFrame(*frame)&&!owned.matchesFrame(wrong_version));
        const std::array<const std::vector<std::array<float,2>>*,3> tex{&p->asphalt.texture_uv,&p->gravel_uv[0],&p->gravel_uv[1]};
        for(std::size_t s=0;s<3;++s){const auto uv=owned.textureUv(s);assert(uv.size()==1540);for(std::size_t i=0;i<uv.size();++i)assert(uv[i].mV[0]==(*tex[s])[i][0]&&uv[i].mV[1]==(*tex[s])[i][1]);}
        assert(owned.textureUv(3).empty()&&!owned.image(2,0,0)&&!owned.image(0,3,0)&&!owned.image(0,0,11));
        std::size_t native_bytes=0;
        for(std::size_t m=0;m<2;++m){const auto& chain=m==0?chains->asphalt:chains->gravel;for(std::size_t l=0;l<11;++l){const auto& level=chain.levels[l];const std::array<const std::vector<std::uint8_t>*,3> source{&level.base_srgb,&level.normal_gl,&level.roughness_linear};for(std::size_t k=0;k<3;++k){const auto* image=owned.image(m,k,l);assert(image&&image->getDataSize()==static_cast<S32>(source[k]->size())&&std::equal(source[k]->begin(),source[k]->end(),image->getData()));native_bytes+=source[k]->size();}}}
        assert(native_bytes==N::Stage::PBR_BYTES&&owned.road().paintImages()->levels()==7&&owned.road().surfaces().size()==3);
        // Exact selected PBR native owner (LL test-only types) from current
        // controller, one shared material pair regardless of interval count.
        ForMeWorldFrame::Controller nstream;const auto nOwner=nstream.attach("native-selected-pbr",identity,*moved.index());assert(nOwner&&nstream.update(*nOwner,1,full));
        const auto nFullFrame=nstream.snapshot();assert(nFullFrame);
        auto verifyNativeSelected=[&](const N::SelectedStage& actual,const ForMeWorldFrame::Snapshot& sourceFrame,std::size_t sectionBudget,std::size_t intervalBudget,std::size_t expectedUvCount)
        {
            assert(actual.matchesFrame(sourceFrame)&&!actual.runtimeReady());
            const auto original=moved.projectSelected(nstream,*nOwner,sourceFrame.origin.frame_sequence,sectionBudget,intervalBudget,64,32);
            const auto expected=retained_materials->projectSelected(moved,nstream,*nOwner,sourceFrame.origin.frame_sequence,sectionBudget,intervalBudget,64,32);
            assert(original&&expected&&actual.road().intervals().size()==expected->intervals().size());
            nativeParity(actual.road(),*original,sourceFrame);
            std::size_t uvCount=0;
            for(std::size_t i=0;i<expected->intervals().size();++i)
            {
                const auto& part=expected->intervals()[i];
                const std::array<const std::vector<std::array<float,2>>*,3> src{&part.asphalt.texture_uv,&part.gravel_uv[0],&part.gravel_uv[1]};
                for(std::size_t k=0;k<3;++k)
                {
                    const auto uv=actual.textureUv(i,k);assert(uv.size()==src[k]->size());
                    for(std::size_t v=0;v<uv.size();++v)assert(uv[v].mV[0]==(*src[k])[v][0]&&uv[v].mV[1]==(*src[k])[v][1]);
                    uvCount+=uv.size();
                }
            }
            assert(uvCount==expectedUvCount&&actual.textureUv(expected->intervals().size(),0).empty()&&actual.textureUv(0,3).empty());
            std::size_t bytes=0;
            for(std::size_t m=0;m<2;++m)
            {
                const auto& chain=m==0?chains->asphalt:chains->gravel;
                for(std::size_t l=0;l<chain.levels.size();++l)
                {
                    const auto& level=chain.levels[l];const std::array<const std::vector<std::uint8_t>*,3> src{&level.base_srgb,&level.normal_gl,&level.roughness_linear};
                    for(std::size_t k=0;k<3;++k)
                    {
                        const auto* image=actual.image(m,k,l);
                        if(expected->intervals().empty()){assert(!image);continue;}
                        assert(image&&image->getWidth()==level.width&&image->getHeight()==level.height&&image->getComponents()==(k==2?1:3)&&
                            image->getDataSize()==static_cast<S32>(src[k]->size())&&std::equal(src[k]->begin(),src[k]->end(),image->getData()));
                        bytes+=src[k]->size();
                    }
                }
            }
            assert(bytes==(expected->intervals().empty()?0:N::SelectedStage::PBR_BYTES)&&!actual.image(2,0,0)&&!actual.image(0,3,0)&&!actual.image(0,0,11));
        };
        auto selectedAlloc=FakeNative::allocations;
        auto nativePbrFull=N::SelectedStage::build(moved,*retained_materials,rows,nstream,*nOwner,1,769,2,64,32);
        assert(nativePbrFull&&FakeNative::allocations==selectedAlloc+73);
        verifyNativeSelected(*nativePbrFull,*nFullFrame,769,2,4620);
        auto nativePbrMoved=std::move(*nativePbrFull);
        assert(!nativePbrFull->matchesFrame(*nFullFrame)&&nativePbrFull->road().intervals().empty()&&nativePbrFull->textureUv(0,0).empty()&&!nativePbrFull->image(0,0,0));
        verifyNativeSelected(nativePbrMoved,*nFullFrame,769,2,4620);
        selectedAlloc=FakeNative::allocations;
        assert(!N::SelectedStage::build(moved,*retained_materials,rows,nstream,*attached,1,769,2,64,32)&&FakeNative::allocations==selectedAlloc);
        assert(!N::SelectedStage::build(moved,*retained_materials,*decoded,nstream,*nOwner,1,769,2,64,32)&&FakeNative::allocations==selectedAlloc);
        assert(!N::SelectedStage::build(moved,*retained_materials,rows,nstream,*nOwner,1,768,2,64,32)&&FakeNative::allocations==selectedAlloc);
        assert(nstream.update(*nOwner,2,gap));const auto nGapFrame=nstream.snapshot();assert(nGapFrame&&!nativePbrMoved.matchesFrame(*nGapFrame));
        selectedAlloc=FakeNative::allocations;
        auto nativePbrSplit=N::SelectedStage::build(moved,*retained_materials,rows,nstream,*nOwner,2,768,2,64,32);
        assert(nativePbrSplit&&nativePbrSplit->road().intervals().size()==2&&FakeNative::allocations==selectedAlloc+73);
        verifyNativeSelected(*nativePbrSplit,*nGapFrame,768,2,4620);
        assert(!N::SelectedStage::build(moved,*retained_materials,rows,nstream,*nOwner,2,768,1,64,32));
        const auto* retainedPbr=nativePbrSplit->image(1,2,0);
        FakeNative::fail_after=0;assert(!N::SelectedStage::build(moved,*retained_materials,rows,nstream,*nOwner,2,768,2,64,32));
        FakeNative::fail_after=11;assert(!N::SelectedStage::build(moved,*retained_materials,rows,nstream,*nOwner,2,768,2,64,32));
        FakeNative::fail_after=-1;
        assert(retainedPbr&&nativePbrSplit->image(1,2,0)==retainedPbr&&rows.decoded()&&retained_materials->encodedMap(1,2)&&nstream.snapshot()->origin.frame_sequence==2);
        verifyNativeSelected(*nativePbrSplit,*nGapFrame,768,2,4620);
        assert(nstream.update(*nOwner,3,partialRoad));const auto nOneFrame=nstream.snapshot();assert(nOneFrame&&!nativePbrSplit->matchesFrame(*nOneFrame));
        selectedAlloc=FakeNative::allocations;
        auto nativePbrOne=N::SelectedStage::build(moved,*retained_materials,rows,nstream,*nOwner,3,61,1,64,32);
        assert(nativePbrOne&&FakeNative::allocations==selectedAlloc+73);
        verifyNativeSelected(*nativePbrOne,*nOneFrame,61,1,372);
        assert(nstream.update(*nOwner,4,farRoad));const auto nEmptyFrame=nstream.snapshot();assert(nEmptyFrame&&!nativePbrOne->matchesFrame(*nEmptyFrame));
        selectedAlloc=FakeNative::allocations;
        auto nativePbrEmpty=N::SelectedStage::build(moved,*retained_materials,rows,nstream,*nOwner,4,1,1,64,32);
        assert(nativePbrEmpty&&nativePbrEmpty->road().intervals().empty()&&FakeNative::allocations==selectedAlloc);
        verifyNativeSelected(*nativePbrEmpty,*nEmptyFrame,1,1,0);
        assert(nstream.detach(*nOwner)&&!N::SelectedStage::build(moved,*retained_materials,rows,nstream,*nOwner,4,769,2,64,32));
        std::cout<<"PASS selected native CPU PBR owner: full/split 4620 UV, partial 372, empty zero / exactly 73 shared image allocations per nonempty, 0 empty / all native lanes and 66 PBR map bytes / two returned invalid images, move and stale guards (LL stand-ins)\n";
        std::cout<<"PASS actual archive/libpng/Boost plus test-only native CPU LL API / 4620 geometry/UVs / 66 PBR images exact byte parity, 7 paint levels / two injected returned-invalid allocations retain owners / stale and moved-from rejection\n";
#endif
        std::cout<<"PASS genuine pinned libpng six original top-down RGB/RGB/L maps, full byte SHA parity, both 11-level PBR mip chains, source preserved / wrong frame and moved-from rejection; 280 numeric sample comparisons\n";
#endif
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
    if args.native_surrogate:
        standin=work/'native_surrogate';standin.mkdir()
        # Test-only types: real libpng and archive code, no native allocation/locks/GL.
        headers={
            'linden_common.h': '#include <cstdint>\n#include <memory>\n#include <vector>\n#include <cstddef>\nusing U8=std::uint8_t;using U16=std::uint16_t;using S8=std::int8_t;using S32=std::int32_t;using F32=float;',
            'llmath.h': '#include "linden_common.h"',
            'llsimdmath.h':'#include "linden_common.h"\nclass alignas(16) LLVector4a {float v[4]{};public: LLVector4a()=default;LLVector4a(float a,float b,float c,float d):v{a,b,c,d}{} float operator[](S32 i) const{return v[i];}};',
            'v2math.h':'class LLVector2 {public:float mV[2]{};LLVector2()=default;LLVector2(float a,float b):mV{a,b}{}};',
            'llimage.h':'#include "linden_common.h"\nnamespace FakeNative {inline int fail_after=-1; inline std::size_t allocations=0;}\nclass LLImageRaw {U16 w,h;S8 c;std::vector<U8> data;public:LLImageRaw(U16 x,U16 y,S8 n):w(x),h(y),c(n){++FakeNative::allocations;if(FakeNative::fail_after==0)return;if(FakeNative::fail_after>0)--FakeNative::fail_after;data.resize(std::size_t(w)*h*c);} U16 getWidth()const{return w;} U16 getHeight()const{return h;} S8 getComponents()const{return c;} S32 getDataSize()const{return static_cast<S32>(data.size());} bool isBufferInvalid()const{return data.empty();} U8* getData(){return data.empty()?nullptr:data.data();} const U8* getData()const{return data.empty()?nullptr:data.data();}}; template<class T> class LLPointer {std::shared_ptr<T> p;public:LLPointer()=default;LLPointer(T* t):p(t){} T* get()const{return p.get();} T* operator->()const{return p.get();} explicit operator bool()const{return bool(p);} }; struct LLImageDataLock{explicit LLImageDataLock(LLImageRaw*){}};struct LLImageDataSharedLock{explicit LLImageDataSharedLock(const LLImageRaw*){}};'}
        for name,value in headers.items(): (standin/name).write_text('#pragma once\n'+value+'\n')
    subprocess.run(['g++','-std=c++20','-O2','-Wall','-Wextra','-Werror',*(['-I',str(standin),'-DFORME_COASTAL_NATIVE_SURROGATE',*[str(VIEW/name) for name in ('formeworldcoastalnative.cpp','formeworldcoastalnativeselected.cpp','formeworldroadnative.cpp','formeworldroadnativeselected.cpp','formeworldroadsource.cpp')]] if args.native_surrogate else []),'-I',str(VIEW),'-isystem',str(boost/'include'),'-isystem',str(zlib/'include/zlib-ng'),str(source),*[str(VIEW/name) for name in ('formeworldcoastalarchive.cpp','formeworldpackagejson.cpp','formeworldpackageintegrity.cpp','formeworldlicensedfacadesource.cpp')],*(['-DFORME_COASTAL_MATERIALS',str(VIEW/'formeworldcoastalmaterials.cpp')] if args.materials else []),*(['-DFORME_COASTAL_PNG_REAL','-isystem',str(png/'include/libpng16'),str(VIEW/'formeworldcoastaltexturedecode.cpp')] if args.png_prefix else []),str(b),*([str(png_lib)] if args.png_prefix else []),str(l),'-lcrypto','-pthread','-o',str(exe)],check=True)
    subprocess.run([str(exe),str(archive),'0.1.1' if v011 else '0.1.0'],check=True)
print(f'PASS independent all {61 if v011 else 58} ZIP CRC / {60 if v011 else 57} inventory SHA; coastal reader decodes {15 if v011 else 14} selected members')
