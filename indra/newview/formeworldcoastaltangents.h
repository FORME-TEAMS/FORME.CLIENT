/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldcoastalnative.h"

namespace ForMeWorldCoastalTangents
{
namespace Native=ForMeWorldCoastalNative;
using Native::Snapshot;
namespace Detail
{
// Shared internal original-corner Mikk path; no input ownership transfer.
std::optional<std::vector<LLVector4a>> buildSurface(const ForMeWorldRoadNative::Surface& surface,
    std::span<const LLVector2> uv);
}
// MikkTSpace output in original triangle-corner order, using PBR UVs.
// Original indexed geometry and marking UV/tangent data remain unchanged.
class Stage final
{
public:
    Stage(const Stage&)=delete;Stage& operator=(const Stage&)=delete;
    Stage(Stage&& other) noexcept;
    Stage& operator=(Stage&&)=delete;
    static constexpr bool runtimeReady(){return false;}
    static constexpr std::size_t MAX_CORNERS=3*769*6;
    static std::optional<Stage> build(Native::Stage&& source,const Snapshot& frame);
    bool matchesFrame(const Snapshot& frame) const;
    const Native::Stage* source() const & {return mSource?&*mSource:nullptr;}
    const Native::Stage* source() const &&=delete;
    std::span<const LLVector4a> tangents(std::size_t surface) const &
    {return mSource && surface<3?std::span<const LLVector4a>(mTangents[surface]):std::span<const LLVector4a>{};}
    std::span<const LLVector4a> tangents(std::size_t) const &&=delete;
private:
    Stage()=default;
    std::optional<Native::Stage> mSource;
    std::array<std::vector<LLVector4a>,3> mTangents;
};
}
