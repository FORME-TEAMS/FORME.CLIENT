/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldlicensedfacadetangents.h"

namespace ForMeWorldLicensedFacadeGpuSmoke
{
namespace Tangents=ForMeWorldLicensedFacadeTangents;
using Tangents::Snapshot;
// One synchronous, explicit opt-in diagnostic. Never stores or exposes GPU
// names, invokes a draw, or participates in the default renderer.
enum class Status {NotOptedIn,InvalidSource,InvalidContext,PreexistingError,StateQueryFailed,UploadFailed,ContextRetired,CleanupFailed,Passed};
struct Result
{
    Status status=Status::NotOptedIn;
    std::uint64_t context_generation=0;
    std::size_t texture_levels=0,vertex_buffers=0,index_buffers=0;
    std::size_t texture_bytes=0,vertex_bytes=0,index_bytes=0; // logical submitted storage, not VRAM/RSS
};
constexpr std::size_t TEXTURE_BYTES=123032910,VERTEX_BYTES=776672,INDEX_BYTES=27738;
constexpr std::size_t TOTAL_BYTES=TEXTURE_BYTES+VERTEX_BYTES+INDEX_BYTES;
// Call only at an idle, clean main-thread desktop GL context boundary. No
// persistent handles; source is read-only and remains owned by caller.
// A preexisting GL error is consumed and causes refusal. Context loss may
// prevent cleanup; this is reported, not promised recoverable.
// Context retirement invalidates names; the diagnostic stops issuing GL calls
// and cannot promise cleanup/restoration in a different context.
Result run(const Tangents::Stage& source,const Snapshot& frame,bool opted_in);
}
