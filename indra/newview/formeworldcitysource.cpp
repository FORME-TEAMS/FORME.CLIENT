/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldcitynative.h"
#include "formeworldcityjson.h"

namespace ForMeWorldCityNative
{
namespace
{
bool sourceInput(const SuppliedSource& source,std::size_t limit)
{
    return !source.bytes.empty() && source.bytes.size()<=limit && Mass::Detail::digest(source.sha256);
}
}
std::optional<Stage> Stage::buildSource(const SuppliedSource& mass_input,const SuppliedSource& details_input,
    const SuppliedSource& materials_input,const Snapshot& frame)
{
    using namespace ForMeWorldCityJson;
    // Each cap is checked before addition; sum cannot overflow. No source
    // parse or native allocation for an impossible budget or unselected tile.
    if (!sourceInput(mass_input,MAX_MASS_BYTES) || !sourceInput(details_input,MAX_DETAILS_BYTES) ||
        !sourceInput(materials_input,MAX_MATERIAL_BYTES) ||
        mass_input.bytes.size()+details_input.bytes.size()+materials_input.bytes.size()>MAX_SOURCE_BYTES) return std::nullopt;
    const auto selected=ForMeWorldTerrainProjection::selectedTile(frame,Mass::TILE);
    if (!selected || selected->bounds!=Mass::BOUNDS || frame.identity.world_id!=Mass::WORLD) return std::nullopt;
    const auto mass=decodeMass(mass_input.bytes,mass_input.sha256);
    if (!mass || mass->verifiedSourceSha256()!=mass_input.sha256) return std::nullopt;
    const auto details=decodeDetails(details_input.bytes,*mass,details_input.sha256,frame);
    if (!details || details->verifiedSourceSha256()!=details_input.sha256) return std::nullopt;
    const auto materials=decodeMaterials(materials_input.bytes,*mass,*details,materials_input.sha256,frame);
    if (!materials || materials->verifiedSourceSha256()!=materials_input.sha256) return std::nullopt;
    auto stage=build(mass->view(),details->view(),materials->view(),*mass->verifiedSourceSha256(),*details->verifiedSourceSha256(),frame);
    if (!stage || !stage->matchesFrame(frame)) return std::nullopt;
    stage->mSourcePins.emplace(SourcePins{std::string(*mass->verifiedSourceSha256()),
        std::string(*details->verifiedSourceSha256()),std::string(*materials->verifiedSourceSha256())});
    return stage;
}
}
