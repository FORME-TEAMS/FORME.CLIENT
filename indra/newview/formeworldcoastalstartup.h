/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldcoastalgpusmoke.h"
#include <filesystem>

namespace ForMeWorldCoastalStartup
{
namespace Gpu=ForMeWorldCoastalGpuSmoke;
enum class Status {NotRequested,InvalidContext,FileRefused,ArchiveRejected,SourceRejected,StageRejected,ContextChanged,GpuAttempted,Exception,InvalidSelection};
enum class Mode {LegacyFull,SelectedGap,Invalid,SelectedGltf,SelectedStockPbr};
struct Result
{
    Status status=Status::NotRequested;
    Gpu::Result gpu;
    Mode mode=Mode::LegacyFull;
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
// Native-character selection flag: unset/empty or 0 keeps the old full
// diagnostic; 1 selects an isolated nine-tile gap fixture, 2 the same gap
// with glTF RGB ORM/draw-range diagnostic. 3 selects the audited stock PBR
// vertex/color and shader-decoded RGB8 storage contract. Other values refuse
// before reading the archive or calling GL. Without archive, off.
Result run(const std::filesystem::path::value_type* archivePath,const std::filesystem::path::value_type* selectedFlag);
const char* modeName(Mode mode) noexcept;
const char* statusName(Status status) noexcept;
const char* gpuStatusName(Gpu::Status status) noexcept;
}
