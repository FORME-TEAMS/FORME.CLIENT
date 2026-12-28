/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldlicensedfacadenative.h"
#include "formeworldlicensedfacadematerialnative.h"

namespace ForMeWorldLicensedFacadeDraw
{
namespace Geo=ForMeWorldLicensedFacadeNative;
namespace Tex=ForMeWorldLicensedFacadeMaterialNative;
namespace Fac=ForMeWorldLicensedFacade;
namespace Source=ForMeWorldLicensedFacadeMaterial;
using Fac::Snapshot;
// CPU preparation labels, not actual GPU state (blend, sorting, depth, cull).
enum class Pass {Opaque,Blend};
enum class Channel {BaseSrgb,NormalGL,RoughMetalRG};
struct Draw
{
    std::size_t primitive_index,material_index,vertex_count,index_count;
    Pass pass;
    bool double_sided;
    Tex::Map base,normal,rough_metal;
};
constexpr std::array<Draw,3> DRAWS{{
    {0,2,Fac::VCOUNTS[0],3*Fac::TCOUNTS[0],Pass::Opaque,true,Tex::Map::PlasterBaseSrgb,Tex::Map::PlasterNormalGL,Tex::Map::PlasterRoughMetalRG},
    {1,0,Fac::VCOUNTS[1],3*Fac::TCOUNTS[1],Pass::Opaque,true,Tex::Map::ObjectsBaseSrgb,Tex::Map::ObjectsNormalGL,Tex::Map::ObjectsRoughMetalRG},
    {2,1,Fac::VCOUNTS[2],3*Fac::TCOUNTS[2],Pass::Blend,true,Tex::Map::GlassBaseSrgbStraightAlpha,Tex::Map::ObjectsNormalGL,Tex::Map::ObjectsRoughMetalRG}}};
// One explicit draw-preparation owner, borrowing no caller-owned pointers.
// The two existing sources remain intact on validation rejection; after move
// only this object owns the 84 images. Geometry retains its previous private
// reusable module/placement data, but only the three selected meshes and one
// B01 placement are exposed. No vertex translation bake or fallback removal.
class Stage final
{
public:
    Stage(const Stage&)=delete;
    Stage& operator=(const Stage&)=delete;
    Stage(Stage&& other) noexcept :mGeometry(std::move(other.mGeometry)),mMaterial(std::move(other.mMaterial))
    {other.mGeometry.reset();other.mMaterial.reset();}
    Stage& operator=(Stage&&)=delete;
    static constexpr bool runtimeReady() {return false;}
    static constexpr std::size_t MAX_NATIVE_IMAGE_BYTES=Tex::Stage::MAX_NATIVE_BYTES;
    static constexpr std::size_t DRAW_COUNT=DRAWS.size();
    std::span<const Draw> draws() const & {return mGeometry && mMaterial?std::span<const Draw>(DRAWS):std::span<const Draw>{};}
    std::span<const Draw> draws() const &&=delete;
    const Geo::Instance* instance() const &
    {return mGeometry && mGeometry->instances().size()==Fac::BAYS?&mGeometry->instances().front():nullptr;}
    const Geo::Instance* instance() const &&=delete;
    const Geo::Mesh* mesh(std::size_t draw) const &
    {return mGeometry && draw<DRAWS.size()?&mGeometry->meshes()[DRAWS[draw].primitive_index]:nullptr;}
    const Geo::Mesh* mesh(std::size_t) const &&=delete;
    const Source::Material* material(std::size_t draw) const &
    {return mMaterial && draw<DRAWS.size()?&mMaterial->materials()[DRAWS[draw].material_index]:nullptr;}
    const Source::Material* material(std::size_t) const &&=delete;
    const LLImageRaw* image(std::size_t draw,Channel channel,std::size_t level) const &
    {
        if (!mMaterial || draw>=DRAWS.size() || level>=MipsLevels()) return nullptr;
        const auto& d=DRAWS[draw];
        switch(channel)
        {
            case Channel::BaseSrgb:return mMaterial->image(d.base,level);
            case Channel::NormalGL:return mMaterial->image(d.normal,level);
            case Channel::RoughMetalRG:return mMaterial->image(d.rough_metal,level);
        }
        return nullptr;
    }
    const LLImageRaw* image(std::size_t,Channel,std::size_t) const &&=delete;
    const Geo::SourcePins* geometryPins() const & {return mGeometry?&mGeometry->sourcePins():nullptr;}
    const Geo::SourcePins* geometryPins() const &&=delete;
    const Tex::SourcePins* materialPins() const & {return mMaterial?&mMaterial->sourcePins():nullptr;}
    const Tex::SourcePins* materialPins() const &&=delete;
    static constexpr std::size_t MipsLevels() {return Tex::Mips::LEVEL_COUNT;}
    bool matchesFrame(const Snapshot& f) const {return mGeometry && mMaterial && valid(*mGeometry,*mMaterial,f);}
    static std::optional<Stage> build(Geo::Stage&& geometry,Tex::Stage&& material,const Snapshot& frame)
    {
        if (!valid(geometry,material,frame)) return std::nullopt;
        // Both existing move constructors are noexcept. No allocation, image
        // copy, or further fallible validation beyond this transfer boundary.
        Stage out;out.mGeometry.emplace(std::move(geometry));out.mMaterial.emplace(std::move(material));
        return std::optional<Stage>{std::move(out)};
    }
private:
    Stage()=default;
    static bool valid(const Geo::Stage& geometry,const Tex::Stage& material,const Snapshot& frame)
    {
        if (!geometry.matchesFrame(frame) || !material.matchesFrame(frame) || geometry.sourcePins().manifest_sha256!=material.sourcePins().manifest_sha256 ||
            geometry.sourcePins().manifest_sha256!=Fac::MANIFEST_SHA || material.bay()!=Source::BAY || material.parent()!=Source::PARENT ||
            material.fallbacks().size()!=1 || material.fallbacks()[0]!=Source::FALLBACK || material.levels()!=MipsLevels()) return false;
        const auto& q=geometry.instances().front();
        if (q.id!=material.bay() || q.parent_instance_id!=material.parent() || q.projected_fallback_ids!=material.fallbacks() ||
            q.module_index!=0 || q.row!=1 || q.column!=1) return false;
        for (const auto& d:DRAWS)
        {
            const auto& mesh=geometry.meshes()[d.primitive_index];const auto& m=material.materials()[d.material_index];
            const auto alpha=d.pass==Pass::Blend?Fac::AlphaMode::Blend:Fac::AlphaMode::Opaque;
            if (mesh.material_index!=d.material_index || mesh.alpha!=alpha || m.alpha!=alpha || !mesh.double_sided || !m.double_sided ||
                mesh.local_positions.size()!=d.vertex_count || mesh.local_normals.size()!=d.vertex_count || mesh.uv.size()!=d.vertex_count ||
                mesh.indices.size()!=d.index_count || m.neutral_occlusion!=255 || m.metallic_factor!=(d.material_index==2?0.:1.) ||
                static_cast<std::size_t>(d.base)!=m.base_index || static_cast<std::size_t>(d.normal)!=3+m.normal_index ||
                static_cast<std::size_t>(d.rough_metal)!=5+m.rough_metal_index) return false;
            for (std::size_t l=0;l<MipsLevels();++l)
            {
                const auto* base=material.image(d.base,l);const auto* n=material.image(d.normal,l);const auto* rg=material.image(d.rough_metal,l);
                if (!base || !n || !rg || base->getComponents()!=(alpha==Fac::AlphaMode::Blend?4:3) || n->getComponents()!=3 || rg->getComponents()!=2) return false;
            }
        }
        return true;
    }
    std::optional<Geo::Stage> mGeometry;
    std::optional<Tex::Stage> mMaterial;
};
}
