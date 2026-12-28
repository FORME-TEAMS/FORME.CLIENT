/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldpbrnativeimage.h"
#include "formeworldlicensedfacademips.h"

namespace ForMeWorldLicensedFacadeMaterialNative
{
namespace Source=ForMeWorldLicensedFacadeMaterial;
namespace Mips=ForMeWorldLicensedFacadeMips;
namespace Mass=ForMeWorldCityProjection;
using Source::Snapshot;
// CPU row/channel semantics only. In particular two-component data is RG
// rough/metal, NOT an assertion that the native GL format is RG rather than LA.
enum class Map : std::size_t {ObjectsBaseSrgb,GlassBaseSrgbStraightAlpha,PlasterBaseSrgb,ObjectsNormalGL,PlasterNormalGL,ObjectsRoughMetalRG,PlasterRoughMetalRG};
constexpr std::array<S8,7> COMPONENTS{3,4,3,3,3,2,2};
struct SourcePins
{
    std::string manifest_sha256;
    std::array<std::string,7> source_paths,encoded_source_sha256;
};
class Stage final
{
public:
    Stage(const Stage&)=delete;
    Stage& operator=(const Stage&)=delete;
    Stage(Stage&& other) noexcept;
    Stage& operator=(Stage&&)=delete;
    static constexpr bool runtimeReady() {return false;}
    static constexpr std::size_t MAX_NATIVE_BYTES=Mips::MAX_OUTPUT_BYTES;
    static constexpr std::size_t MAX_TRANSFER_IMAGE_BYTES=2*MAX_NATIVE_BYTES; // logical image bytes, not allocator/RSS bound
    static std::optional<Stage> build(Mips::Stage&& source,const Snapshot& frame);
    bool matchesFrame(const Snapshot& frame) const;
    const SourcePins& sourcePins() const & {return mPins;}
    const SourcePins& sourcePins() const &&=delete;
    const std::string& bay() const & {return mBay;}
    const std::string& bay() const &&=delete;
    const std::string& parent() const & {return mParent;}
    const std::string& parent() const &&=delete;
    const std::vector<std::string>& fallbacks() const & {return mFallbacks;}
    const std::vector<std::string>& fallbacks() const &&=delete;
    const std::array<Source::Material,3>& materials() const {return Source::MATERIALS;}
    std::size_t levels() const {return mLevels.size();}
    // Borrowed, read-only view. No native scaling/compositing/upload is invoked.
    const LLImageRaw* image(Map map,std::size_t level) const &;
    const LLImageRaw* image(Map,std::size_t) const &&=delete;
private:
    Stage()=default;
    Mass::Packet mFrame;
    SourcePins mPins;
    std::string mBay,mParent;
    std::vector<std::string> mFallbacks;
    std::vector<std::array<LLPointer<LLImageRaw>,7>> mLevels;
};
}
