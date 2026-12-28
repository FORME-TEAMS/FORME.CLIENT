/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldlicensedlampnative.h"
#include <type_traits>
#include <utility>

namespace ForMeWorldLicensedLampNative
{
static_assert(sizeof(LLVector4a)==4*sizeof(float) && alignof(LLVector4a)>=16);
static_assert(sizeof(LLVector2)==2*sizeof(float));
static_assert(std::is_same_v<U16,std::uint16_t>);
Stage::Stage(Stage&& other) noexcept : mFrameBinding(std::move(other.mFrameBinding)),mPins(std::move(other.mPins)),
    mMeshes(std::move(other.mMeshes)),mInstances(std::move(other.mInstances)),mFallbacks(std::move(other.mFallbacks))
{
    other.mInstances.clear();other.mFallbacks.clear();other.mPins=SourcePins{};
    for (auto& m:other.mMeshes) {m.local_positions.clear();m.local_normals.clear();m.uv.clear();m.indices.clear();}
}
bool Stage::matchesFrame(const Snapshot& frame) const
{
    if (mPins.asset_id!=Lamp::ASSET || mPins.manifest_sha256!=Lamp::MANIFEST_SHA || mPins.gltf_sha256!=Lamp::GLTF_SHA ||
        mPins.buffer_sha256!=Lamp::BUFFER_SHA || mPins.street_sha256!=Lamp::STREET_SHA || mInstances.size()!=Lamp::REPLACEMENTS ||
        mFallbacks.size()!=Lamp::PLACEMENTS || !Mass::matchesFrame(mFrameBinding,frame)) return false;
    for (std::size_t i=0;i<Lamp::PRIMITIVES;++i)
    {
        const auto& m=mMeshes[i];
        if (m.material_index!=i || m.alpha!=(i==1?Lamp::AlphaMode::Blend:Lamp::AlphaMode::Opaque) || !m.double_sided ||
            m.local_positions.size()!=Lamp::VCOUNTS[i] || m.local_normals.size()!=Lamp::VCOUNTS[i] ||
            m.uv.size()!=Lamp::VCOUNTS[i] || m.indices.size()!=3*Lamp::TCOUNTS[i]) return false;
    }
    return true;
}
std::optional<Stage> Stage::build(const Lamp::Geometry& asset,const Lamp::StreetParent& parent,const Lamp::Binding& source,
    std::string_view expected_manifest_digest,std::string_view expected_street_digest,const Snapshot& frame)
{
    auto projected=Lamp::project(asset,parent,source,expected_manifest_digest,expected_street_digest,frame);
    if (!projected || !Lamp::matchesFrame(*projected,frame)) return std::nullopt;
    Stage out;
    out.mFrameBinding=std::move(projected->binding);
    out.mPins={std::move(projected->asset_id),std::move(projected->manifest_sha256),std::move(projected->gltf_sha256),
        std::move(projected->buffer_sha256),std::move(projected->street_sha256)};
    for (std::size_t i=0;i<Lamp::PRIMITIVES;++i)
    {
        auto& m=projected->meshes[i];auto& dest=out.mMeshes[i];
        dest.material_index=m.material_index;dest.alpha=m.alpha;dest.double_sided=m.double_sided;
        const auto count=m.positions.size();dest.local_positions.reserve(count);dest.local_normals.reserve(count);dest.uv.reserve(count);
        for (std::size_t j=0;j<count;++j)
        {
            const auto& p=m.positions[j];const auto& n=m.normals[j];const auto& uv=m.uv[j];
            // Do not add instance origin or rotate these reusable model-local
            // vertices. Baking a distant translation can collapse tiny faces.
            // Native/GPU camera-relative transform precision remains untested.
            dest.local_positions.emplace_back(p[0],p[1],p[2],0.f);
            dest.local_normals.emplace_back(n[0],n[1],n[2],0.f);
            dest.uv.emplace_back(uv[0],uv[1]);
        }
        dest.indices=std::move(m.indices);
    }
    out.mFallbacks=std::move(projected->fallbacks);
    out.mInstances.reserve(projected->instances.size());
    for (auto& p:projected->instances)
        out.mInstances.push_back({std::move(p.id),std::move(p.source_piece_id),p.global_origin,
            LLVector4a(p.render_origin[0],p.render_origin[1],p.render_origin[2],0.f),p.quarter_turns_ccw,p.global_bounds,p.render_bounds});
    return std::optional<Stage>{std::move(out)};
}
}
