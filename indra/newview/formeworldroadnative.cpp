/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldroadnative.h"
#include <type_traits>
#include <utility>

namespace ForMeWorldRoadNative
{
using ForMeWorldRoadProjection::Packet;
static_assert(sizeof(LLVector4a)==4*sizeof(float) && alignof(LLVector4a)>=16);
static_assert(sizeof(LLVector2)==2*sizeof(float));
static_assert(std::is_same_v<U16,std::uint16_t>);

Stage::Stage(Stage&& other) noexcept : mSurfaces(std::move(other.mSurfaces)),mPaint(std::move(other.mPaint)),
    mPaintImages(std::move(other.mPaintImages)),mSourcePins(std::move(other.mSourcePins))
{
    other.mSurfaces.clear();other.mPaint.reset();other.mPaintImages.reset();other.mSourcePins.reset();
}

bool Stage::matchesFrame(const Snapshot& frame) const
{
    return !mSurfaces.empty() && std::all_of(mSurfaces.begin(),mSurfaces.end(),
        [&](const Surface& surface)
        {
            return !surface.mPositions.empty() &&
                ForMeWorldRoadProjection::matchesFrame(surface.mBinding,frame);
        });
}

std::optional<Stage> Stage::buildRibbon(const Strip& ribbon,const Snapshot& frame,
    std::size_t first_section,std::size_t section_count)
{
    auto source=ForMeWorldRoadProjection::project(ribbon,frame,first_section,section_count);
    if (!source) return std::nullopt;
    std::vector<Packet> packets;
    packets.push_back(std::move(*source));
    return fromPackets(std::move(packets),frame);
}

std::optional<Stage> Stage::buildCorridor(const Strip& ribbon,const Shoulders& shoulders,
    std::string_view expected_strip_sha256,const Snapshot& frame,
    std::size_t first_section,std::size_t section_count)
{
    auto source=ForMeWorldRoadProjection::project(ribbon,frame,first_section,section_count);
    if (!source) return std::nullopt;
    auto sides=ForMeWorldRoadProjection::projectShoulders(
        ribbon,shoulders,expected_strip_sha256,frame,first_section,section_count);
    if (!sides) return std::nullopt;
    std::vector<Packet> packets;
    packets.reserve(3);
    packets.push_back(std::move(*source));
    packets.push_back(std::move(sides->left));
    packets.push_back(std::move(sides->right));
    return fromPackets(std::move(packets),frame);
}

std::optional<Stage> Stage::buildAttributedRibbon(const Strip& ribbon,const Snapshot& frame,
    std::size_t first_section,std::size_t section_count)
{
    auto source=ForMeWorldRoadProjection::projectAttributed(ribbon,frame,first_section,section_count);
    if (!source) return std::nullopt;
    std::vector<Packet> packets;
    packets.push_back(std::move(*source));
    return fromPackets(std::move(packets),frame,true);
}

std::optional<Stage> Stage::buildAttributedCorridor(const Strip& ribbon,const Shoulders& shoulders,
    std::string_view expected_strip_sha256,const Snapshot& frame,
    std::size_t first_section,std::size_t section_count)
{
    auto source=ForMeWorldRoadProjection::projectAttributed(ribbon,frame,first_section,section_count);
    if (!source) return std::nullopt;
    auto sides=ForMeWorldRoadProjection::projectAttributedShoulders(
        ribbon,shoulders,expected_strip_sha256,frame,first_section,section_count);
    if (!sides) return std::nullopt;
    std::vector<Packet> packets;
    packets.reserve(3);
    packets.push_back(std::move(*source));
    packets.push_back(std::move(sides->left));
    packets.push_back(std::move(sides->right));
    return fromPackets(std::move(packets),frame,true);
}

std::optional<Stage> Stage::buildPaintedRibbon(const Strip& ribbon,const ForMeWorldRoadPaint::Profile& paint,
    std::string_view expected_strip_sha256,const Snapshot& frame,
    std::size_t first_section,std::size_t section_count,std::size_t width,std::size_t height)
{
    auto source=ForMeWorldRoadPaint::build(ribbon,paint,expected_strip_sha256,frame,first_section,section_count,width,height);
    if (!source) return std::nullopt;
    std::vector<Packet> packets;
    packets.push_back(std::move(source->ribbon));
    auto stage=fromPackets(std::move(packets),frame,true);
    if (!stage) return std::nullopt;
    stage->mPaint=std::move(source->mask);
    return stage;
}

std::optional<Stage> Stage::buildPaintedCorridor(const Strip& ribbon,const Shoulders& shoulders,
    const ForMeWorldRoadPaint::Profile& paint,std::string_view expected_strip_sha256,const Snapshot& frame,
    std::size_t first_section,std::size_t section_count,std::size_t width,std::size_t height)
{
    auto source=ForMeWorldRoadPaint::build(ribbon,paint,expected_strip_sha256,frame,first_section,section_count,width,height);
    if (!source) return std::nullopt;
    auto sides=ForMeWorldRoadProjection::projectAttributedShoulders(
        ribbon,shoulders,expected_strip_sha256,frame,first_section,section_count);
    if (!sides) return std::nullopt;
    std::vector<Packet> packets;
    packets.reserve(3);
    packets.push_back(std::move(source->ribbon));
    packets.push_back(std::move(sides->left));
    packets.push_back(std::move(sides->right));
    auto stage=fromPackets(std::move(packets),frame,true);
    if (!stage) return std::nullopt;
    stage->mPaint=std::move(source->mask);
    return stage;
}

std::optional<Stage> Stage::buildPaintMipRibbon(const Strip& ribbon,const ForMeWorldRoadPaint::Profile& paint,
    std::string_view expected_strip_sha256,const Snapshot& frame,
    std::size_t first_section,std::size_t section_count,std::size_t width,std::size_t height)
{
    auto source=ForMeWorldRoadPaint::buildMipChain(ribbon,paint,expected_strip_sha256,frame,
        first_section,section_count,width,height);
    if (!source) return std::nullopt;
    std::vector<Packet> packets;
    packets.push_back(std::move(source->ribbon));
    auto stage=fromPackets(std::move(packets),frame,true);
    if (!stage) return std::nullopt;
    auto images=fromMips(std::move(source->chain),ribbon.road_id,expected_strip_sha256);
    if (!images) return std::nullopt;
    stage->mPaintImages.emplace(std::move(*images));
    return stage;
}

std::optional<Stage> Stage::buildPaintMipCorridor(const Strip& ribbon,const Shoulders& shoulders,
    const ForMeWorldRoadPaint::Profile& paint,std::string_view expected_strip_sha256,const Snapshot& frame,
    std::size_t first_section,std::size_t section_count,std::size_t width,std::size_t height)
{
    auto source=ForMeWorldRoadPaint::buildMipChain(ribbon,paint,expected_strip_sha256,frame,
        first_section,section_count,width,height);
    if (!source) return std::nullopt;
    auto sides=ForMeWorldRoadProjection::projectAttributedShoulders(
        ribbon,shoulders,expected_strip_sha256,frame,first_section,section_count);
    if (!sides) return std::nullopt;
    std::vector<Packet> packets;
    packets.reserve(3);
    packets.push_back(std::move(source->ribbon));
    packets.push_back(std::move(sides->left));
    packets.push_back(std::move(sides->right));
    auto stage=fromPackets(std::move(packets),frame,true);
    if (!stage) return std::nullopt;
    auto images=fromMips(std::move(source->chain),ribbon.road_id,expected_strip_sha256);
    if (!images) return std::nullopt;
    stage->mPaintImages.emplace(std::move(*images));
    return stage;
}

std::optional<PaintImages> Stage::fromMips(ForMeWorldRoadPaint::MipChain&& chain,
    std::string_view road_id,std::string_view expected_strip_sha256)
{
    if (chain.levels.empty() || chain.levels.size()>ForMeWorldRoadPaint::MAX_MIP_LEVELS) return std::nullopt;
    auto width=chain.levels.front().width,height=chain.levels.front().height;
    if (!ForMeWorldRoadPaint::Detail::validDimension(width) ||
        !ForMeWorldRoadPaint::Detail::validDimension(height)) return std::nullopt;
    std::size_t rg_bytes=0,rgba_bytes=0;
    for (std::size_t i=0;i<chain.levels.size();++i)
    {
        const auto& mask=chain.levels[i];
        const auto count=width*height; // validated 1..1024
        if (mask.road_id!=road_id || mask.source_strip_sha256!=expected_strip_sha256 ||
            mask.width!=width || mask.height!=height || mask.rg.size()!=2*count ||
            2*count>ForMeWorldRoadPaint::MAX_MIP_RG_BYTES-rg_bytes ||
            4*count>PaintImages::MAX_RGBA_BYTES-rgba_bytes ||
            (width==1 && height==1)!=(i+1==chain.levels.size())) return std::nullopt;
        rg_bytes+=2*count;rgba_bytes+=4*count;
        width=std::max<std::size_t>(1,width/2);height=std::max<std::size_t>(1,height/2);
    }
    PaintImages result;
    result.mRoadId=road_id;result.mSourceStripSha256=expected_strip_sha256;
    result.mLevels.reserve(chain.levels.size());
    for (auto& mask:chain.levels)
    {
        const auto count=mask.width*mask.height;
        LLPointer<LLImageRaw> image=new LLImageRaw(static_cast<U16>(mask.width),static_cast<U16>(mask.height),4);
        if (!image) return std::nullopt;
        {
            LLImageDataLock lock(image.get());
            if (image->isBufferInvalid() || image->getWidth()!=mask.width || image->getHeight()!=mask.height ||
                image->getComponents()!=4 || image->getDataSize()!=static_cast<S32>(4*count)) return std::nullopt;
            auto* data=image->getData();
            if (!data) return std::nullopt;
            for (std::size_t i=0;i<count;++i)
            {
                data[4*i]=mask.rg[2*i];data[4*i+1]=mask.rg[2*i+1];
                data[4*i+2]=0;data[4*i+3]=255;
            }
        }
        // Retain only the native pixels, not a second base mask/chain.
        std::vector<std::uint8_t>().swap(mask.rg);
        result.mLevels.push_back(std::move(image));
    }
    return std::optional<PaintImages>{std::move(result)};
}

std::optional<Stage> Stage::fromPackets(std::vector<Packet>&& packets,const Snapshot& frame,bool include_basis)
{
    constexpr std::array<SurfaceKind,3> ordering{
        SurfaceKind::Ribbon,SurfaceKind::LeftShoulder,SurfaceKind::RightShoulder};
    if (packets.size()!=1 && packets.size()!=3) return std::nullopt;
    const auto& base=packets.front();
    // Defensive common-frame and interval checks before allocating any native
    // arrays; all source geometry comes from the internal validated builders.
    for (std::size_t i=0;i<packets.size();++i)
    {
        const auto& p=packets[i];
        if (p.surface!=ordering[i] || p.road_id!=base.road_id ||
            p.first_section!=base.first_section || p.section_count!=base.section_count ||
            p.section_count==0 || p.section_count>=ForMeWorldRoadProjection::MAX_STATIONS ||
            p.positions.size()!=2*(p.section_count+1) || p.uv.size()!=p.positions.size() ||
            p.indices.size()!=6*p.section_count ||
            (include_basis ? p.normals.size()!=p.positions.size() || p.tangents.size()!=p.positions.size() :
                !p.normals.empty() || !p.tangents.empty()) ||
            !ForMeWorldRoadProjection::matchesFrame(p,frame)) return std::nullopt;
    }
    Stage result;
    result.mSurfaces.reserve(packets.size());
    for (auto& packet:packets)
    {
        Surface surface;
        surface.mPositions.reserve(packet.positions.size());
        surface.mUv.reserve(packet.uv.size());
        if (include_basis)
        {
            surface.mNormals.reserve(packet.normals.size());
            surface.mTangents.reserve(packet.tangents.size());
        }
        for (std::size_t i=0;i<packet.positions.size();++i)
        {
            const auto& p=packet.positions[i];
            const auto& uv=packet.uv[i];
            surface.mPositions.emplace_back(p[0],p[1],p[2],0.f);
            surface.mUv.emplace_back(uv[0],uv[1]);
            if (include_basis)
            {
                const auto& n=packet.normals[i];const auto& t=packet.tangents[i];
                surface.mNormals.emplace_back(n[0],n[1],n[2],0.f);
                surface.mTangents.emplace_back(t[0],t[1],t[2],t[3]);
            }
        }
        surface.mIndices=std::move(packet.indices);
        // Keep only small frame/surface metadata; release backing memory, not
        // just sizes. No second large projected geometry/basis array persists.
        std::vector<ForMeWorldCoordinates::RenderPosition>().swap(packet.positions);
        std::vector<std::array<float,2>>().swap(packet.uv);
        std::vector<std::uint16_t>().swap(packet.indices);
        std::vector<std::array<float,3>>().swap(packet.normals);
        std::vector<std::array<float,4>>().swap(packet.tangents);
        surface.mBinding=std::move(packet);
        result.mSurfaces.push_back(std::move(surface));
    }
    return std::optional<Stage>{std::move(result)};
}
}
