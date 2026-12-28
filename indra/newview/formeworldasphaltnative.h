/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "linden_common.h"
#include "llimage.h"
#include "formeworldasphaltmips.h"

namespace ForMeWorldAsphaltNative
{
namespace Mips=ForMeWorldAsphaltMips;
namespace Asphalt=ForMeWorldRoadAsphalt;
namespace Road=ForMeWorldRoadProjection;
using Asphalt::Snapshot;
// Inert CPU byte semantics only; no native GL format or sampler claim.
enum class Map { BaseSrgb,NormalGl,RoughnessLinear };
struct SourcePins
{
    std::string material_id,manifest_sha256,road_sha256,base_png_sha256,normal_png_sha256,roughness_png_sha256;
};
class Stage final
{
public:
    Stage(const Stage&)=delete;
    Stage& operator=(const Stage&)=delete;
    Stage(Stage&& other) noexcept;
    Stage& operator=(Stage&&)=delete;
    static std::optional<Stage> build(const Mips::Input& input,const Asphalt::Packet& road,const Snapshot& frame);
    bool matchesFrame(const Snapshot& frame) const;
    bool matchesRoad(const Asphalt::Packet& road,const Snapshot& frame) const;
    const SourcePins& sourcePins() const & { return mPins; }
    const SourcePins& sourcePins() const &&=delete;
    std::size_t levels() const { return mLevels.size(); }
    std::size_t firstSection() const { return mBinding.first_section; }
    std::size_t sectionCount() const { return mBinding.section_count; }
    // Borrowed read-only view, valid while this Stage owns the image.
    const LLImageRaw* image(Map map,std::size_t level) const &;
    const LLImageRaw* image(Map,std::size_t) const &&=delete;
    static constexpr bool runtimeReady() { return false; }
    static constexpr std::size_t MAX_NATIVE_BYTES=Mips::MAX_OUTPUT_BYTES;
private:
    Stage()=default;
    struct Images
    {
        LLPointer<LLImageRaw> base,normal,roughness;
    };
    Road::Packet mBinding; // only frame and interval metadata; never copies geometry
    SourcePins mPins;
    std::vector<Images> mLevels;
};
}
