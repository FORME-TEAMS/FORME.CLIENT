/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldcoastalgpusmoke.h"
#include <filesystem>

namespace ForMeWorldCoastalStartup
{
namespace Gpu=ForMeWorldCoastalGpuSmoke;
enum class Status {NotRequested,InvalidContext,FileRefused,ArchiveRejected,SourceRejected,StageRejected,ContextChanged,GpuAttempted,Exception};
struct Result
{
    Status status=Status::NotRequested;
    Gpu::Result gpu;
    bool passed() const {return status==Status::GpuAttempted && gpu.status==Gpu::Status::Passed;}
    bool mayContinue() const
    {
        return status!=Status::ContextChanged && gpu.status!=Gpu::Status::CleanupFailed &&
            gpu.status!=Gpu::Status::ContextRetired;
    }
};
// Call once at startup after the established GL initialization boundary.
// Explicit operator-selected absolute filesystem v0.1.1 fixture only; no
// install, network client, draw or region mapping. Locality/race safety is
// not inferred from path syntax.
// The path is never retained or included in Result.
Result run(const std::filesystem::path::value_type* archivePath);
const char* statusName(Status status) noexcept;
const char* gpuStatusName(Gpu::Status status) noexcept;
}
