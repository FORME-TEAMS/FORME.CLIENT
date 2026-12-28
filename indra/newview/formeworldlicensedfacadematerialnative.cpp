/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldlicensedfacadematerialnative.h"
#include <new>
#include <utility>

namespace ForMeWorldLicensedFacadeMaterialNative
{
namespace
{
static_assert(std::is_same_v<U8,std::uint8_t>);
static_assert(Stage::MAX_TRANSFER_IMAGE_BYTES==223696200);
bool validShape(std::size_t side,S8 c)
{
    return side>0 && side<=Mips::SIDE && !(side&(side-1)) && (c==2 || c==3 || c==4);
}
bool imageShape(const LLImageRaw* image,std::size_t side,S8 c)
{
    return validShape(side,c) && image && !image->isBufferInvalid() && image->getWidth()==side && image->getHeight()==side &&
        image->getComponents()==c && image->getDataSize()==static_cast<S32>(side*side*c);
}
LLPointer<LLImageRaw> copyImage(const Source::Image* src,std::size_t side,S8 c)
{
    if (!validShape(side,c) || !src || src->width!=side || src->height!=side || src->components!=static_cast<std::size_t>(c) ||
        src->pixels.size()!=side*side*c) return {};
    LLPointer<LLImageRaw> image=new LLImageRaw(static_cast<U16>(side),static_cast<U16>(side),c);
    if (!image) return {};
    {
        LLImageDataLock lock(image.get());
        if (!imageShape(image.get(),side,c) || !image->getData()) return {};
        std::memcpy(image->getData(),src->pixels.data(),src->pixels.size());
    }
    return image;
}
const Source::Image* sourceImage(const Mips::Stage& stage,std::size_t map,std::size_t level)
{
    if (map<3) return stage.base(map,level);
    if (map<5) return stage.normals(map-3,level);
    if (map<7) return stage.roughMetal(map-5,level);
    return nullptr;
}
}
Stage::Stage(Stage&& other) noexcept : mFrame(std::move(other.mFrame)),mPins(std::move(other.mPins)),mBay(std::move(other.mBay)),
    mParent(std::move(other.mParent)),mFallbacks(std::move(other.mFallbacks)),mLevels(std::move(other.mLevels))
{
    other.mFrame.tile_id.clear();other.mPins=SourcePins{};other.mBay.clear();other.mParent.clear();other.mFallbacks.clear();other.mLevels.clear();
}
const LLImageRaw* Stage::image(Map map,std::size_t level) const &
{
    const auto index=static_cast<std::size_t>(map);
    if (index>=COMPONENTS.size() || level>=mLevels.size()) return nullptr;
    return mLevels[level][index].get();
}
bool Stage::matchesFrame(const Snapshot& frame) const
{
    if (mPins.manifest_sha256!=Source::Fac::MANIFEST_SHA || mBay!=Source::BAY || mParent!=Source::PARENT || mFallbacks.size()!=1 ||
        mFallbacks[0]!=Source::FALLBACK || mLevels.size()!=Mips::LEVEL_COUNT || !Mass::matchesFrame(mFrame,frame)) return false;
    for (std::size_t i=0;i<COMPONENTS.size();++i)
    {
        if (mPins.source_paths[i]!=Source::PATHS[i] || mPins.encoded_source_sha256[i]!=Source::DIGESTS[i]) return false;
        for (std::size_t l=0;l<mLevels.size();++l)
            if (!imageShape(image(static_cast<Map>(i),l),Mips::SIDE>>l,COMPONENTS[i])) return false;
    }
    return true;
}
std::optional<Stage> Stage::build(Mips::Stage&& source,const Snapshot& frame)
{
    if (!source.matchesFrame(frame) || !source.source()) return std::nullopt;
    // Transactional copy: retain typed source until ALL native CPU copies and
    // frame checks succeed. Null/invalid returned buffers and std::bad_alloc
    // leave source alive; native fatal allocator termination is not recoverable here.
    try
    {
        Stage out;
        out.mFrame={frame.identity,frame.origin.attachment,frame.origin.frame_sequence,frame.origin.origin_generation,
            frame.origin.render_origin,std::string(Mass::TILE),Mass::BOUNDS,{}};
        out.mPins.manifest_sha256=std::string(Source::Fac::MANIFEST_SHA);
        for (std::size_t i=0;i<COMPONENTS.size();++i)
        {
            out.mPins.source_paths[i]=std::string(Source::PATHS[i]);out.mPins.encoded_source_sha256[i]=std::string(Source::DIGESTS[i]);
        }
        out.mBay=source.source()->bay();out.mParent=source.source()->parent();out.mFallbacks=source.source()->fallbacks();
        out.mLevels.resize(Mips::LEVEL_COUNT);
        for (std::size_t l=0;l<Mips::LEVEL_COUNT;++l) for (std::size_t i=0;i<COMPONENTS.size();++i)
        {
            auto image=copyImage(sourceImage(source,i,l),Mips::SIDE>>l,COMPONENTS[i]);
            if (!image) return std::nullopt;
            out.mLevels[l][i]=std::move(image);
        }
        if (!out.matchesFrame(frame)) return std::nullopt;
        std::move(source).discard();
        return std::optional<Stage>{std::move(out)};
    }
    catch (const std::bad_alloc&) {return std::nullopt;}
}
}
