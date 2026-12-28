/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldlicensedfacadenative.h"
#include <type_traits>
#include <utility>

namespace ForMeWorldLicensedFacadeNative
{
static_assert(sizeof(LLVector4a)==4*sizeof(float) && alignof(LLVector4a)>=16);
static_assert(sizeof(LLVector2)==2*sizeof(float));
static_assert(std::is_same_v<U16,std::uint16_t>);
Stage::Stage(Stage&& other) noexcept : mFrameBinding(std::move(other.mFrameBinding)),mPins(std::move(other.mPins)),
    mMeshes(std::move(other.mMeshes)),mInstances(std::move(other.mInstances)),mSections(std::move(other.mSections))
{
    other.mInstances.clear();other.mSections.clear();other.mPins=SourcePins{};
    for (auto& m:other.mMeshes) {m.local_positions.clear();m.local_normals.clear();m.uv.clear();m.indices.clear();}
}
bool Stage::matchesFrame(const Snapshot& frame) const
{
    if (mPins.asset_id!=Fac::ASSET || mPins.manifest_sha256!=Fac::MANIFEST_SHA || mPins.gltf_sha256!=Fac::GLTF_SHA ||
        mPins.buffer_sha256!=Fac::BUFFER_SHA || mPins.mass_sha256!=Fac::MASS_SHA || mPins.details_sha256!=Fac::DETAILS_SHA ||
        mPins.promenade_sha256!=Fac::PROMENADE_SHA || mPins.street_sha256!=Fac::STREET_SHA || mInstances.size()!=Fac::BAYS ||
        mSections.size()!=Fac::SECTIONS || !Mass::matchesFrame(mFrameBinding,frame)) return false;
    for (std::size_t i=0;i<Fac::PRIMITIVES;++i)
    {
        const auto& m=mMeshes[i];const auto material=Fac::MATERIAL_ORDER[i%3];
        if (m.material_index!=material || m.alpha!=(material==1?Fac::AlphaMode::Blend:Fac::AlphaMode::Opaque) || !m.double_sided ||
            m.local_positions.size()!=Fac::VCOUNTS[i] || m.local_normals.size()!=Fac::VCOUNTS[i] ||
            m.uv.size()!=Fac::VCOUNTS[i] || m.indices.size()!=3*Fac::TCOUNTS[i]) return false;
    }
    std::size_t fallback_count=0;
    for (std::size_t g=0;g<Fac::SECTIONS;++g)
    {
        const auto& s=mSections[g];
        if (s.parent_key!=Fac::TARGETS[g] || s.replacement_bay_ids.size()!=9 || s.projected_fallback_ids.empty() ||
            s.projected_fallback_ids.size()>Fac::FALLBACKS-fallback_count) return false;
        fallback_count+=s.projected_fallback_ids.size();
        for (std::size_t i=0;i<9;++i)
        {
            const auto& p=mInstances[9*g+i];
            if (p.id!=s.replacement_bay_ids[i] || p.parent_instance_id!=s.parent_instance_id || p.row!=i/3+1 || p.column!=i%3+1 ||
                p.module_index!=(i/3+i%3)%2) return false;
        }
    }
    return fallback_count==Fac::FALLBACKS;
}
std::optional<Stage> Stage::build(const Fac::Geometry& asset,const Mass::City& mass,const Details::Source& details,
    const Fac::Binding& source,const Fac::ExpectedPins& pins,const Snapshot& frame)
{
    auto projected=Fac::project(asset,mass,details,source,pins,frame);
    if (!projected || !Fac::matchesFrame(*projected,frame)) return std::nullopt;
    Stage out;
    out.mFrameBinding=std::move(projected->binding);
    out.mPins={std::move(projected->asset_id),std::move(projected->manifest_sha256),std::move(projected->gltf_sha256),
        std::move(projected->buffer_sha256),std::move(projected->mass_sha256),std::move(projected->details_sha256),
        std::move(projected->promenade_sha256),std::move(projected->street_sha256)};
    for (std::size_t i=0;i<Fac::PRIMITIVES;++i)
    {
        auto& m=projected->meshes[i];auto& dest=out.mMeshes[i];
        dest.material_index=m.material_index;dest.alpha=m.alpha;dest.double_sided=m.double_sided;
        const auto count=m.positions.size();dest.local_positions.reserve(count);dest.local_normals.reserve(count);dest.uv.reserve(count);
        for (std::size_t j=0;j<count;++j)
        {
            const auto& p=m.positions[j];const auto& n=m.normals[j];const auto& uv=m.uv[j];
            // Deliberately keep both module meshes model-local; each bay
            // translation stays separate. GPU seam/precision is unverified.
            dest.local_positions.emplace_back(p[0],p[1],p[2],0.f);
            dest.local_normals.emplace_back(n[0],n[1],n[2],0.f);
            dest.uv.emplace_back(uv[0],uv[1]);
        }
        dest.indices=std::move(m.indices);
    }
    out.mSections=std::move(projected->sections);
    out.mInstances.reserve(projected->instances.size());
    for (auto& p:projected->instances)
        out.mInstances.push_back({std::move(p.id),std::move(p.parent_instance_id),p.module_index,p.row,p.column,p.global_origin,
            LLVector4a(p.render_origin[0],p.render_origin[1],p.render_origin[2],0.f),p.global_bounds,p.render_bounds,std::move(p.projected_fallback_ids)});
    if (!out.matchesFrame(frame)) return std::nullopt;
    return std::optional<Stage>{std::move(out)};
}
}
