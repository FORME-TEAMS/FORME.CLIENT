/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldlicensedentrancenative.h"
#include <type_traits>
#include <utility>

namespace ForMeWorldLicensedEntranceNative
{
static_assert(sizeof(LLVector4a)==4*sizeof(float) && alignof(LLVector4a)>=16);
static_assert(sizeof(LLVector2)==2*sizeof(float));
static_assert(std::is_same_v<U16,std::uint16_t>);
Stage::Stage(Stage&& other) noexcept : mFrameBinding(std::move(other.mFrameBinding)),mPins(std::move(other.mPins)),
    mMeshes(std::move(other.mMeshes)),mInstances(std::move(other.mInstances))
{
    other.mInstances.clear();other.mPins=SourcePins{};
    for (auto& m:other.mMeshes) {m.local_positions.clear();m.local_normals.clear();m.uv.clear();m.indices.clear();}
}
bool Stage::matchesFrame(const Snapshot& frame) const
{
    if (mPins.asset_id!=Ent::ASSET || mPins.manifest_sha256!=Ent::MANIFEST_SHA || mPins.gltf_sha256!=Ent::GLTF_SHA ||
        mPins.buffer_sha256!=Ent::BUFFER_SHA || mPins.shared_texture_manifest_sha256!=Fac::MANIFEST_SHA || mPins.prior_facade_binding_sha256!=Ent::PRIOR_SHA ||
        mPins.mass_sha256!=Fac::MASS_SHA || mPins.details_sha256!=Fac::DETAILS_SHA || mPins.promenade_sha256!=Fac::PROMENADE_SHA ||
        mPins.street_sha256!=Fac::STREET_SHA || mInstances.size()!=Ent::INSTANCES || !Mass::matchesFrame(mFrameBinding,frame)) return false;
    for (std::size_t i=0;i<Ent::PRIMITIVES;++i)
    {
        const auto& m=mMeshes[i];const auto material=Ent::MATERIAL_ORDER[i];
        if (m.material_index!=material || m.alpha!=(material==1?Ent::AlphaMode::Blend:Ent::AlphaMode::Opaque) || !m.double_sided ||
            m.local_positions.size()!=Ent::VCOUNTS[i] || m.local_normals.size()!=Ent::VCOUNTS[i] ||
            m.uv.size()!=Ent::VCOUNTS[i] || m.indices.size()!=3*Ent::TCOUNTS[i]) return false;
    }
    std::size_t fallback_count=0;
    for (std::size_t i=0;i<Ent::INSTANCES;++i)
    {
        const auto& p=mInstances[i];const auto module=i%2;
        if (p.module_index!=module || p.quarter_turns_ccw!=(module?3:1) || p.anchor_face!=(module?"west":"east") ||
            p.projected_fallback_ids.size()>Ent::FALLBACKS-fallback_count) return false;
        fallback_count+=p.projected_fallback_ids.size();
    }
    return fallback_count==Ent::FALLBACKS;
}
std::optional<Stage> Stage::build(const Ent::Geometry& asset,const Mass::City& mass,const Details::Source& details,
    const Fac::Geometry& prior_asset,const Fac::Binding& prior_source,const Ent::Binding& source,const Ent::ExpectedPins& pins,const Snapshot& frame)
{
    auto projected=Ent::project(asset,mass,details,prior_asset,prior_source,source,pins,frame);
    if (!projected || !Ent::matchesFrame(*projected,frame)) return std::nullopt;
    Stage out;
    out.mFrameBinding=std::move(projected->binding);
    out.mPins={std::move(projected->asset_id),std::move(projected->manifest_sha256),std::move(projected->gltf_sha256),
        std::move(projected->buffer_sha256),std::move(projected->shared_texture_manifest_sha256),std::move(projected->prior_facade_binding_sha256),
        std::move(projected->mass_sha256),std::move(projected->details_sha256),std::move(projected->promenade_sha256),std::move(projected->street_sha256)};
    for (std::size_t i=0;i<Ent::PRIMITIVES;++i)
    {
        auto& m=projected->meshes[i];auto& dest=out.mMeshes[i];
        dest.material_index=m.material_index;dest.alpha=m.alpha;dest.double_sided=m.double_sided;
        const auto count=m.positions.size();dest.local_positions.reserve(count);dest.local_normals.reserve(count);dest.uv.reserve(count);
        for (std::size_t j=0;j<count;++j)
        {
            const auto& p=m.positions[j];const auto& n=m.normals[j];const auto& uv=m.uv[j];
            // Reusable model-local arrays only; both translation and cardinal
            // turn stay separate. No GPU/world-coordinate bake or seam claim.
            dest.local_positions.emplace_back(p[0],p[1],p[2],0.f);
            dest.local_normals.emplace_back(n[0],n[1],n[2],0.f);
            dest.uv.emplace_back(uv[0],uv[1]);
        }
        dest.indices=std::move(m.indices);
    }
    out.mInstances.reserve(projected->instances.size());
    for (auto& p:projected->instances)
        out.mInstances.push_back({std::move(p.id),std::move(p.parent_instance_id),std::move(p.fallback_mass_asset_id),std::move(p.anchor_face),
            p.module_index,p.quarter_turns_ccw,p.global_origin,LLVector4a(p.render_origin[0],p.render_origin[1],p.render_origin[2],0.f),
            p.global_bounds,p.render_bounds,std::move(p.projected_fallback_ids)});
    if (!out.matchesFrame(frame)) return std::nullopt;
    return std::optional<Stage>{std::move(out)};
}
}
