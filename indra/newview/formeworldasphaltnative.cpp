/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldasphaltnative.h"
#include <cstring>
#include <type_traits>
#include <utility>

namespace ForMeWorldAsphaltNative
{
static_assert(std::is_same_v<U8,std::uint8_t>);
namespace
{
bool roadShape(const Asphalt::Packet& road,const Snapshot& frame)
{
    const auto& p=road.ribbon;
    if (p.first_section>=Asphalt::MAX_STATIONS-1 || !p.section_count ||
        p.section_count>Asphalt::MAX_STATIONS-1-p.first_section) return false;
    const auto count=2*(p.section_count+1);
    // Metadata/shape association with an already supplied typed packet, not
    // admission or revalidation of arbitrary road geometry or raw source.
    return p.positions.size()==count && p.uv.size()==count && p.normals.size()==count &&
        p.tangents.size()==count && p.indices.size()==6*p.section_count &&
        road.texture_uv.size()==count && Asphalt::matchesFrame(road,frame);
}
bool imageShape(const LLImageRaw* image,std::size_t side,S8 components)
{
    return image && !image->isBufferInvalid() && image->getWidth()==side && image->getHeight()==side &&
        image->getComponents()==components && image->getDataSize()==static_cast<S32>(side*side*components);
}
LLPointer<LLImageRaw> copyImage(std::vector<std::uint8_t>& bytes,std::size_t side,S8 components)
{
    if (bytes.size()!=side*side*components) return {};
    LLPointer<LLImageRaw> image=new LLImageRaw(static_cast<U16>(side),static_cast<U16>(side),components);
    if (!image) return {};
    {
        LLImageDataLock lock(image.get());
        if (!imageShape(image.get(),side,components) || !image->getData()) return {};
        std::memcpy(image->getData(),bytes.data(),bytes.size());
    }
    std::vector<std::uint8_t>().swap(bytes);
    return image;
}
}
Stage::Stage(Stage&& other) noexcept : mBinding(std::move(other.mBinding)),mPins(std::move(other.mPins)),mLevels(std::move(other.mLevels))
{
    other.mLevels.clear();other.mPins=SourcePins{};
    other.mBinding.required_tiles.clear();other.mBinding.first_section=0;other.mBinding.section_count=0;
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
    if (mPins.material_id!=Asphalt::MATERIAL_ID || mPins.manifest_sha256!=Asphalt::MANIFEST_SHA ||
        mPins.base_png_sha256!=Mips::BASE_PNG_SHA || mPins.normal_png_sha256!=Mips::NORMAL_PNG_SHA ||
        mPins.roughness_png_sha256!=Mips::ROUGHNESS_PNG_SHA || !Road::Detail::validDigest(mPins.road_sha256) ||
        mBinding.road_id!=Asphalt::ROAD_ID || mLevels.size()!=Mips::LEVEL_COUNT ||
        !Road::matchesFrame(mBinding,frame)) return false;
    for (std::size_t i=0;i<mLevels.size();++i)
    {
        const auto side=Mips::SIDE>>i;
        if (!imageShape(image(Map::BaseSrgb,i),side,3) || !imageShape(image(Map::NormalGl,i),side,3) ||
            !imageShape(image(Map::RoughnessLinear,i),side,1)) return false;
    }
    return true;
}
bool Stage::matchesRoad(const Asphalt::Packet& road,const Snapshot& frame) const
{
    return matchesFrame(frame) && roadShape(road,frame) && road.source_road_sha256==mPins.road_sha256 &&
        road.source_material_manifest_sha256==mPins.manifest_sha256 && road.ribbon.first_section==mBinding.first_section &&
        road.ribbon.section_count==mBinding.section_count && road.ribbon.required_tiles==mBinding.required_tiles;
}
std::optional<Stage> Stage::build(const Mips::Input& input,const Asphalt::Packet& road,const Snapshot& frame)
{
    if (!roadShape(road,frame)) return std::nullopt;
    auto chain=Mips::build(input,road.source_material_manifest_sha256);
    if (!chain || !Mips::matchesMaterial(*chain,road)) return std::nullopt;
    Stage out;
    const auto& p=road.ribbon;auto& m=out.mBinding;
    m.identity=p.identity;m.attachment=p.attachment;m.frame_sequence=p.frame_sequence;m.origin_generation=p.origin_generation;
    m.render_origin=p.render_origin;m.road_id=p.road_id;m.first_section=p.first_section;m.section_count=p.section_count;
    m.required_tiles=p.required_tiles;m.surface=p.surface;
    out.mPins={std::move(chain->material_id),std::move(chain->manifest_sha256),road.source_road_sha256,
        std::move(chain->base_png_sha256),std::move(chain->normal_png_sha256),std::move(chain->roughness_png_sha256)};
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
    if (!out.matchesRoad(road,frame)) return std::nullopt;
    return std::optional<Stage>{std::move(out)};
}
}
