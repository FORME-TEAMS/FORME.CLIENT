/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldterrainnative.h"
#include <type_traits>
#include <utility>

namespace ForMeWorldTerrainNative
{
static_assert(sizeof(LLVector4a)==4*sizeof(float) && alignof(LLVector4a)>=16);
static_assert(sizeof(LLVector2)==2*sizeof(float));
static_assert(std::is_same_v<U16,std::uint16_t>);

Stage::Stage(Stage&& other) noexcept
    : mFrameBinding(std::move(other.mFrameBinding)),
      mUvProfile(other.mUvProfile),mNeighborUsed(other.mNeighborUsed),
      mBasisSource(other.mBasisSource),mBatches(std::move(other.mBatches))
{
    other.mBatches.clear();
}

bool Stage::matchesFrame(const Snapshot& frame) const
{
    return !mBatches.empty() && ForMeWorldTerrainProjection::matchesFrame(mFrameBinding,frame);
}

std::optional<Stage> Stage::build(const Mesh& mesh,const Snapshot& frame,
    const UvProfile& profile,const Neighbors& neighbors)
{
    // Do not accept externally assembled attributed packets. Always run the
    // existing selected-tile, topology, projection and attribute admission.
    auto source=ForMeWorldTerrainAttributes::build(mesh,frame,profile,neighbors);
    if (!source) return std::nullopt;
    return fromAttributed(std::move(*source));
}

std::optional<Stage> Stage::buildRawLod(const Heightfield& field,std::size_t stride,
    const Snapshot& frame,const UvProfile& profile,const RawLodNeighbors& neighbors)
{
    auto source=ForMeWorldTerrainAttributes::buildRawLod(field,stride,frame,profile,neighbors);
    if (!source) return std::nullopt;
    return fromAttributed(std::move(*source));
}

std::optional<Stage> Stage::buildCachedRawLod(const ForMeWorldFrame::Controller& controller,
    const ForMeWorldFrame::Attachment& attachment,std::uint64_t sequence,
    const CachedSource& center,const UvProfile& profile,const CachedNeighbors& neighbors)
{
    auto source=ForMeWorldTerrainAttributes::buildCachedRawLod(
        controller,attachment,sequence,center,profile,neighbors);
    if (!source) return std::nullopt;
    return fromAttributed(std::move(*source));
}

std::optional<Stage> Stage::fromAttributed(ForMeWorldTerrainAttributes::AttributedPacket&& source)
{
    Stage result;
    result.mUvProfile=source.uv_profile;
    result.mNeighborUsed=source.neighbor_used;
    result.mBasisSource=source.basis_source;
    result.mFrameBinding=std::move(source.projection);
    auto& projected=result.mFrameBinding.batches;
    result.mBatches.reserve(projected.size());
    for (std::size_t b=0;b<projected.size();++b)
    {
        auto& geometry=projected[b];
        const auto& attrs=source.attributes[b];
        Batch native;
        native.row_begin=geometry.row_begin; native.column_begin=geometry.column_begin;
        native.rows=geometry.rows; native.columns=geometry.columns;
        const auto count=geometry.positions.size();
        native.positions.reserve(count); native.normals.reserve(count);
        native.tangents.reserve(count); native.world_uv.reserve(count);
        for (std::size_t i=0;i<count;++i)
        {
            const auto& p=geometry.positions[i];
            const auto& n=attrs.normals[i];
            const auto& t=attrs.tangents[i];
            const auto& uv=attrs.world_uv[i];
            // Explicit scalar construction into properly aligned native objects.
            // No texture index is assigned in position.w.
            native.positions.emplace_back(p[0],p[1],p[2],0.f);
            native.normals.emplace_back(n[0],n[1],n[2],0.f);
            native.tangents.emplace_back(t[0],t[1],t[2],t[3]);
            native.world_uv.emplace_back(uv[0],uv[1]);
        }
        native.indices=std::move(geometry.indices);
        result.mBatches.push_back(std::move(native));
    }
    projected.clear();
    return std::optional<Stage>{std::move(result)};
}
}
