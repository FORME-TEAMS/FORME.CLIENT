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
struct SuppliedSource { std::string_view bytes,sha256; };
struct SourcePins { std::string mass_sha256,details_sha256,materials_sha256; };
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
    // Explicit supplied-byte transaction; all three caller pins required.
    // These are exact byte comparisons, not package trust or activation.
    static constexpr std::size_t MAX_SOURCE_BYTES=6u*1024u*1024u;
    static std::optional<Stage> buildSource(const SuppliedSource& mass,const SuppliedSource& details,
        const SuppliedSource& materials,const Snapshot& frame);
    const std::optional<SourcePins>& sourcePins() const & { return mSourcePins; }
    const std::optional<SourcePins>& sourcePins() const &&=delete;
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
    std::optional<SourcePins> mSourcePins;
};
}
