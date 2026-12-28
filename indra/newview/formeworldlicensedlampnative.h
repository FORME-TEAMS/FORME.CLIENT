/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "linden_common.h"
#include "llmath.h"
#include "llsimdmath.h"
#include "v2math.h"
#include "formeworldlicensedlamp.h"

namespace ForMeWorldLicensedLampNative
{
namespace Lamp=ForMeWorldLicensedLamp;
namespace Mass=ForMeWorldCityProjection;
using Lamp::Snapshot;
// Native CPU arrays in model-local ENU, NOT world/translated vertices or GL.
struct Mesh
{
    std::size_t material_index=0;
    Lamp::AlphaMode alpha=Lamp::AlphaMode::Opaque;
    bool double_sided=false;
    std::vector<LLVector4a> local_positions,local_normals;
    std::vector<LLVector2> uv;
    std::vector<U16> indices;
};
struct Instance
{
    std::string id,source_piece_id;
    Lamp::GlobalPosition global_origin;
    LLVector4a render_origin; // translation only; do not bake into local mesh
    int quarter_turns_ccw;
    Lamp::Rect global_bounds,render_bounds;
};
// Exact approved source digest labels from typed admission, not byte proof.
struct SourcePins
{
    std::string asset_id,manifest_sha256,gltf_sha256,buffer_sha256,street_sha256;
};
class Stage final
{
public:
    Stage(const Stage&)=delete;
    Stage& operator=(const Stage&)=delete;
    Stage(Stage&& other) noexcept;
    Stage& operator=(Stage&&)=delete;
    static std::optional<Stage> build(const Lamp::Geometry& asset,const Lamp::StreetParent& parent,const Lamp::Binding& source,
        std::string_view expected_manifest_digest,std::string_view expected_street_digest,const Snapshot& frame);
    bool matchesFrame(const Snapshot& frame) const;
    const SourcePins& sourcePins() const & { return mPins; }
    const SourcePins& sourcePins() const &&=delete;
    const std::array<Mesh,Lamp::PRIMITIVES>& meshes() const & { return mMeshes; }
    const std::array<Mesh,Lamp::PRIMITIVES>& meshes() const &&=delete;
    const std::vector<Instance>& instances() const & { return mInstances; }
    const std::vector<Instance>& instances() const &&=delete;
    const std::vector<Lamp::Fallback>& fallbacks() const & { return mFallbacks; }
    const std::vector<Lamp::Fallback>& fallbacks() const &&=delete;
    static constexpr bool runtimeReady() { return false; }
private:
    Stage()=default;
    Mass::Packet mFrameBinding;
    SourcePins mPins;
    std::array<Mesh,Lamp::PRIMITIVES> mMeshes{};
    std::vector<Instance> mInstances;
    std::vector<Lamp::Fallback> mFallbacks;
};
}
