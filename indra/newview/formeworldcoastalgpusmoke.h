/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldcoastalupload.h"
#include "formeworldcoastalselectedupload.h"
#include "formeworldcoastaldraw.h"
#include "formeworldcoastalstock.h"

namespace ForMeWorldCoastalGpuSmoke
{
namespace Upload=ForMeWorldCoastalUpload;
using Upload::Snapshot;
// Explicit, synchronous main-thread desktop GL diagnostic only. No draw,
// persistent GPU handles, default renderer activation or live world mapping.
enum class Status {NotOptedIn,InvalidSource,InvalidContext,PreexistingError,StateQueryFailed,UploadFailed,ContextRetired,CleanupFailed,Passed};
struct Result
{
    Status status=Status::NotOptedIn;
    std::uint64_t context_generation=0;
    std::size_t texture_levels=0,vertex_buffers=0,index_buffers=0;
    std::size_t texture_bytes=0,vertex_bytes=0,index_bytes=0;
};
// Logical submitted bytes, not measured VRAM. A retired context must not
// receive restoration or deletion calls; cleanup then cannot be promised.
Result run(const Upload::Stage& source,const Snapshot& frame,bool opted_in);
// Empty selected CPU layouts require no upload and are refused as diagnostic
// inputs before any GL call. The previous single-corridor overload is unchanged.
Result run(const Upload::SelectedStage& source,const Snapshot& frame,bool opted_in);
// Stock glTF sampler roles and packed RGB ORM, still no draw or shader bind.
Result run(const ForMeWorldCoastalDraw::Stage& source,const Snapshot& frame,bool opted_in);
// Stock opaque PBR mask with neutral vertex color and shader-decoded
// sRGB base bytes in linear-format RGB8 storage. Still upload-only.
Result run(const ForMeWorldCoastalStock::Stage& source,const Snapshot& frame,bool opted_in);
}
