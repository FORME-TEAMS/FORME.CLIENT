/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldcoastalstartup.h"
#include "llgl.h"
#include "llthread.h"
#include <filesystem>
#include <fstream>

namespace ForMeWorldCoastalStartup
{
namespace C=ForMeWorldCoastalArchive;
namespace M=ForMeWorldCoastalMaterials;
namespace D=ForMeWorldCoastalTextureDecode;
namespace N=ForMeWorldCoastalNative;
namespace T=ForMeWorldCoastalTangents;
namespace U=ForMeWorldCoastalUpload;
namespace
{
bool contextReady()
{
    return on_main_thread() && gGLManager.mInited && !gGLManager.mIsDisabled &&
        gGLManager.mGLVersion>=3.3f && gGLManager.renderContextGeneration()!=0;
}
}
Result run(const std::filesystem::path::value_type* archivePath)
{
    return run(archivePath,nullptr);
}
Result run(const std::filesystem::path::value_type* archivePath,const std::filesystem::path::value_type* selectedFlag)
{
    Result result;
    if(!archivePath||!*archivePath)return result;
    if(selectedFlag&&*selectedFlag)
    {
        if(selectedFlag[0]=='1'&&selectedFlag[1]==0)result.mode=Mode::SelectedGap;
        else if(selectedFlag[0]=='2'&&selectedFlag[1]==0)result.mode=Mode::SelectedGltf;
        else if(selectedFlag[0]=='3'&&selectedFlag[1]==0)result.mode=Mode::SelectedStockPbr;
        else if(selectedFlag[0]!='0'||selectedFlag[1]!=0)
        {result.mode=Mode::Invalid;result.status=Status::InvalidSelection;return result;}
    }
    if(!contextReady()){result.status=Status::InvalidContext;return result;}
    const auto epoch=gGLManager.renderContextGeneration();
    const auto finish=[&](Status status)
    {
        result.status=contextReady()&&gGLManager.renderContextGeneration()==epoch?status:Status::ContextChanged;
        return result;
    };
    try
    {
        const std::filesystem::path path(archivePath);
        std::error_code ec;
        if(!path.is_absolute()||!std::filesystem::is_regular_file(std::filesystem::symlink_status(path,ec))||ec)
            return finish(Status::FileRefused);
        if(std::filesystem::file_size(path,ec)!=C::ARCHIVE_V011_BYTES||ec)return finish(Status::FileRefused);
        std::ifstream input(path,std::ios::binary);
        if(!input)return finish(Status::FileRefused);
        std::vector<std::byte> bytes(C::ARCHIVE_V011_BYTES);
        if(!input.read(reinterpret_cast<char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()))||
            input.peek()!=std::char_traits<char>::eof())return finish(Status::FileRefused);
        auto road=C::Owner::decode(bytes);
        if(!road||!road->index()||road->index()->size()!=10)return finish(Status::ArchiveRejected);
        auto materials=M::Owner::decode(bytes,*road);
        if(!materials)return finish(Status::SourceRejected);
        std::vector<std::byte>().swap(bytes);
        auto rows=D::Owner::decode(*materials);
        if(!rows||!rows->decoded())return finish(Status::SourceRejected);
        // Same deliberately isolated offline frame as native CPU acceptance,
        // not an agent location, simulator region or viewer camera.
        ForMeWorldFrame::Controller controller;
        auto attached=controller.attach("coastal-startup-gl-smoke",road->index()->identity(),*road->index());
        const bool selected=result.mode==Mode::SelectedGap||result.mode==Mode::SelectedGltf||result.mode==Mode::SelectedStockPbr;
        ForMeWorldFrame::Inputs inputFrame{{6000,4096,100},{0,0},0,8192,8192,10,{}};
        if(selected)inputFrame={{0,4096,100},{0,0},0,8192,8192,9,{}};
        if(!attached||!controller.update(*attached,1,inputFrame))return finish(Status::StageRejected);
        auto frame=controller.snapshot();
        if(!frame||frame->plan.selected.size()!=(selected?9u:10u))return finish(Status::StageRejected);
        if(!road->retainSelectedTerrain(controller,*attached,1))return finish(Status::SourceRejected);
        if(selected)
        {
            // Fixed source-only diagnostic: deliberately omit T0006 to
            // exercise both disconnected intervals, not a viewer camera.
            if(ForMeWorldTerrainProjection::selectedTile(*frame,"T0006"))return finish(Status::StageRejected);
            auto native=N::SelectedStage::build(*road,*materials,*rows,controller,*attached,1,768,2,64,32);
            if(!native||!native->matchesFrame(*frame)||native->road().intervals().size()!=2)return finish(Status::StageRejected);
            const auto& intervals=native->road().intervals();
            if(intervals[0].surfaces()[0].firstSection()!=0||intervals[0].surfaces()[0].sectionCount()!=61||
                intervals[1].surfaces()[0].firstSection()!=62||intervals[1].surfaces()[0].sectionCount()!=707)
                return finish(Status::StageRejected);
            auto upload=U::SelectedStage::build(std::move(*native),*frame);
            if(!upload||!upload->matchesFrame(*frame))return finish(Status::StageRejected);
            if(result.mode==Mode::SelectedGltf||result.mode==Mode::SelectedStockPbr)
            {
                auto material=ForMeWorldCoastalGltf::Stage::build(std::move(*upload),*frame);
                if(!material||!material->matchesFrame(*frame))return finish(Status::StageRejected);
                auto draw=ForMeWorldCoastalDraw::Stage::build(std::move(*material),*frame);
                if(!draw||!draw->matchesFrame(*frame)||draw->ranges().size()!=6)return finish(Status::StageRejected);
                if(result.mode==Mode::SelectedStockPbr)
                {
                    auto stock=ForMeWorldCoastalStock::Stage::build(std::move(*draw),*frame);
                    if(!stock||!stock->matchesFrame(*frame)||stock->ranges().size()!=6)return finish(Status::StageRejected);
                    if(!contextReady()||gGLManager.renderContextGeneration()!=epoch)return finish(Status::ContextChanged);
                    result.gpu=Gpu::run(*stock,*frame,true);
                    return finish(Status::GpuAttempted);
                }
                if(!contextReady()||gGLManager.renderContextGeneration()!=epoch)return finish(Status::ContextChanged);
                result.gpu=Gpu::run(*draw,*frame,true);
                return finish(Status::GpuAttempted);
            }
            if(!contextReady()||gGLManager.renderContextGeneration()!=epoch)return finish(Status::ContextChanged);
            result.gpu=Gpu::run(*upload,*frame,true);
            return finish(Status::GpuAttempted);
        }
        auto native=N::Stage::build(*road,*materials,*rows,*frame,0,769,64,32);
        if(!native)return finish(Status::StageRejected);
        auto tangents=T::Stage::build(std::move(*native),*frame);
        if(!tangents)return finish(Status::StageRejected);
        auto upload=U::Stage::build(std::move(*tangents),*frame);
        if(!upload||!upload->matchesFrame(*frame))return finish(Status::StageRejected);
        if(!contextReady()||gGLManager.renderContextGeneration()!=epoch)return finish(Status::ContextChanged);
        result.gpu=Gpu::run(*upload,*frame,true);
        return finish(Status::GpuAttempted);
    }
    catch(...) {return finish(Status::Exception);}
}
const char* modeName(Mode mode) noexcept
{
    switch(mode)
    {
        case Mode::LegacyFull:return "LegacyFull";
        case Mode::SelectedGap:return "SelectedGap";
        case Mode::SelectedGltf:return "SelectedGltf";
        case Mode::SelectedStockPbr:return "SelectedStockPbr";
        case Mode::Invalid:return "Invalid";
    }
    return "Unknown";
}
const char* statusName(Status status) noexcept
{
    switch(status)
    {
        case Status::NotRequested:return "NotRequested";
        case Status::InvalidSelection:return "InvalidSelection";
        case Status::InvalidContext:return "InvalidContext";
        case Status::FileRefused:return "FileRefused";
        case Status::ArchiveRejected:return "ArchiveRejected";
        case Status::SourceRejected:return "SourceRejected";
        case Status::StageRejected:return "StageRejected";
        case Status::ContextChanged:return "ContextChanged";
        case Status::GpuAttempted:return "GpuAttempted";
        case Status::Exception:return "Exception";
    }
    return "Unknown";
}
const char* gpuStatusName(Gpu::Status status) noexcept
{
    switch(status)
    {
        case Gpu::Status::NotOptedIn:return "NotOptedIn";
        case Gpu::Status::InvalidSource:return "InvalidSource";
        case Gpu::Status::InvalidContext:return "InvalidContext";
        case Gpu::Status::PreexistingError:return "PreexistingError";
        case Gpu::Status::StateQueryFailed:return "StateQueryFailed";
        case Gpu::Status::UploadFailed:return "UploadFailed";
        case Gpu::Status::ContextRetired:return "ContextRetired";
        case Gpu::Status::CleanupFailed:return "CleanupFailed";
        case Gpu::Status::Passed:return "Passed";
    }
    return "Unknown";
}
}
