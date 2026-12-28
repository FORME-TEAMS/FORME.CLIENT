/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldlicensedlampnative.h"
#include "formeworldlicensedseating.h"

namespace ForMeWorldLicensedSeatingNative
{
namespace Seat=ForMeWorldLicensedSeating;
namespace Lamp=ForMeWorldLicensedLamp;
namespace Mass=ForMeWorldCityProjection;
using Seat::Snapshot;
using Mesh=ForMeWorldLicensedLampNative::Mesh;
using Instance=ForMeWorldLicensedLampNative::Instance;
struct PartMesh
{
    std::string name;
    Mesh primary;
    std::vector<LLVector2> uv_secondary; // original seat UV1, not substituted for UV0
};
// Declared approved pins inherited from validated typed source, not byte proof.
struct SourcePins
{
    std::string asset_id,manifest_sha256,gltf_sha256,buffer_sha256,street_sha256,lamp_binding_sha256;
};
class Stage final
{
public:
    Stage(const Stage&)=delete;
    Stage& operator=(const Stage&)=delete;
    Stage(Stage&& other) noexcept;
    Stage& operator=(Stage&&)=delete;
    static std::optional<Stage> build(const Seat::Geometry& asset,const Lamp::StreetParent& parent,const Lamp::Geometry& lamp_asset,
        const Lamp::Binding& lamp_source,const Seat::Binding& source,const Seat::ExpectedPins& pins,const Snapshot& frame);
    bool matchesFrame(const Snapshot& frame) const;
    const SourcePins& sourcePins() const & { return mPins; }
    const SourcePins& sourcePins() const &&=delete;
    const std::array<PartMesh,Seat::PARTS>& parts() const & { return mParts; }
    const std::array<PartMesh,Seat::PARTS>& parts() const &&=delete;
    const std::vector<Instance>& instances() const & { return mInstances; }
    const std::vector<Instance>& instances() const &&=delete;
    const std::vector<Lamp::Fallback>& fallbacks() const & { return mFallbacks; }
    const std::vector<Lamp::Fallback>& fallbacks() const &&=delete;
    static constexpr bool runtimeReady() { return false; }
private:
    Stage()=default;
    Mass::Packet mFrameBinding;
    SourcePins mPins;
    std::array<PartMesh,Seat::PARTS> mParts{};
    std::vector<Instance> mInstances;
    std::vector<Lamp::Fallback> mFallbacks;
};
}
