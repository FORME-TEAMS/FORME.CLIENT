/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldlicensedfacadeuploadprep.h"

namespace ForMeWorldLicensedFacadeTangents
{
namespace Upload=ForMeWorldLicensedFacadeUploadPrep;
using Upload::Snapshot;
constexpr std::size_t TANGENTS=Upload::CORNERS;
constexpr std::size_t TANGENT_BYTES=TANGENTS*sizeof(LLVector4a);
// Genuine MikkTSpace callback output in model-local ENU: tangent xyz and
// orientation sign w. No GPU basis, normal-map shader, weld or GL claim.
class Stage final
{
public:
    Stage(const Stage&)=delete;
    Stage& operator=(const Stage&)=delete;
    Stage(Stage&& other) noexcept;
    Stage& operator=(Stage&&)=delete;
    static constexpr bool runtimeReady() {return false;}
    static std::optional<Stage> build(Upload::Stage&& source,const Snapshot& frame);
    bool matchesFrame(const Snapshot& frame) const;
    bool tangentReady() const;
    const Upload::Stage* source() const & {return mSource?&*mSource:nullptr;}
    const Upload::Stage* source() const &&=delete;
    std::span<const LLVector4a> tangents(std::size_t draw) const &
    {return mSource && draw<mTangents.size()?std::span<const LLVector4a>(mTangents[draw]):std::span<const LLVector4a>{};}
    std::span<const LLVector4a> tangents(std::size_t) const &&=delete;
private:
    Stage()=default;
    std::optional<Upload::Stage> mSource;
    std::array<std::vector<LLVector4a>,Upload::Draw::Stage::DRAW_COUNT> mTangents;
};
}
