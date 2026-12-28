/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldpbrnativeimage.h"
#include "formeworldpavementmips.h"

namespace ForMeWorldPavementNative
{
namespace Mips=ForMeWorldPavementMips;
namespace Pavement=ForMeWorldPedestrianPavement;
namespace Mass=ForMeWorldCityProjection;
using Pavement::Snapshot;
// Inert CPU byte semantics only; no native GL format or sampler claim.
enum class Map { BaseSrgb,NormalGl,RoughnessLinear };
struct SourcePins
{
    std::string material_id,manifest_sha256,promenade_sha256,base_png_sha256,normal_png_sha256,roughness_png_sha256;
};
struct PieceIdentity
{
    std::string id;
    std::size_t vertex_count,triangle_count;
};
class Stage final
{
public:
    Stage(const Stage&)=delete;
    Stage& operator=(const Stage&)=delete;
    Stage(Stage&& other) noexcept;
    Stage& operator=(Stage&&)=delete;
    static std::optional<Stage> build(const Mips::Input& input,const Pavement::Packet& pavement,const Snapshot& frame);
    bool matchesFrame(const Snapshot& frame) const;
    bool matchesPavement(const Pavement::Packet& pavement,const Snapshot& frame) const;
    const SourcePins& sourcePins() const & { return mPins; }
    const SourcePins& sourcePins() const &&=delete;
    const std::vector<PieceIdentity>& pieces() const & { return mPieces; }
    const std::vector<PieceIdentity>& pieces() const &&=delete;
    std::size_t levels() const { return mLevels.size(); }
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
    Mass::Packet mFrameBinding; // frame identity only; no copied geometry
    SourcePins mPins;
    std::vector<PieceIdentity> mPieces;
    std::vector<Images> mLevels;
};
}
