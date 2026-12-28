/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldlicensedlampnative.h"
#include "formeworldlicensedfacade.h"

namespace ForMeWorldLicensedFacadeNative
{
namespace Fac=ForMeWorldLicensedFacade;
namespace Mass=ForMeWorldCityProjection;
namespace Details=ForMeWorldCityDetails;
using Fac::Snapshot;
using Mesh=ForMeWorldLicensedLampNative::Mesh; // same reusable local ENU representation
struct Instance
{
    std::string id,parent_instance_id;
    std::size_t module_index,row,column;
    Fac::GlobalPosition global_origin;
    LLVector4a render_origin; // translation only; do not bake into local mesh
    Fac::Box global_bounds,render_bounds;
    std::vector<std::string> projected_fallback_ids;
};
// Declared approved pins inherited from validated typed source, not byte proof.
struct SourcePins
{
    std::string asset_id,manifest_sha256,gltf_sha256,buffer_sha256,mass_sha256,details_sha256,promenade_sha256,street_sha256;
};
class Stage final
{
public:
    Stage(const Stage&)=delete;
    Stage& operator=(const Stage&)=delete;
    Stage(Stage&& other) noexcept;
    Stage& operator=(Stage&&)=delete;
    static std::optional<Stage> build(const Fac::Geometry& asset,const Mass::City& mass,const Details::Source& details,
        const Fac::Binding& source,const Fac::ExpectedPins& pins,const Snapshot& frame);
    bool matchesFrame(const Snapshot& frame) const;
    const SourcePins& sourcePins() const & { return mPins; }
    const SourcePins& sourcePins() const &&=delete;
    const std::array<Mesh,Fac::PRIMITIVES>& meshes() const & { return mMeshes; }
    const std::array<Mesh,Fac::PRIMITIVES>& meshes() const &&=delete;
    const std::vector<Instance>& instances() const & { return mInstances; }
    const std::vector<Instance>& instances() const &&=delete;
    const std::vector<Fac::SectionMeta>& sections() const & { return mSections; }
    const std::vector<Fac::SectionMeta>& sections() const &&=delete;
    static constexpr bool runtimeReady() { return false; }
private:
    Stage()=default;
    Mass::Packet mFrameBinding;
    SourcePins mPins;
    std::array<Mesh,Fac::PRIMITIVES> mMeshes{};
    std::vector<Instance> mInstances;
    std::vector<Fac::SectionMeta> mSections;
};
}
