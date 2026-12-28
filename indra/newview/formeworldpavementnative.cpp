/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldpavementnative.h"
#include <utility>

namespace ForMeWorldPavementNative
{
namespace
{
using ForMeWorldPbrNativeImage::copyImage;
using ForMeWorldPbrNativeImage::imageShape;
bool packetShape(const Pavement::Packet& pavement,const Snapshot& frame)
{
    // Association with an already supplied typed packet, not re-admission
    // of arbitrary geometry or decoded source provenance.
    if (!pavement.geometry.binding.buildings.empty() || !Pavement::matchesFrame(pavement,frame)) return false;
    for (std::size_t i=0;i<pavement.pieces.size();++i)
    {
        const auto& id=pavement.pieces[i].piece_id;
        if (!id.starts_with(Pavement::Ped::PREFIX) || id.size()>Pavement::Ped::PREFIX.size()+7 ||
            (i && pavement.pieces[i-1].piece_id>=id)) return false;
    }
    return true;
}
}
Stage::Stage(Stage&& other) noexcept : mFrameBinding(std::move(other.mFrameBinding)),mPins(std::move(other.mPins)),
    mPieces(std::move(other.mPieces)),mLevels(std::move(other.mLevels))
{
    other.mPieces.clear();other.mLevels.clear();other.mPins=SourcePins{};
    other.mFrameBinding.tile_id.clear();
}
const LLImageRaw* Stage::image(Map map,std::size_t level) const &
{
    if (level>=mLevels.size()) return nullptr;
    const auto& v=mLevels[level];
    switch (map)
    {
        case Map::BaseSrgb: return v.base.get();
        case Map::NormalGl: return v.normal.get();
        case Map::RoughnessLinear: return v.roughness.get();
    }
    return nullptr;
}
bool Stage::matchesFrame(const Snapshot& frame) const
{
    if (mPins.material_id!=Pavement::MATERIAL_ID || mPins.manifest_sha256!=Pavement::MANIFEST_SHA ||
        mPins.promenade_sha256!=Pavement::PROMENADE_SHA || mPins.base_png_sha256!=Mips::BASE_PNG_SHA ||
        mPins.normal_png_sha256!=Mips::NORMAL_PNG_SHA || mPins.roughness_png_sha256!=Mips::ROUGHNESS_PNG_SHA ||
        mPieces.size()!=Pavement::Ped::PIECES || mLevels.size()!=Mips::LEVEL_COUNT || !Mass::matchesFrame(mFrameBinding,frame)) return false;
    for (std::size_t i=0;i<mLevels.size();++i)
    {
        const auto side=Mips::SIDE>>i;
        if (!imageShape(image(Map::BaseSrgb,i),side,3) || !imageShape(image(Map::NormalGl,i),side,3) ||
            !imageShape(image(Map::RoughnessLinear,i),side,1)) return false;
    }
    return true;
}
bool Stage::matchesPavement(const Pavement::Packet& pavement,const Snapshot& frame) const
{
    if (!matchesFrame(frame) || !packetShape(pavement,frame) || pavement.source_promenade_sha256!=mPins.promenade_sha256 ||
        pavement.source_material_manifest_sha256!=mPins.manifest_sha256) return false;
    for (std::size_t i=0;i<mPieces.size();++i)
    {
        const auto& p=mPieces[i];const auto& mesh=pavement.geometry.pieces[i];
        if (p.id!=pavement.pieces[i].piece_id || p.vertex_count!=mesh.positions.size() || p.triangle_count!=mesh.indices.size()/3) return false;
    }
    return true;
}
std::optional<Stage> Stage::build(const Mips::Input& input,const Pavement::Packet& pavement,const Snapshot& frame)
{
    if (!packetShape(pavement,frame)) return std::nullopt;
    auto chain=Mips::build(input,pavement.source_material_manifest_sha256);
    if (!chain || !Mips::matchesFrame(*chain,pavement,frame)) return std::nullopt;
    Stage out;
    const auto& b=pavement.geometry.binding;
    out.mFrameBinding={b.identity,b.attachment,b.frame_sequence,b.origin_generation,b.render_origin,b.tile_id,b.tile_bounds,{}};
    out.mPins={std::move(chain->material_id),std::move(chain->manifest_sha256),pavement.source_promenade_sha256,
        std::move(chain->base_png_sha256),std::move(chain->normal_png_sha256),std::move(chain->roughness_png_sha256)};
    out.mPieces.reserve(pavement.pieces.size());
    for (std::size_t i=0;i<pavement.pieces.size();++i)
    {
        const auto& mesh=pavement.geometry.pieces[i];
        out.mPieces.push_back({pavement.pieces[i].piece_id,mesh.positions.size(),mesh.indices.size()/3});
    }
    out.mLevels.reserve(Mips::LEVEL_COUNT);
    for (auto& level:chain->levels)
    {
        Images images;
        images.base=copyImage(level.base_srgb,level.width,3);
        if (!images.base) return std::nullopt;
        images.normal=copyImage(level.normal_gl,level.width,3);
        if (!images.normal) return std::nullopt;
        images.roughness=copyImage(level.roughness_linear,level.width,1);
        if (!images.roughness) return std::nullopt;
        out.mLevels.push_back(std::move(images));
    }
    if (!out.matchesPavement(pavement,frame)) return std::nullopt;
    return std::optional<Stage>{std::move(out)};
}
}
