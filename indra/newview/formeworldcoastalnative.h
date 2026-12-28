/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldroadnative.h"
#include "formeworldcoastaltexturedecode.h"
namespace ForMeWorldCoastalNative
{
namespace Source=ForMeWorldCoastalMaterials;
namespace Decode=ForMeWorldCoastalTextureDecode;
namespace Native=ForMeWorldRoadNative;
namespace Mips=ForMeWorldAsphaltMips;
using Source::Snapshot;
// Internal CPU geometry/marking parity checks shared by the single and
// selected corridor owners. No admission of caller-supplied native data.
namespace Detail
{
bool sameSurface(const Native::Surface& native,const Source::Road::Packet& source);
bool samePaint(const Native::PaintImages& native,const Source::Coast::Paint::MipChain& source);
}
// One native CPU mesh+marking owner, separate PBR UVs and two reusable sets
// of RGB/RGB/L mip byte images. Both shoulders share one gravel image set.
// No GL/sampler, normal-map tangent certification, drawable or activation.
class Stage final
{
public:
    Stage(const Stage&)=delete;Stage& operator=(const Stage&)=delete;
    Stage(Stage&&) noexcept=default;Stage& operator=(Stage&&)=delete;
    static constexpr std::size_t PBR_BYTES=2*Mips::MAX_OUTPUT_BYTES;
    static std::optional<Stage> build(const Source::Coast::Owner& road,const Source::Owner& materials,const Decode::Owner& decoded,
        const Snapshot& frame,std::size_t first,std::size_t count,std::size_t width,std::size_t height);
    bool matchesFrame(const Snapshot& frame) const;
    const Native::Stage& road() const & {return mRoad;}
    const Native::Stage& road() const &&=delete;
    std::span<const LLVector2> textureUv(std::size_t surface) const &
    {return surface<3?std::span<const LLVector2>(mUv[surface]):std::span<const LLVector2>{};}
    std::span<const LLVector2> textureUv(std::size_t) const &&=delete;
    // Material 0 asphalt,1 shared gravel; map 0 RGB base,1 RGB GL normal,2 L roughness.
    const LLImageRaw* image(std::size_t material,std::size_t map,std::size_t level) const &;
    const LLImageRaw* image(std::size_t,std::size_t,std::size_t) const &&=delete;
    static constexpr bool runtimeReady(){return false;}
private:
    explicit Stage(Native::Stage&& road):mRoad(std::move(road)){}
    struct Images {std::array<LLPointer<LLImageRaw>,3> map;};
    Native::Stage mRoad;
    std::array<std::vector<LLVector2>,3> mUv;
    std::array<std::vector<Images>,2> mImages;
};
}
