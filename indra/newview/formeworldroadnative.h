/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "linden_common.h"
#include "llmath.h"
#include "llsimdmath.h"
#include "v2math.h"
#include "llimage.h"
#include "formeworldroadpaint.h"

namespace ForMeWorldRoadNative
{
using ForMeWorldRoadProjection::Strip;
using ForMeWorldRoadProjection::Shoulders;
using ForMeWorldRoadProjection::SurfaceKind;
using ForMeWorldFrame::Snapshot;
class Stage;
class SelectedStage;

// Explicit transient input; the caller owns these byte/digest views for the
// duration of buildSourcePaintMipCorridor only.
struct SuppliedSource
{
    std::string_view bytes,sha256;
};
// Owned provenance of exact caller byte comparisons only, not package trust.
struct SourcePins
{
    std::string ribbon_sha256,shoulders_sha256,paint_sha256;
};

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

// Native CPU image ownership only, no GL texture. Explicit RGBA byte storage
// avoids relying on the legacy two-component image/GL luminance-alpha mapping.
class PaintImages final
{
public:
    PaintImages(const PaintImages&)=delete;
    PaintImages& operator=(const PaintImages&)=delete;
    PaintImages(PaintImages&&)=default;
    PaintImages& operator=(PaintImages&&)=delete;
    const std::string& roadId() const { return mRoadId; }
    const std::string& sourceStripSha256() const { return mSourceStripSha256; }
    std::size_t levels() const { return mLevels.size(); }
    // Borrowed read-only view, valid while this Stage owns the image.
    const LLImageRaw* level(std::size_t index) const
    {
        return index<mLevels.size() ? mLevels[index].get() : nullptr;
    }
    static constexpr std::size_t MAX_RGBA_BYTES=2*ForMeWorldRoadPaint::MAX_MIP_RG_BYTES;
    static constexpr double periodMetres() { return ForMeWorldRoadPaint::PERIOD_M; }
    static constexpr bool runtimeReady() { return false; }
private:
    friend class Stage;
    PaintImages()=default;
    std::string mRoadId,mSourceStripSha256;
    std::vector<LLPointer<LLImageRaw>> mLevels;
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

    // Opt-in full analytic mips, converted to RGBA CPU images. These
    // builders own PaintImages exclusively; paintMask() remains empty.
    static std::optional<Stage> buildPaintMipRibbon(const Strip& ribbon,const ForMeWorldRoadPaint::Profile& paint,
        std::string_view expected_strip_sha256,const Snapshot& frame,
        std::size_t first_section,std::size_t section_count,std::size_t width,std::size_t height);
    static std::optional<Stage> buildPaintMipCorridor(const Strip& ribbon,const Shoulders& shoulders,
        const ForMeWorldRoadPaint::Profile& paint,std::string_view expected_strip_sha256,const Snapshot& frame,
        std::size_t first_section,std::size_t section_count,std::size_t width,std::size_t height);

    // Explicit supplied-byte transaction: all three SHA pins are required;
    // no partial ribbon/mask result, actual asset lookup or runtime activation.
    // Caller supplies the current snapshot; this cannot know a newer frame
    // exists. The returned stage must still pass matchesFrame before use.
    static constexpr std::size_t MAX_SOURCE_BYTES=8u*1024u*1024u;
    static std::optional<Stage> buildSourcePaintMipCorridor(const SuppliedSource& ribbon,
        const SuppliedSource& shoulders,const SuppliedSource& paint,const Snapshot& frame,
        std::size_t first_section,std::size_t section_count,std::size_t width,std::size_t height);
    const std::optional<SourcePins>& sourcePins() const & { return mSourcePins; }
    const std::optional<SourcePins>& sourcePins() const &&=delete;

    const std::optional<PaintImages>& paintImages() const { return mPaintImages; }
    const std::optional<ForMeWorldRoadPaint::Mask>& paintMask() const { return mPaint; }
    const std::vector<Surface>& surfaces() const { return mSurfaces; }
    bool matchesFrame(const Snapshot& frame) const;
    static constexpr bool runtimeReady() { return false; }
private:
    friend class SelectedStage;
    Stage()=default;
    // Internal validated project/projectShoulders outputs only.
    static std::optional<Stage> fromPackets(std::vector<ForMeWorldRoadProjection::Packet>&& packets,
        const Snapshot& frame,bool include_basis=false);
    static std::optional<PaintImages> fromMips(ForMeWorldRoadPaint::MipChain&& chain,
        std::string_view road_id,std::string_view expected_strip_sha256);
    std::vector<Surface> mSurfaces;
    std::optional<ForMeWorldRoadPaint::Mask> mPaint;
    std::optional<PaintImages> mPaintImages;
    std::optional<SourcePins> mSourcePins; // absent from all earlier typed builders
};
}
