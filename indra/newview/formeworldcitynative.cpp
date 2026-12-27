/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldcitynative.h"
#include <type_traits>
#include <utility>

namespace ForMeWorldCityNative
{
static_assert(sizeof(LLVector4a)==4*sizeof(float) && alignof(LLVector4a)>=16);
static_assert(sizeof(LLVector2)==2*sizeof(float));
static_assert(std::is_same_v<U16,std::uint16_t>);
Stage::Stage(Stage&& other) noexcept : mFrameBinding(std::move(other.mFrameBinding)),
    mMaterials(std::move(other.mMaterials)),mGroups(std::move(other.mGroups)),mSourcePins(std::move(other.mSourcePins))
{
    other.mGroups.clear();other.mSourcePins.reset();
}
bool Stage::matchesFrame(const Snapshot& frame) const
{
    return !mGroups.empty() && Mass::matchesFrame(mFrameBinding,frame);
}
std::optional<Stage> Stage::build(const Mass::City& mass,const Details::Source& details,const Materials::Source& materials,
    std::string_view expected_mass_digest,std::string_view expected_details_digest,const Snapshot& frame)
{
    auto source=Mesh::build(mass,details,materials,expected_mass_digest,expected_details_digest,frame);
    if (!source) return std::nullopt;
    Stage result;
    result.mFrameBinding=std::move(source->binding);
    result.mMaterials=std::move(source->materials);
    result.mGroups.reserve(source->groups.size());
    for (auto& group:source->groups)
    {
        Group native{std::move(group.parent_instance_id),
            LLVector4a(group.minimum[0],group.minimum[1],group.minimum[2],0.f),
            LLVector4a(group.maximum[0],group.maximum[1],group.maximum[2],0.f),std::move(group.solids),{}};
        native.batches.reserve(group.batches.size());
        for (auto& b:group.batches)
        {
            Batch dest;dest.material_index=b.material_index;
            const auto count=b.positions.size();
            dest.positions.reserve(count);dest.normals.reserve(count);dest.tangents.reserve(count);dest.uv_m.reserve(count);
            for (std::size_t i=0;i<count;++i)
            {
                const auto& p=b.positions[i];const auto& n=b.normals[i];const auto& t=b.tangents[i];const auto& uv=b.uv_m[i];
                // No texture index is assigned in position.w; tangent.w is handedness.
                dest.positions.emplace_back(p[0],p[1],p[2],0.f);
                dest.normals.emplace_back(n[0],n[1],n[2],0.f);
                dest.tangents.emplace_back(t[0],t[1],t[2],t[3]);
                dest.uv_m.emplace_back(uv[0],uv[1]);
            }
            dest.indices=std::move(b.indices);dest.faces=std::move(b.faces);
            native.batches.push_back(std::move(dest));
        }
        result.mGroups.push_back(std::move(native));
    }
    return std::optional<Stage>{std::move(result)};
}
}
