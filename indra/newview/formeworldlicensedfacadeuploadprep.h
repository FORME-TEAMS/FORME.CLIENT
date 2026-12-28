/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldlicensedfacadedraw.h"

namespace ForMeWorldLicensedFacadeUploadPrep
{
namespace Draw=ForMeWorldLicensedFacadeDraw;
namespace Source=ForMeWorldLicensedFacadeMaterial;
using Draw::Snapshot;
// CPU rows and semantics, not an actual GL internal/primary format or upload.
enum class Channel {BaseSrgb,NormalLinear,NeutralRoughMetalRGB};
enum class Encoding {SrgbRGB,SrgbRGBWithStraightLinearAlpha,LinearNormalRGB,LinearNeutralRoughMetalRGB};
struct Corners
{
    // Model-local triangle-corner input for future MikkTSpace callback.
    // Repeated source indices remain explicit; do not weld, bake, or infer tangents.
    std::vector<LLVector4a> positions,normals;
    std::vector<LLVector2> uv;
    std::vector<U16> source_indices,local_indices;
};
constexpr std::size_t CORNERS=13869;
constexpr std::size_t CORNER_BYTES=CORNERS*(2*sizeof(LLVector4a)+sizeof(LLVector2)+2*sizeof(U16));
constexpr std::size_t REPACKED_IMAGE_BYTES=6*5592405;
constexpr std::size_t TOTAL_IMAGE_BYTES=Draw::Stage::MAX_NATIVE_IMAGE_BYTES+REPACKED_IMAGE_BYTES; // logical bytes, not RSS/allocator peak
class Stage final
{
public:
    Stage(const Stage&)=delete;
    Stage& operator=(const Stage&)=delete;
    Stage(Stage&& other) noexcept;
    Stage& operator=(Stage&&)=delete;
    static constexpr bool runtimeReady() {return false;}
    static constexpr bool tangentReady() {return false;}
    static std::optional<Stage> build(Draw::Stage&& source,const Snapshot& frame);
    bool matchesFrame(const Snapshot& frame) const;
    std::span<const Draw::Draw> draws() const & {return mDraw?mDraw->draws():std::span<const Draw::Draw>{};}
    std::span<const Draw::Draw> draws() const &&=delete;
    const Draw::Geo::Instance* instance() const & {return mDraw?mDraw->instance():nullptr;}
    const Draw::Geo::Instance* instance() const &&=delete;
    const Corners* corners(std::size_t draw) const & {return mDraw && draw<mCorners.size()?&mCorners[draw]:nullptr;}
    const Corners* corners(std::size_t) const &&=delete;
    const Source::Material* material(std::size_t draw) const & {return mDraw?mDraw->material(draw):nullptr;}
    const Source::Material* material(std::size_t) const &&=delete;
    const Draw::Geo::SourcePins* geometryPins() const & {return mDraw?mDraw->geometryPins():nullptr;}
    const Draw::Geo::SourcePins* geometryPins() const &&=delete;
    const Draw::Tex::SourcePins* materialPins() const & {return mDraw?mDraw->materialPins():nullptr;}
    const Draw::Tex::SourcePins* materialPins() const &&=delete;
    std::optional<Encoding> encoding(std::size_t draw,Channel channel) const;
    const LLImageRaw* image(std::size_t draw,Channel channel,std::size_t level) const &;
    const LLImageRaw* image(std::size_t,Channel,std::size_t) const &&=delete;
private:
    Stage()=default;
    std::optional<Draw::Stage> mDraw;
    std::array<Corners,Draw::Stage::DRAW_COUNT> mCorners;
    std::array<std::array<LLPointer<LLImageRaw>,Draw::Stage::MipsLevels()>,2> mRoughRGB;
};
}
