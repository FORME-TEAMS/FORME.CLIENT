/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldlicensedfacadejson.h"

namespace ForMeWorldT0403Archive
{
namespace Fac=ForMeWorldLicensedFacade;
namespace Source=ForMeWorldLicensedFacadeSource;
namespace Json=ForMeWorldLicensedFacadeJson;
namespace City=ForMeWorldCityJson;
using Index=ForMeWorldPackageIndex::Index;
using Fac::Snapshot;
constexpr std::size_t ARCHIVE_BYTES=42442458;
constexpr std::string_view ARCHIVE_SHA="b3c34f1ae33179c8872ef2636a16d66422e2ee374096bc92bd486d599eb14e02";
constexpr std::string_view MANIFEST_SHA="b3b6dd9840b77664ef5a3252c01c2804651c550b198661462841c3d29624d4f8";
constexpr std::string_view SPATIAL_SHA="6e0f6206d6e47be30bde81720e4ed87ede14f0c8d2bfc51ce38e86ab5cab8ef5";
constexpr std::string_view MANIFEST="world/world.manifest.json",SPATIAL="world/spatial-index.json";
constexpr std::string_view MASS="build/source/T0403/mass.json",DETAILS="build/source/T0403/details.json";
class Owner;
// Exact facade source plus verified parent/binding values. A later codec may
// take the bundle (rvalue accessor); parent owners remain valid. No frame or
// filesystem references retained. No package install or runtime activation.
class Prepared final
{
public:
    Prepared(const Prepared&)=delete;
    Prepared& operator=(const Prepared&)=delete;
    Prepared(Prepared&&) noexcept=default;
    Prepared& operator=(Prepared&&)=delete;
    const Source::Bundle& source() const & {return mSource;}
    const Source::Bundle& source() const &&=delete;
    const City::MassDocument& mass() const & {return mMass;}
    const City::MassDocument& mass() const &&=delete;
    const City::DetailsDocument& details() const & {return mDetails;}
    const City::DetailsDocument& details() const &&=delete;
    const Json::BindingDocument& binding() const & {return mBinding;}
    const Json::BindingDocument& binding() const &&=delete;
    Source::Bundle takeSource() && {return std::move(mSource);}
    static constexpr bool runtimeReady() {return false;}
private:
    friend class Owner;
    Prepared(Source::Bundle&& source,City::MassDocument&& mass,City::DetailsDocument&& details,Json::BindingDocument&& binding)
    :mSource(std::move(source)),mMass(std::move(mass)),mDetails(std::move(details)),mBinding(std::move(binding)){}
    Source::Bundle mSource;
    City::MassDocument mMass;
    City::DetailsDocument mDetails;
    Json::BindingDocument mBinding;
};
// One fixed archive revision only. Source bytes stable during decode, copied
// and SHA-verified before any deflate. Only 15 required members decoded. No
// ZIP directory parser, arbitrary member names, IO, or install/trust claim.
class Owner final
{
public:
    Owner(const Owner&)=delete;
    Owner& operator=(const Owner&)=delete;
    Owner(Owner&&) noexcept=default;
    Owner& operator=(Owner&&)=delete;
    static std::optional<Owner> decode(std::span<const std::byte> archive);
    const Index* index() const & {return mStorage?&mStorage->index:nullptr;}
    const Index* index() const &&=delete;
    // Current frame must belong to this package identity; exact parent decode,
    // projection and verified binding admission precede consuming source.
    std::optional<Prepared> prepare(const Snapshot& frame);
    static constexpr bool runtimeReady() {return false;}
private:
    struct Storage
    {
        Index index;
        Source::Bundle source;
        std::string mass,details;
    };
    explicit Owner(std::unique_ptr<Storage> storage):mStorage(std::move(storage)){}
    std::unique_ptr<Storage> mStorage;
};
namespace Detail
{
// In existing strict JSON TU; validates selected manifest-declared SHA links
// and metadata/index only. Archive source owner verifies actual bytes.
std::optional<Index> decodeIndex(std::string_view manifest,std::string_view spatial,
    std::span<const Source::Integrity::DeclaredFile> selected);
}
}
