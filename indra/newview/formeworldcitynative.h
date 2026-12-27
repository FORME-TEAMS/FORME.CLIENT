/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "linden_common.h"
#include "llmath.h"
#include "llsimdmath.h"
#include "v2math.h"
#include "formeworldcitymesh.h"

namespace ForMeWorldCityNative
{
namespace Mesh=ForMeWorldCityMesh;
namespace Mass=ForMeWorldCityProjection;
namespace Details=ForMeWorldCityDetails;
namespace Materials=ForMeWorldCityMaterials;
using Mass::Snapshot;
// Native CPU material batches, not LLVertexBuffer, drawable or GL resources.
struct Batch
{
    std::uint8_t material_index=0;
    std::vector<LLVector4a> positions,normals,tangents;
    std::vector<LLVector2> uv_m;
    std::vector<U16> indices;
    std::vector<Mesh::FaceRange> faces;
};
struct Group
{
    std::string parent_instance_id;
    LLVector4a minimum,maximum;
    std::vector<Mesh::SolidIdentity> solids;
    std::vector<Batch> batches;
};
class Stage final
{
public:
    Stage(const Stage&)=delete;
    Stage& operator=(const Stage&)=delete;
    Stage(Stage&& other) noexcept;
    Stage& operator=(Stage&&)=delete;
    // Only the original typed source inputs; no external packet admission.
    static std::optional<Stage> build(const Mass::City& mass,const Details::Source& details,const Materials::Source& materials,
        std::string_view expected_mass_digest,std::string_view expected_details_digest,const Snapshot& frame);
    bool matchesFrame(const Snapshot& frame) const;
    const std::vector<Group>& groups() const & { return mGroups; }
    const std::vector<Group>& groups() const &&=delete;
    const std::array<Materials::MaterialPacket,Materials::MATERIAL_COUNT>& materials() const & { return mMaterials; }
    const std::array<Materials::MaterialPacket,Materials::MATERIAL_COUNT>& materials() const &&=delete;
    static constexpr bool runtimeReady() { return false; }
private:
    Stage()=default;
    Mass::Packet mFrameBinding;
    std::array<Materials::MaterialPacket,Materials::MATERIAL_COUNT> mMaterials{};
    std::vector<Group> mGroups;
};
}
