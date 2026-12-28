/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldcoastalnative.h"
#include "formeworldroadnativeselected.h"

namespace ForMeWorldCoastalNative
{
// Native CPU ownership for all selected exact coastal PBR intervals. One
// road marking chain and two shared material image sets, no GL/draw/scene.
class SelectedStage final
{
public:
    SelectedStage(const SelectedStage&)=delete;
    SelectedStage& operator=(const SelectedStage&)=delete;
    SelectedStage(SelectedStage&& other) noexcept;
    SelectedStage& operator=(SelectedStage&&)=delete;
    static constexpr std::size_t PBR_BYTES=Stage::PBR_BYTES;
    static std::optional<SelectedStage> build(const Source::Coast::Owner& road,const Source::Owner& materials,
        const Decode::Owner& decoded,const ForMeWorldFrame::Controller& controller,const ForMeWorldFrame::Attachment& attachment,
        std::uint64_t sequence,std::size_t section_budget,std::size_t interval_budget,std::size_t width,std::size_t height);
    bool matchesFrame(const Snapshot& frame) const;
    const Native::SelectedStage& road() const & {return mRoad;}
    const Native::SelectedStage& road() const &&=delete;
    std::span<const LLVector2> textureUv(std::size_t interval,std::size_t surface) const &;
    std::span<const LLVector2> textureUv(std::size_t,std::size_t) const &&=delete;
    // Material 0 asphalt,1 shared gravel; map 0 RGB base,1 RGB GL normal,2 L roughness.
    // Valid empty selections own no image sets.
    const LLImageRaw* image(std::size_t material,std::size_t map,std::size_t level) const &;
    const LLImageRaw* image(std::size_t,std::size_t,std::size_t) const &&=delete;
    static constexpr bool runtimeReady(){return false;}
private:
    explicit SelectedStage(Native::SelectedStage&& road):mRoad(std::move(road)){}
    struct Images {std::array<LLPointer<LLImageRaw>,3> map;};
    Native::SelectedStage mRoad;
    std::vector<std::array<std::vector<LLVector2>,3>> mUv;
    std::array<std::vector<Images>,2> mImages;
};
}
