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
using ForMeWorldTerrainAttributes::RawLodNeighbors;
using ForMeWorldTerrainAttributes::BasisSource;
using ForMeWorldTerrainAttributes::CachedSource;
using ForMeWorldTerrainAttributes::CachedNeighbors;
using ForMeWorldTerrain::Heightfield;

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

    // Opt-in source mode: selected nested LOD and original RAW32 basis.
    static std::optional<Stage> buildRawLod(const Heightfield& field,std::size_t stride,
        const Snapshot& frame,const UvProfile& profile,const RawLodNeighbors& neighbors={});

    // Current controller-owned generated sources; no externally supplied packet.
    static std::optional<Stage> buildCachedRawLod(const ForMeWorldFrame::Controller& controller,
        const ForMeWorldFrame::Attachment& attachment,std::uint64_t sequence,
        const CachedSource& center,const UvProfile& profile,const CachedNeighbors& neighbors={});

    bool matchesFrame(const Snapshot& frame) const;
    const std::vector<Batch>& batches() const { return mBatches; }
    const UvProfile& uvProfile() const { return mUvProfile; }
    const std::array<bool,4>& neighborUsed() const { return mNeighborUsed; }
    BasisSource basisSource() const { return mBasisSource; }
    static constexpr bool runtimeReady() { return false; }

private:
    Stage()=default;
    // Only the internal validated attribute builders may enter this conversion.
    static std::optional<Stage> fromAttributed(ForMeWorldTerrainAttributes::AttributedPacket&& source);
    // Retains source identity, attachment, sequence, origin and tile bounds.
    // Its source CPU batch arrays are cleared after conversion.
    ForMeWorldTerrainProjection::Packet mFrameBinding;
    UvProfile mUvProfile{};
    std::array<bool,4> mNeighborUsed{};
    BasisSource mBasisSource=BasisSource::MeshSlope;
    std::vector<Batch> mBatches;
};
}
