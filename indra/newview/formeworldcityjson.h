/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldcitymaterials.h"
#include <memory>
#include <set>

namespace ForMeWorldCityJson
{
namespace Mass=ForMeWorldCityProjection;
namespace Details=ForMeWorldCityDetails;
namespace Materials=ForMeWorldCityMaterials;
using Mass::Snapshot;
constexpr std::size_t MAX_MASS_BYTES=2u*1024u*1024u,MAX_DETAILS_BYTES=2u*1024u*1024u;
constexpr std::size_t MAX_MATERIAL_BYTES=2u*1024u*1024u;
// Borrowed views refer only to heap-owned decoded storage, never input bytes or
// DOM; do not retain across owner move/destruction. A moved-from owner is empty.
class MassDocument final
{
public:
    MassDocument(const MassDocument&)=delete;
    MassDocument& operator=(const MassDocument&)=delete;
    MassDocument(MassDocument&&) noexcept=default;
    MassDocument& operator=(MassDocument&&)=delete;
    Mass::City view() const &
    {
        if (!mStorage) return {};
        auto value=mStorage->metadata;value.buildings=mStorage->buildings;return value;
    }
    Mass::City view() const &&=delete;
    std::optional<std::string_view> verifiedSourceSha256() const &
    {
        if (!mStorage) return std::nullopt;
        return mStorage->verified_sha;
    }
    std::optional<std::string_view> verifiedSourceSha256() const &&=delete;
    static constexpr bool runtimeReady() { return false; }
private:
    struct Storage
    {
        std::set<std::string> strings;
        Mass::City metadata{};
        std::vector<Mass::Building> buildings;
        std::string verified_sha;
        std::string_view own(std::string value) { return *strings.insert(std::move(value)).first; }
    };
    MassDocument() : mStorage(std::make_unique<Storage>()) {}
    friend std::optional<MassDocument> decodeMass(std::string_view,std::string_view);
    std::unique_ptr<Storage> mStorage;
};
class DetailsDocument final
{
public:
    DetailsDocument(const DetailsDocument&)=delete;
    DetailsDocument& operator=(const DetailsDocument&)=delete;
    DetailsDocument(DetailsDocument&&) noexcept=default;
    DetailsDocument& operator=(DetailsDocument&&)=delete;
    Details::Source view() const &
    {
        if (!mStorage) return {};
        auto value=mStorage->metadata;value.buildings=mStorage->groups;return value;
    }
    Details::Source view() const &&=delete;
    std::optional<std::string_view> verifiedSourceSha256() const &
    {
        if (!mStorage) return std::nullopt;
        return mStorage->verified_sha;
    }
    std::optional<std::string_view> verifiedSourceSha256() const &&=delete;
    static constexpr bool runtimeReady() { return false; }
private:
    struct Storage
    {
        std::set<std::string> strings;
        Details::Source metadata{};
        std::vector<std::vector<Details::Component>> components;
        std::vector<Details::Group> groups;
        std::string verified_sha;
        std::string_view own(std::string value) { return *strings.insert(std::move(value)).first; }
    };
    DetailsDocument() : mStorage(std::make_unique<Storage>()) {}
    friend std::optional<DetailsDocument> decodeDetails(std::string_view,const MassDocument&,std::string_view,const Snapshot&);
    std::unique_ptr<Storage> mStorage;
};
// Required exact SHA pins refer to supplied JSON bytes only, not package trust.
std::optional<MassDocument> decodeMass(std::string_view text,std::string_view expected_sha256);
// Parent must be a byte-matched mass owner; the details-declared digest must
// match. Admit via existing typed detail projection with explicitly supplied
// current frame. No frame binding retained: reproject for every future frame.
std::optional<DetailsDocument> decodeDetails(std::string_view text,const MassDocument& mass,
    std::string_view expected_sha256,const Snapshot& frame);

class MaterialsDocument final
{
public:
    MaterialsDocument(const MaterialsDocument&)=delete;
    MaterialsDocument& operator=(const MaterialsDocument&)=delete;
    MaterialsDocument(MaterialsDocument&&) noexcept=default;
    MaterialsDocument& operator=(MaterialsDocument&&)=delete;
    Materials::Source view() const &
    {
        if (!mStorage) return {};
        auto value=mStorage->metadata;value.materials=mStorage->palette;value.solids=mStorage->solids;return value;
    }
    Materials::Source view() const &&=delete;
    std::optional<std::string_view> verifiedSourceSha256() const &
    {
        if (!mStorage) return std::nullopt;
        return mStorage->verified_sha;
    }
    std::optional<std::string_view> verifiedSourceSha256() const &&=delete;
    static constexpr bool runtimeReady() { return false; }
private:
    struct Storage
    {
        std::set<std::string> strings;
        Materials::Source metadata{};
        std::vector<Materials::Material> palette;
        std::vector<Materials::Solid> solids;
        std::string verified_sha;
        std::string_view own(std::string value) { return *strings.insert(std::move(value)).first; }
    };
    MaterialsDocument() : mStorage(std::make_unique<Storage>()) {}
    friend std::optional<MaterialsDocument> decodeMaterials(std::string_view,const MassDocument&,const DetailsDocument&,
        std::string_view,const Snapshot&);
    std::unique_ptr<Storage> mStorage;
};
// Both parent owners must have matched exact caller SHA pins. Material metadata
// must link those exact bytes; admission uses existing typed source projection
// for the supplied current frame. No parent/DOM/input/frame views retained.
std::optional<MaterialsDocument> decodeMaterials(std::string_view text,const MassDocument& mass,const DetailsDocument& details,
    std::string_view expected_sha256,const Snapshot& frame);
}
