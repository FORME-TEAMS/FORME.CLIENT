/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "linden_common.h"
#include "../formeworldcoastalnative.h"
#include "../formeworldcoastaltangents.h"
#include "../formeworldcoastalupload.h"
#include "../formeworldcoastalselectedupload.h"
#include "../formeworldcoastalgpusmoke.h"
#include "../formeworldcoastalstartup.h"
#include <cstring>
#include <cmath>
#include "lltut.h"
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <type_traits>

namespace tut
{
namespace N=ForMeWorldCoastalNative;
namespace T=ForMeWorldCoastalTangents;
namespace U=ForMeWorldCoastalUpload;
namespace G=ForMeWorldCoastalGpuSmoke;
namespace S=ForMeWorldCoastalStartup;
namespace M=ForMeWorldCoastalMaterials;
namespace C=ForMeWorldCoastalArchive;
namespace D=ForMeWorldCoastalTextureDecode;
struct coastal_native_data {};
typedef test_group<coastal_native_data> coastal_native_t;
typedef coastal_native_t::object coastal_native_object_t;
coastal_native_t coastal_native_tests("ForMeWorldCoastalNativeAcceptance");

template<> template<>
void coastal_native_object_t::test<1>()
{
    static_assert(!std::is_copy_constructible_v<N::Stage> && std::is_move_constructible_v<N::Stage>);
    // This test target is explicitly configured with a user-supplied path.
    // No implicit discovery or pass/skip when absent. Never enters a viewer
    // session, installs files, starts GL or changes the live region mapping.
#if LL_WINDOWS
    const auto* configured=_wgetenv(L"FORME_COASTAL_NATIVE_ACCEPTANCE_ARCHIVE");
#else
    const auto* configured=std::getenv("FORME_COASTAL_NATIVE_ACCEPTANCE_ARCHIVE");
#endif
    ensure("explicit archive environment is required",configured && *configured);
    const std::filesystem::path path(configured);
    std::ifstream input(path,std::ios::binary);
    ensure("archive opened",static_cast<bool>(input));
    std::vector<std::byte> bytes(C::ARCHIVE_V011_BYTES);
    ensure("archive exact length",static_cast<bool>(input.read(reinterpret_cast<char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()))) && input.peek()==std::char_traits<char>::eof());
    auto road=C::Owner::decode(bytes);ensure("whole archive SHA and road source accepted",road.has_value() && road->index() && road->index()->size()==10);
    auto materials=M::Owner::decode(bytes,*road);ensure("exact PBR sources retained",materials.has_value());
    std::vector<std::byte>().swap(bytes);
    auto rows=D::Owner::decode(*materials);ensure("actual PNG decode and full byte pin",rows.has_value() && rows->decoded());
    const auto identity=road->index()->identity();
    ForMeWorldFrame::Controller controller;
    const auto attachment=controller.attach("coastal-native-acceptance",identity,*road->index());ensure("frame owner",attachment.has_value());
    ForMeWorldFrame::Inputs full{{6000,4096,100},{0,0},0,8192,8192,10,{}};
    ensure("frame selection",controller.update(*attachment,1,full));
    const auto frame=controller.snapshot();ensure("ten selected source tiles",frame.has_value() && frame->plan.selected.size()==10);
    ensure("wrong archive batch sequence refused",!road->retainSelectedTerrain(controller,*attachment,2));
    ensure("selected archive terrain batch",road->retainSelectedTerrain(controller,*attachment,1));
    for (const auto& selected:frame->plan.selected)
    {
        const auto terrain=road->terrain(selected.tile.id);
        ensure("verified selected archive terrain retained",terrain.has_value() &&
            controller.copyTerrainSource(*attachment,1,terrain->tile,terrain->resolution,terrain->sha256).has_value());
    }
    const auto source=materials->project(*road,*frame,0,769,64,32);ensure("all road material sections",source.has_value());
    const auto chains=rows->buildMips(*source,*frame);ensure("reference CPU mips",chains.has_value());
    auto stage=N::Stage::build(*road,*materials,*rows,*frame,0,769,64,32);
    ensure("actual native CPU stage",stage.has_value() && stage->matchesFrame(*frame) && !stage->runtimeReady());
    ensure("three native surfaces and seven marking mips",stage->road().surfaces().size()==3 && stage->road().paintImages() && stage->road().paintImages()->levels()==7);
    const std::array<const std::vector<std::array<float,2>>*,3> tex{&source->asphalt.texture_uv,&source->gravel_uv[0],&source->gravel_uv[1]};
    for (std::size_t s=0;s<3;++s)
    {
        const auto uv=stage->textureUv(s);ensure("actual LLVector2 count",uv.size()==1540 && stage->road().surfaces()[s].positions().size()==1540 && stage->road().surfaces()[s].indices().size()==4614);
        for (std::size_t i=0;i<uv.size();++i)ensure("separate native PBR UV parity",uv[i].mV[0]==(*tex[s])[i][0] && uv[i].mV[1]==(*tex[s])[i][1]);
    }
    std::size_t pixels=0;
    for (std::size_t m=0;m<2;++m)
    {
        const auto& chain=m==0?chains->asphalt:chains->gravel;
        for (std::size_t l=0;l<11;++l)
        {
            const auto& level=chain.levels[l];
            const std::array<const std::vector<std::uint8_t>*,3> expected{&level.base_srgb,&level.normal_gl,&level.roughness_linear};
            for (std::size_t k=0;k<3;++k)
            {
                const auto* image=stage->image(m,k,l);ensure("actual native image exists",image!=nullptr);
                LLImageDataSharedLock lock(image);
                ensure("native mip byte parity",!image->isBufferInvalid() && image->getWidth()==level.width && image->getHeight()==level.height && image->getComponents()==(k==2?1:3) && image->getDataSize()==static_cast<S32>(expected[k]->size()) && image->getData() && std::equal(expected[k]->begin(),expected[k]->end(),image->getData()));
                pixels+=expected[k]->size();
            }
        }
    }
    ensure("66 native PBR images total logical bytes",pixels==N::Stage::PBR_BYTES);
    auto moved=std::move(*stage);ensure("moved owner invalid",!stage->matchesFrame(*frame) && moved.matchesFrame(*frame));
    auto basis=T::Stage::build(std::move(moved),*frame);
    ensure("all PBR tangent corners",basis.has_value() && basis->matchesFrame(*frame) && !moved.matchesFrame(*frame));
    std::size_t corners=0;
    for(std::size_t s=0;s<3;++s)
    {
        const auto& original=basis->source()->road().surfaces()[s];
        const auto tangents=basis->tangents(s);
        ensure("original indexed corner order retained",tangents.size()==original.indices().size() && tangents.size()==4614);
        for(std::size_t i=0;i<tangents.size();++i)
        {
            const auto& v=tangents[i];const auto& n=original.normals()[original.indices()[i]];
            const double length=std::hypot(double(v[0]),double(v[1]),double(v[2]));
            const double dot=double(v[0])*n[0]+double(v[1])*n[1]+double(v[2])*n[2];
            ensure("unit orthogonal PBR tangent and handedness",std::abs(length-1)<5e-4 && std::abs(dot)<5e-4 && (v[3]==1.f||v[3]==-1.f));
        }
        corners+=tangents.size();
    }
    ensure("13842 corners exactly",corners==T::Stage::MAX_CORNERS);
    auto tangentOwner=std::move(*basis);
    ensure("tangent owner move",!basis->matchesFrame(*frame) && tangentOwner.matchesFrame(*frame));
    auto upload=U::Stage::build(std::move(tangentOwner),*frame);
    ensure("renderer layout stage",upload.has_value() && upload->matchesFrame(*frame) && !tangentOwner.matchesFrame(*frame) && !upload->runtimeReady());
    std::size_t vbBytes=0,ibBytes=0;
    for(std::size_t s=0;s<3;++s)
    {
        const auto* packet=upload->packet(s);const auto* native=upload->source()->source();
        const auto& original=native->road().surfaces()[s];const auto pbr=native->textureUv(s);
        const auto tangents=upload->source()->tangents(s);
        ensure("expanded renderer packet",packet && packet->indices.size()==4614 && packet->vertices.size()==64*4614);
        for(std::size_t i=0;i<packet->indices.size();++i)
        {
            const auto j=original.indices()[i];
            const auto match=[&](U32 attribute,const auto& value)
            {
                const std::size_t offset=packet->offsets[attribute]+i*sizeof(value);
                return offset<=packet->vertices.size() && sizeof(value)<=packet->vertices.size()-offset &&
                    std::memcmp(packet->vertices.data()+offset,&value,sizeof(value))==0;
            };
            ensure("renderer corner exact position, normal, PBR UV, marking UV and tangent",
                packet->indices[i]==i && match(LLVertexBuffer::TYPE_VERTEX,original.positions()[j]) &&
                match(LLVertexBuffer::TYPE_NORMAL,original.normals()[j]) &&
                match(LLVertexBuffer::TYPE_TEXCOORD0,pbr[j]) && match(LLVertexBuffer::TYPE_TEXCOORD1,original.uv()[j]) &&
                match(LLVertexBuffer::TYPE_TANGENT,tangents[i]));
        }
        vbBytes+=packet->vertices.size();ibBytes+=packet->indices.size()*sizeof(U16);
    }
    ensure("exact renderer byte budget",vbBytes==U::MAX_VERTEX_BYTES && ibBytes==U::MAX_INDEX_BYTES && !upload->packet(3));
    auto uploadOwner=std::move(*upload);
    ensure("renderer move invalidates old owner",!upload->matchesFrame(*frame) && uploadOwner.matchesFrame(*frame));
    const auto notOpted=G::run(uploadOwner,*frame,false);
    ensure("GPU diagnostic defaults to no calls",notOpted.status==G::Status::NotOptedIn && !notOpted.context_generation && !notOpted.texture_levels && !notOpted.vertex_buffers && !notOpted.index_buffers);
    // This standalone CPU acceptance test never creates a GL context.
    const auto absentContext=G::run(uploadOwner,*frame,true);
    ensure("GPU diagnostic refuses absent context",absentContext.status==G::Status::InvalidContext && !absentContext.texture_levels && !absentContext.vertex_buffers && !absentContext.index_buffers);
    const auto notRequested=S::run(nullptr);
    ensure("startup diagnostic absent opt-in",notRequested.status==S::Status::NotRequested && notRequested.mayContinue());
    const auto startupNoContext=S::run(configured);
    ensure("startup refuses absent context before archive",startupNoContext.status==S::Status::InvalidContext && startupNoContext.mayContinue());
    S::Result badLifecycle;badLifecycle.status=S::Status::ContextChanged;
    ensure("startup cannot continue after context change",!badLifecycle.mayContinue());
    S::Result badCleanup;badCleanup.gpu.status=G::Status::CleanupFailed;
    ensure("startup cannot continue after cleanup failure",!badCleanup.mayContinue());
    ensure("GPU refusal retains CPU source",uploadOwner.matchesFrame(*frame));
    // Deliberate diagnostic rebase outside authored world, not a game camera.
    ForMeWorldFrame::Inputs rebase{{-6000,13000,200},{0,0},0,30000,30000,10,{}};
    ensure("rebase accepted",controller.update(*attachment,2,rebase));const auto rebased=controller.snapshot();
    ensure("stale stage rejected",rebased.has_value() && rebased->origin.origin_generation>frame->origin.origin_generation && !uploadOwner.matchesFrame(*rebased));
    const auto staleGpu=G::run(uploadOwner,*rebased,true);
    ensure("GPU diagnostic rejects stale source before GL",staleGpu.status==G::Status::InvalidSource && !staleGpu.context_generation && !staleGpu.texture_levels);
    ensure("same ten tiles after rebase",rebased->plan.selected.size()==10);
    ensure("stale archive batch refused after rebase",!road->retainSelectedTerrain(controller,*attachment,1));
    ensure("current retained batch is idempotent",road->retainSelectedTerrain(controller,*attachment,2));
    const auto retained=road->terrain("T0705");
    ensure("rebase retains selected terrain under new sequence",retained.has_value() && controller.copyTerrainSource(*attachment,2,retained->tile,retained->resolution,retained->sha256).has_value() && !controller.copyTerrainSource(*attachment,1,retained->tile,retained->resolution,retained->sha256));
    auto rebuilt=N::Stage::build(*road,*materials,*rows,*rebased,0,1,16,16);ensure("one native section after rebase",rebuilt.has_value() && rebuilt->matchesFrame(*rebased));
    ensure("stale frame refuses tangent transfer",!T::Stage::build(std::move(*rebuilt),*frame) && rebuilt->matchesFrame(*rebased));
    auto partialBasis=T::Stage::build(std::move(*rebuilt),*rebased);
    ensure("rebased one-section tangent stage",partialBasis.has_value() && partialBasis->matchesFrame(*rebased) && partialBasis->tangents(0).size()==6 && partialBasis->tangents(1).size()==6 && partialBasis->tangents(2).size()==6);
    ensure("stale frame refuses renderer transfer",!U::Stage::build(std::move(*partialBasis),*frame) && partialBasis->matchesFrame(*rebased));
    auto partialUpload=U::Stage::build(std::move(*partialBasis),*rebased);
    ensure("rebased renderer one-section packet",partialUpload.has_value() && partialUpload->matchesFrame(*rebased));
    for(std::size_t s=0;s<3;++s)ensure("one section exact layout",partialUpload->packet(s)->vertices.size()==384 && partialUpload->packet(s)->indices.size()==6);
    ForMeWorldFrame::Inputs partial{{6042,410,20},{0,0},0,0,0,1,{}};
    ensure("one tile selection",controller.update(*attachment,3,partial));const auto next=controller.snapshot();
    ensure("stale native stage after tile eviction",next.has_value() && next->plan.selected.size()==1 && !partialUpload->matchesFrame(*next));
    const auto t=road->terrain("T0705");ensure("evicted terrain inaccessible",t.has_value() && !controller.copyTerrainSource(*attachment,3,t->tile,t->resolution,t->sha256));
    ensure("partial frame hydrates only selected archive terrain",road->retainSelectedTerrain(controller,*attachment,3));
    const auto selectedTerrain=road->terrain(next->plan.selected.front().tile.id);
    ensure("partial selected terrain available",selectedTerrain.has_value() &&
        controller.copyTerrainSource(*attachment,3,selectedTerrain->tile,selectedTerrain->resolution,selectedTerrain->sha256).has_value());
    ensure("partial frame does not resurrect evicted terrain",!controller.copyTerrainSource(*attachment,3,t->tile,t->resolution,t->sha256));
    ensure("full road refused on partial selection",!N::Stage::build(*road,*materials,*rows,*next,0,769,64,32));
    ensure("detach native frame owner",controller.detach(*attachment) && !controller.snapshot());
    // Selected native PBR -> real Mikk -> exact CPU renderer layout.
    // No context is created here. Complete and disconnected intervals use
    // the same corner layout, shared images, and bounded aggregate budget.
    ForMeWorldFrame::Controller stream;const auto streamOwner=stream.attach("selected-upload",identity,*road->index());
    ensure("selected upload owner",streamOwner.has_value()&&stream.update(*streamOwner,1,full));
    const auto selectedFullFrame=stream.snapshot();ensure("selected full frame",selectedFullFrame.has_value());
    auto nativeFull=N::SelectedStage::build(*road,*materials,*rows,stream,*streamOwner,1,769,2,64,32);
    ensure("native selected full",nativeFull.has_value()&&nativeFull->matchesFrame(*selectedFullFrame));
    ensure("foreign snapshot refused without consuming source",!U::SelectedStage::build(std::move(*nativeFull),*frame)&&nativeFull->matchesFrame(*selectedFullFrame));
    auto fullUpload=U::SelectedStage::build(std::move(*nativeFull),*selectedFullFrame);
    ensure("selected full upload",fullUpload.has_value()&&fullUpload->matchesFrame(*selectedFullFrame)&&!nativeFull->matchesFrame(*selectedFullFrame)&&!fullUpload->runtimeReady());
    auto checkSelectedLayout=[&](const U::SelectedStage& prepared,const ForMeWorldFrame::Snapshot& sourceFrame,std::size_t intervalCount,std::size_t expectedCorners)
    {
        ensure("selected upload frame and interval count",prepared.matchesFrame(sourceFrame)&&prepared.intervals()==intervalCount&&prepared.source());
        const auto* src=prepared.source();std::size_t total=0;
        for(std::size_t i=0;i<intervalCount;++i)
        {
            const auto& group=src->road().intervals()[i];ensure("three source surfaces",group.surfaces().size()==3);
            for(std::size_t s=0;s<3;++s)
            {
                const auto* packet=prepared.packet(i,s);const auto& surface=group.surfaces()[s];const auto uv=src->textureUv(i,s);
                const auto n=surface.indices().size();
                ensure("selected exact layout shape and offsets",packet&&packet->indices.size()==n&&packet->vertices.size()==64*n&&
                    packet->offsets[LLVertexBuffer::TYPE_VERTEX]==0&&packet->offsets[LLVertexBuffer::TYPE_NORMAL]==16*n&&
                    packet->offsets[LLVertexBuffer::TYPE_TEXCOORD0]==32*n&&packet->offsets[LLVertexBuffer::TYPE_TEXCOORD1]==40*n&&
                    packet->offsets[LLVertexBuffer::TYPE_TANGENT]==48*n);
                for(std::size_t corner=0;corner<n;++corner)
                {
                    const auto j=surface.indices()[corner];
                    auto equalLane=[&](U32 attribute,const auto& value)
                    {
                        const auto offset=packet->offsets[attribute]+corner*sizeof(value);
                        return offset<=packet->vertices.size()&&sizeof(value)<=packet->vertices.size()-offset&&
                            std::memcmp(packet->vertices.data()+offset,&value,sizeof(value))==0;
                    };
                    ensure("selected exact native position/normal/PBR UV/marking UV",packet->indices[corner]==corner&&
                        equalLane(LLVertexBuffer::TYPE_VERTEX,surface.positions()[j])&&equalLane(LLVertexBuffer::TYPE_NORMAL,surface.normals()[j])&&
                        equalLane(LLVertexBuffer::TYPE_TEXCOORD0,uv[j])&&equalLane(LLVertexBuffer::TYPE_TEXCOORD1,surface.uv()[j]));
                    std::array<float,4> tangent{};
                    std::memcpy(tangent.data(),packet->vertices.data()+packet->offsets[LLVertexBuffer::TYPE_TANGENT]+corner*sizeof(tangent),sizeof(tangent));
                    const auto& normal=surface.normals()[j];
                    const double length=std::hypot(double(tangent[0]),double(tangent[1]),double(tangent[2]));
                    const double dot=double(tangent[0])*normal[0]+double(tangent[1])*normal[1]+double(tangent[2])*normal[2];
                    ensure("selected Mikk corner unit, orthogonal, signed",std::abs(length-1)<5e-4&&std::abs(dot)<5e-4&&(tangent[3]==1.f||tangent[3]==-1.f));
                }
                total+=n;
            }
        }
        ensure("aggregate exact corner budget",total==expectedCorners&&!prepared.packet(intervalCount,0)&&!prepared.packet(0,3));
        if(intervalCount)ensure("selected shared image owner retained",src->road().paintImages()&&src->road().paintImages()->levels()==7&&src->image(0,0,0)&&src->image(1,2,10));
        else ensure("empty image-free layout",!src->road().paintImages()&&!src->image(0,0,0));
    };
    checkSelectedLayout(*fullUpload,*selectedFullFrame,1,13842);
    // Identical complete source geometry, camera origin and Mikk/layout path
    // must produce byte-for-byte identical legacy single-corridor packets.
    for(std::size_t s=0;s<3;++s)
    {
        const auto* a=fullUpload->packet(0,s);const auto* b=uploadOwner.packet(s);
        ensure("complete selected equals legacy renderer packet",a&&b&&a->offsets==b->offsets&&a->indices==b->indices&&a->vertices==b->vertices);
    }
    auto movedFull=std::move(*fullUpload);
    ensure("selected renderer move invalidates old stage",!fullUpload->matchesFrame(*selectedFullFrame)&&!fullUpload->source()&&!fullUpload->packet(0,0));
    checkSelectedLayout(movedFull,*selectedFullFrame,1,13842);
    ForMeWorldFrame::Inputs splitInput{{0,4096,100},{0,0},0,8192,8192,9,{}};
    ensure("selected gap frame",stream.update(*streamOwner,2,splitInput));const auto splitFrame=stream.snapshot();
    ensure("selected gap omits T0006",splitFrame.has_value()&&!ForMeWorldTerrainProjection::selectedTile(*splitFrame,"T0006")&&!movedFull.matchesFrame(*splitFrame));
    auto nativeSplit=N::SelectedStage::build(*road,*materials,*rows,stream,*streamOwner,2,768,2,64,32);
    ensure("selected split source",nativeSplit.has_value()&&nativeSplit->road().intervals().size()==2);
    auto splitUpload=U::SelectedStage::build(std::move(*nativeSplit),*splitFrame);
    ensure("selected split upload",splitUpload.has_value());
    checkSelectedLayout(*splitUpload,*splitFrame,2,13824);
    ensure("split original intervals preserved",splitUpload->source()->road().intervals()[0].surfaces()[0].sectionCount()==61&&
        splitUpload->source()->road().intervals()[1].surfaces()[0].firstSection()==62&&splitUpload->source()->road().intervals()[1].surfaces()[0].sectionCount()==707);
    ensure("selected partial frame",stream.update(*streamOwner,3,partial));const auto oneFrame=stream.snapshot();
    ensure("split stale",oneFrame.has_value()&&!splitUpload->matchesFrame(*oneFrame));
    auto nativeOne=N::SelectedStage::build(*road,*materials,*rows,stream,*streamOwner,3,61,1,64,32);ensure("selected one tile native",nativeOne.has_value());
    auto oneUpload=U::SelectedStage::build(std::move(*nativeOne),*oneFrame);ensure("one tile selected renderer",oneUpload.has_value());
    checkSelectedLayout(*oneUpload,*oneFrame,1,1098);
    ForMeWorldFrame::Inputs emptyInput{{30000,30000,100},{0,0},0,0,0,1,{}};
    ensure("selected empty frame",stream.update(*streamOwner,4,emptyInput));const auto emptyFrame=stream.snapshot();
    ensure("one tile stage stale",emptyFrame.has_value()&&!oneUpload->matchesFrame(*emptyFrame));
    auto nativeEmpty=N::SelectedStage::build(*road,*materials,*rows,stream,*streamOwner,4,1,1,64,32);ensure("selected empty native",nativeEmpty.has_value());
    auto emptyUpload=U::SelectedStage::build(std::move(*nativeEmpty),*emptyFrame);ensure("selected empty renderer",emptyUpload.has_value());
    checkSelectedLayout(*emptyUpload,*emptyFrame,0,0);
    auto movedEmpty=std::move(*emptyUpload);ensure("moved empty preserves association",!emptyUpload->source()&&!emptyUpload->matchesFrame(*emptyFrame)&&movedEmpty.matchesFrame(*emptyFrame));
    ensure("selected stream detached",stream.detach(*streamOwner));
    ensure("encoded and decoded sources preserved",materials->encodedMap(1,2).has_value() && rows->decoded());
}
}
