/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "linden_common.h"
#ifdef FORME_COASTAL_FAKE_GL_TEST
#include "llgl.h"
#endif
#include "../formeworldcoastalnative.h"
#include "../formeworldcoastaltangents.h"
#include "../formeworldcoastalupload.h"
#include "../formeworldcoastalselectedupload.h"
#include "../formeworldcoastalgltf.h"
#include "../formeworldcoastaldraw.h"
#include "../formeworldcoastalstock.h"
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
    // Native-character flag values on both Windows and POSIX. No archive
    // path means off even if a selection flag is present.
    const std::filesystem::path selectGap("1"),selectLegacy("0"),selectGltf("2"),selectStock("3"),selectEmpty;
    const std::array<std::filesystem::path,4> badSelections{
        std::filesystem::path("yes"),std::filesystem::path("01"),std::filesystem::path("4"),std::filesystem::path("1 ")};
    const auto selectedOff=S::run(nullptr,selectGap.c_str());
    ensure("selected startup alone remains off",selectedOff.status==S::Status::NotRequested&&selectedOff.gpu.status==G::Status::NotOptedIn&&selectedOff.mayContinue());
    for(const auto& flag:badSelections)
    {
        const auto bad=S::run(configured,flag.c_str());
        ensure("invalid selection refused before context or archive",bad.status==S::Status::InvalidSelection&&bad.mode==S::Mode::Invalid&&
            bad.gpu.status==G::Status::NotOptedIn&&bad.mayContinue());
    }
    const auto startupSelectedNoContext=S::run(configured,selectGap.c_str());
    ensure("selected startup needs actual desktop context",startupSelectedNoContext.status==S::Status::InvalidContext&&
        startupSelectedNoContext.mode==S::Mode::SelectedGap&&startupSelectedNoContext.mayContinue());
    const auto startupGltfNoContext=S::run(configured,selectGltf.c_str());
    ensure("stock glTF startup requires context",startupGltfNoContext.status==S::Status::InvalidContext&&startupGltfNoContext.mode==S::Mode::SelectedGltf);
    const auto startupStockNoContext=S::run(configured,selectStock.c_str());
    ensure("stock PBR startup requires context",startupStockNoContext.status==S::Status::InvalidContext&&startupStockNoContext.mode==S::Mode::SelectedStockPbr);
    for(const auto* flag:{selectLegacy.c_str(),selectEmpty.c_str()})
    {
        const auto legacy=S::run(configured,flag);
        ensure("zero and empty flag preserve legacy startup",legacy.status==S::Status::InvalidContext&&legacy.mode==S::Mode::LegacyFull);
    }
    ensure("startup mode/status names",std::string_view(S::modeName(S::Mode::SelectedGap))=="SelectedGap"&&
        std::string_view(S::modeName(S::Mode::LegacyFull))=="LegacyFull"&&std::string_view(S::statusName(S::Status::InvalidSelection))=="InvalidSelection");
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
    const auto selectedNotOpted=G::run(movedFull,*selectedFullFrame,false);
    ensure("selected GPU defaults off",selectedNotOpted.status==G::Status::NotOptedIn&&!selectedNotOpted.context_generation&&!selectedNotOpted.texture_levels&&!selectedNotOpted.vertex_buffers);
    const auto selectedNoContext=G::run(movedFull,*selectedFullFrame,true);
    ensure("selected GPU no desktop context",selectedNoContext.status==G::Status::InvalidContext&&!selectedNoContext.texture_levels&&!selectedNoContext.vertex_buffers);
#ifdef FORME_COASTAL_FAKE_GL_TEST
    // Test-only GL calls. The ordinary native acceptance target does not
    // define this macro and does not create or use a GL context.
    auto checkSelectedGpu=[&](const U::SelectedStage& prepared,const ForMeWorldFrame::Snapshot& sourceFrame,std::size_t intervalCount,std::size_t corners)
    {
        FakeGL::reset();const auto saved=FakeGL::state;
        ensure("selected opt-out makes zero GL calls",G::run(prepared,sourceFrame,false).status==G::Status::NotOptedIn&&FakeGL::calls==0&&FakeGL::state==saved);
        const auto report=G::run(prepared,sourceFrame,true);
        const auto bufferCount=static_cast<GLsizei>(6*intervalCount);
        ensure("selected GPU exact count and bytes",report.status==G::Status::Passed&&report.context_generation==1&&report.texture_levels==73&&
            report.texture_bytes==19584338&&report.vertex_buffers==3*intervalCount&&report.index_buffers==3*intervalCount&&
            report.vertex_bytes==64*corners&&report.index_bytes==2*corners);
        ensure("selected GPU exact generation/delete counts and state",FakeGL::generatedTextureCounts==std::vector<GLsizei>{7}&&
            FakeGL::deletedTextureCounts==std::vector<GLsizei>{7}&&FakeGL::generatedBufferCounts==std::vector<GLsizei>{bufferCount}&&
            FakeGL::deletedBufferCounts==std::vector<GLsizei>{bufferCount}&&FakeGL::clean()&&FakeGL::state==saved);
        const auto* native=prepared.source();std::size_t textureIndex=0;
        for(std::size_t m=0;m<2;++m)for(std::size_t k=0;k<3;++k)for(std::size_t l=0;l<11;++l)
        {
            const auto* im=native->image(m,k,l);const auto& observed=FakeGL::textureUploads.at(textureIndex++);
            const std::array<GLint,3> internal{GL_SRGB8,GL_RGB8,GL_R8};
            const std::array<GLenum,3> external{GL_RGB,GL_RGB,GL_RED};
            ensure("selected exact PBR texture payload",observed.level==static_cast<GLint>(l)&&observed.internal==internal[k]&&observed.external==external[k]&&
                observed.w==im->getWidth()&&observed.h==im->getHeight()&&observed.digest==FakeGL::digest(im->getData(),im->getDataSize()));
        }
        const auto& paint=*native->road().paintImages();
        for(std::size_t l=0;l<paint.levels();++l)
        {
            const auto* im=paint.level(l);const auto& observed=FakeGL::textureUploads.at(textureIndex++);
            ensure("selected exact shared marking payload",observed.level==static_cast<GLint>(l)&&observed.internal==GL_RGBA8&&observed.external==GL_RGBA&&
                observed.w==im->getWidth()&&observed.h==im->getHeight()&&observed.digest==FakeGL::digest(im->getData(),im->getDataSize()));
        }
        ensure("all 73 observed once",textureIndex==73&&textureIndex==FakeGL::textureUploads.size());
        for(std::size_t n=0;n<intervalCount;++n)for(std::size_t s=0;s<3;++s)
        {
            const auto* packet=prepared.packet(n,s);const auto slot=2*(3*n+s);
            const auto& vertex=FakeGL::bufferUploads.at(slot);const auto& index=FakeGL::bufferUploads.at(slot+1);
            ensure("selected per-interval exact GPU buffer payload",vertex.size==packet->vertices.size()&&index.size==packet->indices.size()*sizeof(U16)&&
                vertex.digest==FakeGL::digest(packet->vertices.data(),packet->vertices.size())&&index.digest==FakeGL::digest(packet->indices.data(),packet->indices.size()*sizeof(U16)));
        }
        ensure("exact selected buffer upload count",FakeGL::bufferUploads.size()==static_cast<std::size_t>(bufferCount));
    };
    checkSelectedGpu(movedFull,*selectedFullFrame,1,13842);
    // Previous single-corridor overload on the same true source still uses
    // only six buffers and seven textures and restores the original state.
    FakeGL::reset();const auto oldSaved=FakeGL::state;const auto oldGpu=G::run(uploadOwner,*frame,true);
    ensure("legacy GL count/state parity",oldGpu.status==G::Status::Passed&&oldGpu.texture_levels==73&&oldGpu.texture_bytes==19584338&&
        oldGpu.vertex_bytes==885888&&oldGpu.index_bytes==27684&&FakeGL::generatedBufferCounts==std::vector<GLsizei>{6}&&
        FakeGL::deletedBufferCounts==std::vector<GLsizei>{6}&&FakeGL::clean()&&FakeGL::state==oldSaved);
    FakeGL::reset();gGLManager.mInited=false;
#endif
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
    const auto staleSelected=G::run(movedFull,*splitFrame,true);
    ensure("selected stale before GL",staleSelected.status==G::Status::InvalidSource&&!staleSelected.context_generation&&!staleSelected.texture_levels);
#ifdef FORME_COASTAL_FAKE_GL_TEST
    FakeGL::reset();ensure("selected stale zero calls with active fake GL",G::run(movedFull,*splitFrame,true).status==G::Status::InvalidSource&&FakeGL::calls==0);
    checkSelectedGpu(*splitUpload,*splitFrame,2,13824);
    for(auto fault:{FakeGL::Fault::PartialBuffers,FakeGL::Fault::LateThrowBuffer,FakeGL::Fault::LateWrongBufferSize})
    {
        FakeGL::reset();const auto saved=FakeGL::state;FakeGL::fault=fault;
        const auto failed=G::run(*splitUpload,*splitFrame,true);
        ensure("selected split failure cleanup twelve names",failed.status==G::Status::UploadFailed&&FakeGL::clean()&&FakeGL::state==saved&&
            FakeGL::generatedBufferCounts==std::vector<GLsizei>{12}&&FakeGL::deletedBufferCounts==std::vector<GLsizei>{12}&&
            FakeGL::generatedTextureCounts==std::vector<GLsizei>{7}&&FakeGL::deletedTextureCounts==std::vector<GLsizei>{7}&&splitUpload->matchesFrame(*splitFrame));
        if(fault==FakeGL::Fault::LateThrowBuffer)ensure("late throw occurs inside second interval",FakeGL::bufferUploads.size()==7&&failed.vertex_buffers==4&&failed.index_buffers==3);
        if(fault==FakeGL::Fault::LateWrongBufferSize)ensure("late query occurs inside second interval",FakeGL::bufferUploads.size()==8&&failed.vertex_buffers==4&&failed.index_buffers==3);
    }
    for(auto fault:{FakeGL::Fault::RetireDuringBuffer,FakeGL::Fault::ReplaceDuringBuffer})
    {
        FakeGL::reset();FakeGL::fault=fault;const auto retired=G::run(*splitUpload,*splitFrame,true);
        ensure("selected context retirement in second interval forbids deletion/restoration",retired.status==G::Status::ContextRetired&&
            FakeGL::calls==FakeGL::retiredAt&&FakeGL::bufferUploads.size()==7&&FakeGL::generatedBufferCounts==std::vector<GLsizei>{12}&&
            FakeGL::deletedBufferCounts.empty()&&FakeGL::deletedTextureCounts.empty()&&retired.vertex_buffers==3&&retired.index_buffers==3);
    }
    FakeGL::reset();FakeGL::fault=FakeGL::Fault::Restore;const auto cleanup=G::run(*splitUpload,*splitFrame,true);
    ensure("selected cleanup failure reported",cleanup.status==G::Status::CleanupFailed&&FakeGL::clean()&&FakeGL::deletedBufferCounts==std::vector<GLsizei>{12});
    FakeGL::reset();gGLManager.mInited=false;
#endif
    ensure("selected partial frame",stream.update(*streamOwner,3,partial));const auto oneFrame=stream.snapshot();
    ensure("split stale",oneFrame.has_value()&&!splitUpload->matchesFrame(*oneFrame));
    auto nativeOne=N::SelectedStage::build(*road,*materials,*rows,stream,*streamOwner,3,61,1,64,32);ensure("selected one tile native",nativeOne.has_value());
    auto oneUpload=U::SelectedStage::build(std::move(*nativeOne),*oneFrame);ensure("one tile selected renderer",oneUpload.has_value());
    checkSelectedLayout(*oneUpload,*oneFrame,1,1098);
#ifdef FORME_COASTAL_FAKE_GL_TEST
    checkSelectedGpu(*oneUpload,*oneFrame,1,1098);
    FakeGL::reset();gGLManager.mInited=false;
#endif
    ForMeWorldFrame::Inputs emptyInput{{30000,30000,100},{0,0},0,0,0,1,{}};
    ensure("selected empty frame",stream.update(*streamOwner,4,emptyInput));const auto emptyFrame=stream.snapshot();
    ensure("one tile stage stale",emptyFrame.has_value()&&!oneUpload->matchesFrame(*emptyFrame));
    auto nativeEmpty=N::SelectedStage::build(*road,*materials,*rows,stream,*streamOwner,4,1,1,64,32);ensure("selected empty native",nativeEmpty.has_value());
    auto emptyUpload=U::SelectedStage::build(std::move(*nativeEmpty),*emptyFrame);ensure("selected empty renderer",emptyUpload.has_value());
    checkSelectedLayout(*emptyUpload,*emptyFrame,0,0);
    auto movedEmpty=std::move(*emptyUpload);ensure("moved empty preserves association",!emptyUpload->source()&&!emptyUpload->matchesFrame(*emptyFrame)&&movedEmpty.matchesFrame(*emptyFrame));
    ensure("selected empty refuses diagnostic before GL",G::run(movedEmpty,*emptyFrame,true).status==G::Status::InvalidSource);
#ifdef FORME_COASTAL_FAKE_GL_TEST
    FakeGL::reset();const auto beforeEmpty=FakeGL::state;
    const auto emptyOff=G::run(movedEmpty,*emptyFrame,false),emptyOn=G::run(movedEmpty,*emptyFrame,true);
    ensure("empty selected GL zero calls, no resources",emptyOff.status==G::Status::NotOptedIn&&emptyOn.status==G::Status::InvalidSource&&
        !emptyOn.context_generation&&!emptyOn.texture_levels&&!emptyOn.vertex_buffers&&FakeGL::calls==0&&FakeGL::clean()&&FakeGL::state==beforeEmpty&&
        FakeGL::generatedBufferCounts.empty()&&FakeGL::generatedTextureCounts.empty());
    // Exact local archive to chosen startup mode, without touching any
    // viewer scene. Fake GL verifies the upload and state lifecycle.
    FakeGL::reset();const auto initialState=FakeGL::state;
    for(const auto& flag:badSelections)
    {
        const auto bad=S::run(configured,flag.c_str());
        ensure("invalid flag zero GL calls",bad.status==S::Status::InvalidSelection&&bad.mode==S::Mode::Invalid&&FakeGL::calls==0&&FakeGL::state==initialState);
    }
    const std::filesystem::path relative("relative.fwp");
    ensure("selected relative path refused before GL",S::run(relative.c_str(),selectGap.c_str()).status==S::Status::FileRefused&&FakeGL::calls==0);
    ensure("selected flag alone still zero calls",S::run(nullptr,selectGap.c_str()).status==S::Status::NotRequested&&FakeGL::calls==0);
    const auto selectedStartup=S::run(configured,selectGap.c_str());
    ensure("selected startup exact archive to shared GPU fixture",selectedStartup.passed()&&selectedStartup.mayContinue()&&selectedStartup.mode==S::Mode::SelectedGap&&
        selectedStartup.gpu.texture_levels==73&&selectedStartup.gpu.texture_bytes==19584338&&selectedStartup.gpu.vertex_buffers==6&&selectedStartup.gpu.index_buffers==6&&
        selectedStartup.gpu.vertex_bytes==884736&&selectedStartup.gpu.index_bytes==27648&&FakeGL::clean()&&FakeGL::state==initialState&&
        FakeGL::generatedBufferCounts==std::vector<GLsizei>{12}&&FakeGL::deletedBufferCounts==std::vector<GLsizei>{12}&&
        FakeGL::generatedTextureCounts==std::vector<GLsizei>{7}&&FakeGL::deletedTextureCounts==std::vector<GLsizei>{7});
    ensure("selected startup exact first and second interval vertex sizes",FakeGL::bufferUploads.at(0).size==23424&&FakeGL::bufferUploads.at(6).size==271488);
    FakeGL::reset();const auto legacyState=FakeGL::state;const auto legacyStartup=S::run(configured);
    ensure("one-argument startup retains legacy full route",legacyStartup.passed()&&legacyStartup.mode==S::Mode::LegacyFull&&legacyStartup.gpu.texture_levels==73&&
        legacyStartup.gpu.vertex_bytes==885888&&legacyStartup.gpu.index_bytes==27684&&FakeGL::clean()&&FakeGL::state==legacyState&&
        FakeGL::generatedBufferCounts==std::vector<GLsizei>{6}&&FakeGL::deletedBufferCounts==std::vector<GLsizei>{6});
    for(auto fault:{FakeGL::Fault::RetireDuringBuffer,FakeGL::Fault::ReplaceDuringBuffer})
    {
        FakeGL::reset();FakeGL::fault=fault;const auto retired=S::run(configured,selectGap.c_str());
        ensure("selected startup refuses context retirement",retired.status==S::Status::ContextChanged&&retired.mode==S::Mode::SelectedGap&&
            retired.gpu.status==G::Status::ContextRetired&&!retired.mayContinue()&&FakeGL::calls==FakeGL::retiredAt&&
            FakeGL::generatedBufferCounts==std::vector<GLsizei>{12}&&FakeGL::deletedBufferCounts.empty()&&FakeGL::deletedTextureCounts.empty());
    }
    FakeGL::reset();FakeGL::fault=FakeGL::Fault::Restore;const auto cleanupStartup=S::run(configured,selectGap.c_str());
    ensure("selected startup refuses failed state restoration",cleanupStartup.status==S::Status::GpuAttempted&&cleanupStartup.mode==S::Mode::SelectedGap&&
        cleanupStartup.gpu.status==G::Status::CleanupFailed&&!cleanupStartup.mayContinue()&&FakeGL::deletedBufferCounts==std::vector<GLsizei>{12});
    FakeGL::reset();gGLManager.mInited=false;
#endif
    // Viewer glTF material layout requires packed RGB occlusion/roughness/
    // metallic. Metadata stays unbound; use saved matching immutable source
    // frames to check CPU conversion, not as proof of a current live frame.
    namespace GLTF=ForMeWorldCoastalGltf;
    using Material=LLGLTFMaterial;
    const auto* originalBase=movedFull.source()->image(0,0,0);
    const auto* originalNormal=movedFull.source()->image(1,1,0);
    const auto* originalPaint=movedFull.source()->road().paintImages()->level(0);
    ensure("wrong frame refuses glTF ownership transfer",!GLTF::Stage::build(std::move(movedFull),*splitFrame)&&movedFull.matchesFrame(*selectedFullFrame));
#ifdef FORME_COASTAL_FAKE_GL_TEST
    auto ormAlloc=FakeNative::allocations;
    FakeNative::fail_after=0;ensure("invalid first ORM image refuses transfer",!GLTF::Stage::build(std::move(movedFull),*selectedFullFrame)&&movedFull.matchesFrame(*selectedFullFrame)&&FakeNative::allocations==ormAlloc+1);
    ormAlloc=FakeNative::allocations;
    FakeNative::fail_after=15;ensure("invalid second material ORM refuses transfer",!GLTF::Stage::build(std::move(movedFull),*selectedFullFrame)&&movedFull.matchesFrame(*selectedFullFrame)&&FakeNative::allocations==ormAlloc+16);
    FakeNative::fail_after=-1;ormAlloc=FakeNative::allocations;
#endif
    auto gltfFull=GLTF::Stage::build(std::move(movedFull),*selectedFullFrame);
    ensure("full selected glTF material CPU stage",gltfFull.has_value()&&!movedFull.matchesFrame(*selectedFullFrame));
#ifdef FORME_COASTAL_FAKE_GL_TEST
    ensure("only 22 new ORM images allocated",FakeNative::allocations==ormAlloc+22);
#endif
    auto checkGltf=[&](const GLTF::Stage& stage,const ForMeWorldFrame::Snapshot& sourceFrame,std::size_t intervalCount)
    {
        ensure("glTF metadata and frame association",stage.matchesFrame(sourceFrame)&&!stage.runtimeReady()&&stage.source()&&stage.source()->intervals()==intervalCount);
        const auto* original=stage.source()->source();std::size_t bytes=0;
        for(std::size_t n=0;n<intervalCount;++n)
            for(std::size_t s=0;s<3;++s)
                ensure("ribbon and shoulders material assignment",stage.materialIndex(n,s)==std::optional<std::size_t>{s?1u:0u});
        ensure("invalid material mapping rejected",!stage.materialIndex(intervalCount,0)&&!stage.materialIndex(0,3)&&!stage.material(2));
        for(std::size_t m=0;m<2;++m)
        {
            const auto* metadata=stage.material(m);
            if(!intervalCount)
            {
                ensure("empty has no material or images",!metadata&&!stage.image(m,Material::GLTF_TEXTURE_INFO_BASE_COLOR,0)&&
                    !stage.image(m,Material::GLTF_TEXTURE_INFO_NORMAL,0)&&!stage.image(m,Material::GLTF_TEXTURE_INFO_METALLIC_ROUGHNESS,0));
                continue;
            }
            ensure("exact opaque dielectric factors",metadata&&metadata->mAlphaMode==Material::ALPHA_MODE_OPAQUE&&!metadata->mDoubleSided&&
                metadata->mMetallicFactor==0.f&&metadata->mRoughnessFactor==1.f&&metadata->mLocalTexDataDigest==0);
            for(std::size_t k=0;k<4;++k)ensure("white base factor",metadata->mBaseColor.mV[k]==1.f);
            for(std::size_t k=0;k<3;++k)ensure("zero emissive factor",metadata->mEmissiveColor.mV[k]==0.f);
            for(std::size_t k=0;k<Material::GLTF_TEXTURE_INFO_COUNT;++k)
            {
                const auto& t=metadata->mTextureTransform[k];
                ensure("no UUID or extra UV transform",metadata->mTextureId[k].isNull()&&t.mOffset.mV[0]==0&&t.mOffset.mV[1]==0&&
                    t.mScale.mV[0]==1&&t.mScale.mV[1]==1&&t.mRotation==0);
            }
            for(std::size_t l=0;l<11;++l)
            {
                const auto* rough=original->image(m,2,l);const auto* orm=stage.image(m,Material::GLTF_TEXTURE_INFO_METALLIC_ROUGHNESS,l);
                ensure("base and normal images shared without copy",stage.image(m,Material::GLTF_TEXTURE_INFO_BASE_COLOR,l)==original->image(m,0,l)&&
                    stage.image(m,Material::GLTF_TEXTURE_INFO_NORMAL,l)==original->image(m,1,l));
                ensure("packed ORM dimensions and source retention",rough&&orm&&orm!=rough&&orm->getWidth()==rough->getWidth()&&
                    orm->getHeight()==rough->getHeight()&&orm->getComponents()==3&&rough->getComponents()==1&&orm->getDataSize()==3*rough->getDataSize());
                std::vector<std::uint8_t> grey;
                {
                    LLImageDataSharedLock lock(rough);ensure("exact roughness data retained",rough->getData()!=nullptr);
                    grey.assign(rough->getData(),rough->getData()+rough->getDataSize());
                }
                {
                    LLImageDataSharedLock lock(orm);const auto* data=orm->getData();ensure("packed ORM pixels present",data!=nullptr);
                    for(std::size_t i=0;i<grey.size();++i)ensure("ORM neutral AO/exact roughness/dielectric",data[3*i]==255&&data[3*i+1]==grey[i]&&data[3*i+2]==0);
                    bytes+=static_cast<std::size_t>(orm->getDataSize());
                }
            }
            ensure("no emissive and no extra mip",!stage.image(m,Material::GLTF_TEXTURE_INFO_EMISSIVE,0)&&!stage.image(m,Material::GLTF_TEXTURE_INFO_METALLIC_ROUGHNESS,11));
        }
        ensure("one two-material packed ORM chain or empty",bytes==(intervalCount?GLTF::Stage::ORM_BYTES:0));
        if(intervalCount)ensure("original marking chain remains separate",original->road().paintImages()&&original->road().paintImages()->levels()==7);
    };
    checkGltf(*gltfFull,*selectedFullFrame,1);
    ensure("exact shared image identities",gltfFull->image(0,Material::GLTF_TEXTURE_INFO_BASE_COLOR,0)==originalBase&&
        gltfFull->image(1,Material::GLTF_TEXTURE_INFO_NORMAL,0)==originalNormal&&gltfFull->source()->source()->road().paintImages()->level(0)==originalPaint);
    auto gltfMoved=std::move(*gltfFull);
    ensure("glTF move invalidation",!gltfFull->source()&&!gltfFull->material(0)&&!gltfFull->image(0,Material::GLTF_TEXTURE_INFO_BASE_COLOR,0)&&!gltfFull->matchesFrame(*selectedFullFrame));
    checkGltf(gltfMoved,*selectedFullFrame,1);
    auto gltfSplit=GLTF::Stage::build(std::move(*splitUpload),*splitFrame);ensure("split selected glTF material stage",gltfSplit.has_value()&&!gltfMoved.matchesFrame(*splitFrame));
    checkGltf(*gltfSplit,*splitFrame,2);
    auto gltfPartial=GLTF::Stage::build(std::move(*oneUpload),*oneFrame);ensure("partial selected glTF material stage",gltfPartial.has_value());
    checkGltf(*gltfPartial,*oneFrame,1);
#ifdef FORME_COASTAL_FAKE_GL_TEST
    ormAlloc=FakeNative::allocations;
#endif
    auto gltfEmpty=GLTF::Stage::build(std::move(movedEmpty),*emptyFrame);ensure("empty selected glTF material stage",gltfEmpty.has_value());
    checkGltf(*gltfEmpty,*emptyFrame,0);
#ifdef FORME_COASTAL_FAKE_GL_TEST
    ensure("empty has zero ORM allocations",FakeNative::allocations==ormAlloc);
#endif
    // Stock glTF draw-range and sampler contract; no native scene objects,
    // UUID injection, shader binding or draw calls.
    namespace DRAW=ForMeWorldCoastalDraw;
    ensure("actual PBR sampler roles",DRAW::SLOTS[0].uniform==LLShaderMgr::DIFFUSE_MAP&&
        DRAW::SLOTS[1].uniform==LLShaderMgr::BUMP_MAP&&DRAW::SLOTS[2].uniform==LLShaderMgr::SPECULAR_MAP);
    ensure("stale glTF draw prep refuses ownership",!DRAW::Stage::build(std::move(gltfMoved),*splitFrame)&&gltfMoved.matchesFrame(*selectedFullFrame));
    auto drawFull=DRAW::Stage::build(std::move(gltfMoved),*selectedFullFrame);
    ensure("full stock glTF draw resources",drawFull.has_value()&&!gltfMoved.matchesFrame(*selectedFullFrame));
    auto verifyDraw=[&](const DRAW::Stage& stage,const ForMeWorldFrame::Snapshot& sourceFrame,std::size_t intervalCount,std::size_t expectedCorners)
    {
        ensure("draw prep valid matching frame",stage.matchesFrame(sourceFrame)&&!stage.runtimeReady()&&stage.ranges().size()==3*intervalCount&&stage.source());
        std::size_t corners=0;
        for(std::size_t i=0;i<stage.ranges().size();++i)
        {
            const auto& range=stage.ranges()[i];const auto* packet=stage.packet(i);
            ensure("exact LLDrawInfo-compatible range",packet&&packet==stage.source()->source()->packet(i/3,i%3)&&
                range.interval==i/3&&range.surface==i%3&&range.material==(i%3?1u:0u)&&range.mode==LLRender::TRIANGLES&&
                range.start==0&&range.offset==0&&range.count==packet->indices.size()&&range.end+1u==range.count);
            for(std::size_t k=0;k<packet->indices.size();++k)ensure("range sequential U16 corners",packet->indices[k]==k);
            corners+=range.count;
        }
        ensure("draw prep bound and invalid index",corners==expectedCorners&&!stage.packet(stage.ranges().size()));
        for(std::size_t m=0;m<2;++m)for(const auto& slot:DRAW::SLOTS)for(std::size_t l=0;l<11;++l)
        {
            const auto* image=stage.image(m,slot.uniform,l);
            ensure("exact shared shader sampler image",image==stage.source()->image(m,slot.texture,l)&&(!intervalCount||image));
        }
        ensure("emissive absent and marking separate",!stage.image(0,LLShaderMgr::EMISSIVE_MAP,0)&&
            (!intervalCount?!stage.markings():stage.markings()==&*stage.source()->source()->source()->road().paintImages()));
    };
    verifyDraw(*drawFull,*selectedFullFrame,1,13842);
    auto drawMoved=std::move(*drawFull);
    ensure("draw prep move invalidation",!drawFull->source()&&drawFull->ranges().empty()&&!drawFull->packet(0)&&!drawFull->markings()&&!drawFull->matchesFrame(*selectedFullFrame));
    verifyDraw(drawMoved,*selectedFullFrame,1,13842);
    auto drawSplit=DRAW::Stage::build(std::move(*gltfSplit),*splitFrame);ensure("split stock glTF draw resources",drawSplit.has_value()&&!drawMoved.matchesFrame(*splitFrame));
    verifyDraw(*drawSplit,*splitFrame,2,13824);
    auto drawPartial=DRAW::Stage::build(std::move(*gltfPartial),*oneFrame);ensure("partial stock glTF draw resources",drawPartial.has_value());
    verifyDraw(*drawPartial,*oneFrame,1,1098);
    auto drawEmpty=DRAW::Stage::build(std::move(*gltfEmpty),*emptyFrame);ensure("empty stock glTF draw resources",drawEmpty.has_value());
    verifyDraw(*drawEmpty,*emptyFrame,0,0);
    ensure("stock glTF draw prep diagnostic defaults off",G::run(drawMoved,*selectedFullFrame,false).status==G::Status::NotOptedIn);
    ensure("stock glTF draw prep requires context",G::run(*drawSplit,*splitFrame,true).status==G::Status::InvalidContext);
    ensure("stock glTF empty refusal",G::run(*drawEmpty,*emptyFrame,true).status==G::Status::InvalidSource);
#ifdef FORME_COASTAL_FAKE_GL_TEST
    FakeGL::reset();const auto drawState=FakeGL::state;const auto rgbUpload=G::run(*drawSplit,*splitFrame,true);
    ensure("packed ORM diagnostic exact counts/bytes",rgbUpload.status==G::Status::Passed&&rgbUpload.texture_levels==73&&rgbUpload.texture_bytes==25176742&&
        rgbUpload.vertex_buffers==6&&rgbUpload.index_buffers==6&&rgbUpload.vertex_bytes==884736&&rgbUpload.index_bytes==27648&&
        FakeGL::generatedBufferCounts==std::vector<GLsizei>{12}&&FakeGL::deletedBufferCounts==std::vector<GLsizei>{12}&&
        FakeGL::generatedTextureCounts==std::vector<GLsizei>{7}&&FakeGL::deletedTextureCounts==std::vector<GLsizei>{7}&&FakeGL::clean()&&FakeGL::state==drawState);
    std::vector<std::uint64_t> expectedTextureDigests;
    std::size_t uploadIndex=0;
    for(std::size_t m=0;m<2;++m)for(std::size_t k=0;k<DRAW::SLOTS.size();++k)for(std::size_t l=0;l<11;++l)
    {
        const auto* image=drawSplit->image(m,DRAW::SLOTS[k].uniform,l);const auto& observed=FakeGL::textureUploads.at(uploadIndex++);
        ensure("actual glTF sampler roles/packed RGB upload bytes",image&&image->getComponents()==3&&observed.internal==static_cast<GLint>(k==0?GL_SRGB8:GL_RGB8)&&
            observed.external==GL_RGB&&observed.digest==FakeGL::digest(image->getData(),image->getDataSize()));
        expectedTextureDigests.push_back(observed.digest);
    }
    for(std::size_t l=0;l<drawSplit->markings()->levels();++l)
    {
        const auto* image=drawSplit->markings()->level(l);const auto& observed=FakeGL::textureUploads.at(uploadIndex++);
        ensure("separate marking upload bytes",observed.internal==GL_RGBA8&&observed.external==GL_RGBA&&observed.digest==FakeGL::digest(image->getData(),image->getDataSize()));
        expectedTextureDigests.push_back(observed.digest);
    }
    ensure("all shared images uploaded once",uploadIndex==73&&FakeGL::textureUploads.size()==73);
    for(std::size_t i=0;i<drawSplit->ranges().size();++i)
    {
        const auto* packet=drawSplit->packet(i);
        ensure("draw-range packet upload exact bytes",FakeGL::bufferUploads.at(2*i).digest==FakeGL::digest(packet->vertices.data(),packet->vertices.size())&&
            FakeGL::bufferUploads.at(2*i+1).digest==FakeGL::digest(packet->indices.data(),packet->indices.size()*sizeof(U16)));
    }
    FakeGL::reset();ensure("packed empty/stale/opt-out zero calls",G::run(*drawEmpty,*emptyFrame,true).status==G::Status::InvalidSource&&
        G::run(drawMoved,*splitFrame,true).status==G::Status::InvalidSource&&G::run(*drawSplit,*splitFrame,false).status==G::Status::NotOptedIn&&FakeGL::calls==0);
    const auto rgbStartup=S::run(configured,selectGltf.c_str());
    ensure("actual mode 2 startup packed source path",rgbStartup.passed()&&rgbStartup.mode==S::Mode::SelectedGltf&&
        rgbStartup.gpu.texture_levels==73&&rgbStartup.gpu.texture_bytes==25176742&&rgbStartup.gpu.vertex_bytes==884736&&rgbStartup.gpu.index_bytes==27648&&
        FakeGL::generatedBufferCounts==std::vector<GLsizei>{12}&&FakeGL::deletedBufferCounts==std::vector<GLsizei>{12}&&FakeGL::clean());
    ensure("mode2 all shared texture levels present",FakeGL::textureUploads.size()==expectedTextureDigests.size());
    for(std::size_t i=0;i<expectedTextureDigests.size();++i)ensure("mode2 exact shared RGB ORM and paint bytes",FakeGL::textureUploads[i].digest==expectedTextureDigests[i]);
    FakeGL::reset();FakeGL::fault=FakeGL::Fault::LateThrowBuffer;
    const auto failedDraw=G::run(*drawSplit,*splitFrame,true);
    ensure("packed second interval throw cleanup",failedDraw.status==G::Status::UploadFailed&&FakeGL::clean()&&FakeGL::deletedBufferCounts==std::vector<GLsizei>{12});
    FakeGL::reset();gGLManager.mInited=false;
#endif
    // Audited stock opaque PBR reads normalized diffuse_color, and stock
    // vertex mask does not include the separate marking texture UV lane.
    namespace STOCK=ForMeWorldCoastalStock;
    ensure("stock mask matches viewer PBR attribute contract",STOCK::ATTRIBUTES==(LLVertexBuffer::MAP_VERTEX|LLVertexBuffer::MAP_NORMAL|
        LLVertexBuffer::MAP_TEXCOORD0|LLVertexBuffer::MAP_COLOR|LLVertexBuffer::MAP_TANGENT));
    ensure("stock wrong frame preserves original draw owner",!STOCK::Stage::build(std::move(drawMoved),*splitFrame)&&drawMoved.matchesFrame(*selectedFullFrame));
    auto stockFull=STOCK::Stage::build(std::move(drawMoved),*selectedFullFrame);
    ensure("full stock shader packet adaptation",stockFull.has_value()&&!drawMoved.matchesFrame(*selectedFullFrame));
    auto verifyStock=[&](const STOCK::Stage& stage,const ForMeWorldFrame::Snapshot& sourceFrame,std::size_t rangeCount,std::size_t cornersExpected,std::size_t bytesExpected)
    {
        ensure("stock packet frame and ranges",stage.matchesFrame(sourceFrame)&&!stage.runtimeReady()&&stage.ranges().size()==rangeCount&&stage.source());
        std::size_t corners=0,bytes=0;
        for(std::size_t i=0;i<rangeCount;++i)
        {
            const auto* packet=stage.packet(i);const auto* old=stage.source()->packet(i);
            ensure("stock packet indices unchanged",packet&&old&&packet->indices==old->indices);
            const auto n=packet->indices.size();const auto size=60*n+(n%4?8:0);
            ensure("stock exact aligned layout, no marking lane",STOCK::vertexBytes(n)==size&&packet->vertices.size()==size&&
                packet->offsets[LLVertexBuffer::TYPE_VERTEX]==0&&packet->offsets[LLVertexBuffer::TYPE_NORMAL]==16*n&&
                packet->offsets[LLVertexBuffer::TYPE_TEXCOORD0]==32*n&&packet->offsets[LLVertexBuffer::TYPE_TEXCOORD1]==0&&
                packet->offsets[LLVertexBuffer::TYPE_COLOR]==40*n&&packet->offsets[LLVertexBuffer::TYPE_TANGENT]==size-16*n&&
                old->offsets[LLVertexBuffer::TYPE_TEXCOORD1]==40*n);
            const auto laneEqual=[&](U32 a,std::size_t width)
            {return std::memcmp(packet->vertices.data()+packet->offsets[a],old->vertices.data()+old->offsets[a],width*n)==0;};
            ensure("stock four source lanes bit-identical",laneEqual(LLVertexBuffer::TYPE_VERTEX,16)&&laneEqual(LLVertexBuffer::TYPE_NORMAL,16)&&
                laneEqual(LLVertexBuffer::TYPE_TEXCOORD0,8)&&laneEqual(LLVertexBuffer::TYPE_TANGENT,16));
            const auto begin=packet->vertices.begin()+packet->offsets[LLVertexBuffer::TYPE_COLOR];
            ensure("every new RGBA multiplier white opaque",std::all_of(begin,begin+4*n,[](std::uint8_t v){return v==255;}));
            ensure("stock color alignment deterministic zero",std::all_of(begin+4*n,packet->vertices.begin()+packet->offsets[LLVertexBuffer::TYPE_TANGENT],[](std::uint8_t v){return v==0;}));
            corners+=n;bytes+=size;
        }
        ensure("stock exact total limit and ranges",corners==cornersExpected&&bytes==bytesExpected&&bytes<=STOCK::MAX_VERTEX_BYTES&&!stage.packet(rangeCount));
        ensure("independent marking source retained",rangeCount?stage.source()->markings()!=nullptr:stage.source()->markings()==nullptr);
    };
    verifyStock(*stockFull,*selectedFullFrame,3,13842,830544);
    auto stockMoved=std::move(*stockFull);ensure("stock move invalidation",!stockFull->source()&&!stockFull->packet(0)&&!stockFull->matchesFrame(*selectedFullFrame));
    verifyStock(stockMoved,*selectedFullFrame,3,13842,830544);
    auto stockSplit=STOCK::Stage::build(std::move(*drawSplit),*splitFrame);ensure("split stock adaptation",stockSplit.has_value()&&!stockMoved.matchesFrame(*splitFrame));
    verifyStock(*stockSplit,*splitFrame,6,13824,829488);
    auto stockPartial=STOCK::Stage::build(std::move(*drawPartial),*oneFrame);ensure("partial stock adaptation",stockPartial.has_value());
    verifyStock(*stockPartial,*oneFrame,3,1098,65904);
    auto stockEmpty=STOCK::Stage::build(std::move(*drawEmpty),*emptyFrame);ensure("empty stock adaptation",stockEmpty.has_value());
    verifyStock(*stockEmpty,*emptyFrame,0,0,0);
    ensure("stock GPU defaults off",G::run(stockMoved,*selectedFullFrame,false).status==G::Status::NotOptedIn);
    ensure("stock GPU requires desktop context",G::run(*stockSplit,*splitFrame,true).status==G::Status::InvalidContext);
    ensure("stock empty refused before GL",G::run(*stockEmpty,*emptyFrame,true).status==G::Status::InvalidSource);
#ifdef FORME_COASTAL_FAKE_GL_TEST
    FakeGL::reset();const auto stockSaved=FakeGL::state;const auto stockGpu=G::run(*stockSplit,*splitFrame,true);
    ensure("stock shader-decoded RGB8 and exact layout transfer",stockGpu.status==G::Status::Passed&&stockGpu.texture_levels==73&&
        stockGpu.texture_bytes==25176742&&stockGpu.vertex_buffers==6&&stockGpu.index_buffers==6&&stockGpu.vertex_bytes==829488&&stockGpu.index_bytes==27648&&
        FakeGL::generatedBufferCounts==std::vector<GLsizei>{12}&&FakeGL::deletedBufferCounts==std::vector<GLsizei>{12}&&FakeGL::clean()&&FakeGL::state==stockSaved);
    std::vector<std::uint64_t> stockTextureDigests;
    std::size_t stockIndex=0;
    for(std::size_t m=0;m<2;++m)for(const auto& role:DRAW::SLOTS)for(std::size_t l=0;l<11;++l)
    {
        const auto* image=stockSplit->source()->image(m,role.uniform,l);const auto& observed=FakeGL::textureUploads.at(stockIndex++);
        ensure("stock all RGB8 including encoded base bytes",image&&observed.internal==GL_RGB8&&observed.external==GL_RGB&&
            observed.digest==FakeGL::digest(image->getData(),image->getDataSize()));
        stockTextureDigests.push_back(observed.digest);
    }
    for(std::size_t l=0;l<stockSplit->source()->markings()->levels();++l)
    {
        const auto* image=stockSplit->source()->markings()->level(l);const auto& observed=FakeGL::textureUploads.at(stockIndex++);
        ensure("separate marking unchanged",observed.internal==GL_RGBA8&&observed.external==GL_RGBA&&observed.digest==FakeGL::digest(image->getData(),image->getDataSize()));
        stockTextureDigests.push_back(observed.digest);
    }
    ensure("stock shared texture count",stockIndex==73&&FakeGL::textureUploads.size()==73);
    for(std::size_t i=0;i<stockSplit->ranges().size();++i)
    {
        const auto* p=stockSplit->packet(i);
        ensure("exact stock packed buffer bytes",FakeGL::bufferUploads.at(2*i).size==p->vertices.size()&&
            FakeGL::bufferUploads.at(2*i).digest==FakeGL::digest(p->vertices.data(),p->vertices.size())&&
            FakeGL::bufferUploads.at(2*i+1).digest==FakeGL::digest(p->indices.data(),p->indices.size()*sizeof(U16)));
    }
    FakeGL::reset();ensure("stock stale/empty/off zero calls",G::run(stockMoved,*splitFrame,true).status==G::Status::InvalidSource&&
        G::run(*stockEmpty,*emptyFrame,true).status==G::Status::InvalidSource&&G::run(*stockSplit,*splitFrame,false).status==G::Status::NotOptedIn&&FakeGL::calls==0);
    const auto stockStartup=S::run(configured,selectStock.c_str());
    ensure("mode 3 actual stock attribute/texture diagnostic",stockStartup.passed()&&stockStartup.mode==S::Mode::SelectedStockPbr&&
        stockStartup.gpu.texture_bytes==25176742&&stockStartup.gpu.texture_levels==73&&stockStartup.gpu.vertex_bytes==829488&&stockStartup.gpu.index_bytes==27648&&FakeGL::clean());
    ensure("mode3 shared levels exact",FakeGL::textureUploads.size()==stockTextureDigests.size());
    for(std::size_t i=0;i<stockTextureDigests.size();++i)ensure("mode3 shader-decoded storage exact payload",FakeGL::textureUploads[i].digest==stockTextureDigests[i]&&
        FakeGL::textureUploads[i].internal==static_cast<GLint>(i<66?GL_RGB8:GL_RGBA8));
    FakeGL::reset();FakeGL::fault=FakeGL::Fault::LateThrowBuffer;
    const auto failedStock=G::run(*stockSplit,*splitFrame,true);
    ensure("stock late buffer failure still cleans epoch",failedStock.status==G::Status::UploadFailed&&FakeGL::clean()&&FakeGL::deletedBufferCounts==std::vector<GLsizei>{12});
    FakeGL::reset();gGLManager.mInited=false;
#endif
    ensure("selected stream detached",stream.detach(*streamOwner));
    ensure("encoded and decoded sources preserved",materials->encodedMap(1,2).has_value() && rows->decoded());
}
}
