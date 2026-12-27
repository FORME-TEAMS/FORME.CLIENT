/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "linden_common.h"
#include "llmath.h"
#include "llsimdmath.h"
#include "v2math.h"
#include "formeworldterrainattributes.h"

namespace ForMeWorldTerrainNative
{
using ForMeWorldTerrainAttributes::Mesh;
using ForMeWorldTerrainAttributes::Snapshot;
using ForMeWorldTerrainAttributes::UvProfile;
using ForMeWorldTerrainAttributes::Neighbors;

// Native CPU input arrays, NOT a vertex buffer or a legacy terrain face.
// World-repeat UV is reserved for a future dedicated world material layout.
struct Batch
{
    std::size_t row_begin=0,column_begin=0,rows=0,columns=0;
    std::vector<LLVector4a> positions,normals,tangents;
    std::vector<LLVector2> world_uv;
    std::vector<U16> indices;
};

class Stage final
{
public:
    Stage(const Stage&)=delete;
    Stage& operator=(const Stage&)=delete;
    Stage(Stage&& other) noexcept;
    Stage& operator=(Stage&&)=delete;

    static std::optional<Stage> build(const Mesh& mesh,const Snapshot& frame,
        const UvProfile& profile,const Neighbors& neighbors={});

    bool matchesFrame(const Snapshot& frame) const;
    const std::vector<Batch>& batches() const { return mBatches; }
    const UvProfile& uvProfile() const { return mUvProfile; }
    const std::array<bool,4>& neighborUsed() const { return mNeighborUsed; }
    static constexpr bool runtimeReady() { return false; }

private:
    Stage()=default;
    // Retains source identity, attachment, sequence, origin and tile bounds.
    // Its source CPU batch arrays are cleared after conversion.
    ForMeWorldTerrainProjection::Packet mFrameBinding;
    UvProfile mUvProfile{};
    std::array<bool,4> mNeighborUsed{};
    std::vector<Batch> mBatches;
};
}
