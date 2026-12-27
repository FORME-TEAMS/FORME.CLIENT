/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "linden_common.h"
#include "llmath.h"
#include "llsimdmath.h"
#include "v2math.h"
#include "formeworldroadpaint.h"

namespace ForMeWorldRoadNative
{
using ForMeWorldRoadProjection::Strip;
using ForMeWorldRoadProjection::Shoulders;
using ForMeWorldRoadProjection::SurfaceKind;
using ForMeWorldFrame::Snapshot;
class Stage;

// Typed native CPU arrays only, not a vertex buffer or drawable. Ribbon UV
// and derived shoulder UV keep their existing chainage conventions.
class Surface final
{
public:
    Surface(const Surface&)=delete;
    Surface& operator=(const Surface&)=delete;
    Surface(Surface&&)=default;
    Surface& operator=(Surface&&)=delete;
    SurfaceKind kind() const { return mBinding.surface; }
    const std::string& roadId() const { return mBinding.road_id; }
    std::size_t firstSection() const { return mBinding.first_section; }
    std::size_t sectionCount() const { return mBinding.section_count; }
    const std::vector<std::string>& requiredTiles() const { return mBinding.required_tiles; }
    const std::vector<LLVector4a>& positions() const { return mPositions; }
    const std::vector<LLVector2>& uv() const { return mUv; }
    const std::vector<LLVector4a>& normals() const { return mNormals; }
    const std::vector<LLVector4a>& tangents() const { return mTangents; }
    const std::vector<U16>& indices() const { return mIndices; }

private:
    friend class Stage;
    Surface()=default;
    ForMeWorldRoadProjection::Packet mBinding; // geometry arrays released after conversion
    std::vector<LLVector4a> mPositions;
    std::vector<LLVector2> mUv;
    std::vector<LLVector4a> mNormals,mTangents;
    std::vector<U16> mIndices;
};

class Stage final
{
public:
    Stage(const Stage&)=delete;
    Stage& operator=(const Stage&)=delete;
    Stage(Stage&& other) noexcept;
    Stage& operator=(Stage&&)=delete;

    // Explicit ribbon-only source path. Never a fallback for failed corridor.
    static std::optional<Stage> buildRibbon(const Strip& ribbon,const Snapshot& frame,
        std::size_t first_section,std::size_t section_count);
    // Strict all-or-nothing three-surface source path; order is ribbon, left,
    // right. Declared digest text is metadata only, not package trust.
    static std::optional<Stage> buildCorridor(const Strip& ribbon,const Shoulders& shoulders,
        std::string_view expected_strip_sha256,const Snapshot& frame,
        std::size_t first_section,std::size_t section_count);

    // Opt-in source normals and transverse authored tangent; no Mikk or GL.
    // The existing builders preserve their geometry-only outputs.
    static std::optional<Stage> buildAttributedRibbon(const Strip& ribbon,const Snapshot& frame,
        std::size_t first_section,std::size_t section_count);
    static std::optional<Stage> buildAttributedCorridor(const Strip& ribbon,const Shoulders& shoulders,
        std::string_view expected_strip_sha256,const Snapshot& frame,
        std::size_t first_section,std::size_t section_count);

    // Opt-in source mask belongs only to Ribbon; no extra coplanar geometry.
    static std::optional<Stage> buildPaintedRibbon(const Strip& ribbon,const ForMeWorldRoadPaint::Profile& paint,
        std::string_view expected_strip_sha256,const Snapshot& frame,
        std::size_t first_section,std::size_t section_count,std::size_t width,std::size_t height);
    static std::optional<Stage> buildPaintedCorridor(const Strip& ribbon,const Shoulders& shoulders,
        const ForMeWorldRoadPaint::Profile& paint,std::string_view expected_strip_sha256,const Snapshot& frame,
        std::size_t first_section,std::size_t section_count,std::size_t width,std::size_t height);

    const std::optional<ForMeWorldRoadPaint::Mask>& paintMask() const { return mPaint; }
    const std::vector<Surface>& surfaces() const { return mSurfaces; }
    bool matchesFrame(const Snapshot& frame) const;
    static constexpr bool runtimeReady() { return false; }
private:
    Stage()=default;
    // Internal validated project/projectShoulders outputs only.
    static std::optional<Stage> fromPackets(std::vector<ForMeWorldRoadProjection::Packet>&& packets,
        const Snapshot& frame,bool include_basis=false);
    std::vector<Surface> mSurfaces;
    std::optional<ForMeWorldRoadPaint::Mask> mPaint;
};
}
