/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldlicensedseatingnative.h"
#include <type_traits>
#include <utility>

namespace ForMeWorldLicensedSeatingNative
{
static_assert(sizeof(LLVector4a)==4*sizeof(float) && alignof(LLVector4a)>=16);
static_assert(sizeof(LLVector2)==2*sizeof(float));
static_assert(std::is_same_v<U16,std::uint16_t>);
Stage::Stage(Stage&& other) noexcept : mFrameBinding(std::move(other.mFrameBinding)),mPins(std::move(other.mPins)),
    mParts(std::move(other.mParts)),mInstances(std::move(other.mInstances)),mFallbacks(std::move(other.mFallbacks))
{
    other.mInstances.clear();other.mFallbacks.clear();other.mPins=SourcePins{};
    for (auto& p:other.mParts)
    {
        p.name.clear();p.uv_secondary.clear();auto& m=p.primary;
        m.local_positions.clear();m.local_normals.clear();m.uv.clear();m.indices.clear();
    }
}
bool Stage::matchesFrame(const Snapshot& frame) const
{
    if (mPins.asset_id!=Seat::ASSET || mPins.manifest_sha256!=Seat::MANIFEST_SHA || mPins.gltf_sha256!=Seat::GLTF_SHA ||
        mPins.buffer_sha256!=Seat::BUFFER_SHA || mPins.street_sha256!=Lamp::STREET_SHA || mPins.lamp_binding_sha256!=Seat::LAMP_BINDING_SHA ||
        mInstances.size()!=Seat::REPLACEMENTS || mFallbacks.size()!=Lamp::PLACEMENTS || !Mass::matchesFrame(mFrameBinding,frame)) return false;
    for (std::size_t i=0;i<Seat::PARTS;++i)
    {
        const auto& p=mParts[i];const auto& m=p.primary;
        if (p.name!=Seat::NAMES[i] || m.material_index!=Seat::MATERIAL_ORDER[i] || m.alpha!=Seat::AlphaMode::Opaque || !m.double_sided ||
            m.local_positions.size()!=Seat::VCOUNTS[i] || m.local_normals.size()!=Seat::VCOUNTS[i] || m.uv.size()!=Seat::VCOUNTS[i] ||
            m.indices.size()!=3*Seat::TCOUNTS[i] || p.uv_secondary.size()!=(i==8?Seat::VCOUNTS[i]:0)) return false;
    }
    return true;
}
std::optional<Stage> Stage::build(const Seat::Geometry& asset,const Lamp::StreetParent& parent,const Lamp::Geometry& lamp_asset,
    const Lamp::Binding& lamp_source,const Seat::Binding& source,const Seat::ExpectedPins& pins,const Snapshot& frame)
{
    auto projected=Seat::project(asset,parent,lamp_asset,lamp_source,source,pins,frame);
    if (!projected || !Seat::matchesFrame(*projected,frame)) return std::nullopt;
    Stage out;
    out.mFrameBinding=std::move(projected->binding);
    out.mPins={std::move(projected->asset_id),std::move(projected->manifest_sha256),std::move(projected->gltf_sha256),
        std::move(projected->buffer_sha256),std::move(projected->street_sha256),std::move(projected->lamp_binding_sha256)};
    for (std::size_t i=0;i<Seat::PARTS;++i)
    {
        auto& p=projected->parts[i];auto& dest=out.mParts[i];auto& m=p.primary;auto& d=dest.primary;
        dest.name=std::move(p.name);d.material_index=m.material_index;d.alpha=m.alpha;d.double_sided=m.double_sided;
        const auto count=m.positions.size();d.local_positions.reserve(count);d.local_normals.reserve(count);d.uv.reserve(count);
        for (std::size_t j=0;j<count;++j)
        {
            const auto& v=m.positions[j];const auto& n=m.normals[j];const auto& uv=m.uv[j];
            // Preserve model-local positions and normals; never bake the
            // twelve translated/cardinal copies into tiny source faces.
            d.local_positions.emplace_back(v[0],v[1],v[2],0.f);
            d.local_normals.emplace_back(n[0],n[1],n[2],0.f);
            d.uv.emplace_back(uv[0],uv[1]);
        }
        d.indices=std::move(m.indices);
        dest.uv_secondary.reserve(p.uv_secondary.size());
        for (const auto& uv:p.uv_secondary) dest.uv_secondary.emplace_back(uv[0],uv[1]);
    }
    out.mFallbacks=std::move(projected->fallbacks);
    out.mInstances.reserve(projected->instances.size());
    for (auto& p:projected->instances)
        out.mInstances.push_back({std::move(p.id),std::move(p.source_piece_id),p.global_origin,
            LLVector4a(p.render_origin[0],p.render_origin[1],p.render_origin[2],0.f),p.quarter_turns_ccw,p.global_bounds,p.render_bounds});
    if (!out.matchesFrame(frame)) return std::nullopt;
    return std::optional<Stage>{std::move(out)};
}
}
