/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldlicensedfacadesource.h"
#include "formeworldlicensedfacadejson.h"

namespace ForMeWorldLicensedFacadeTextureDecode
{
namespace Source=ForMeWorldLicensedFacadeSource;
namespace Material=ForMeWorldLicensedFacadeMaterial;
namespace Fac=ForMeWorldLicensedFacade;
namespace Mass=ForMeWorldCityProjection;
namespace Details=ForMeWorldCityDetails;
using Fac::Snapshot;
// Exact encoded bundle only. Native JPEG/PNG bottom-up rows are reversed
// once to the existing glTF source's top-down byte convention. No arbitrary
// image input, file IO, codec substitution, texture activation, GL or trust.
class Owner final
{
public:
    Owner(const Owner&)=delete;
    Owner& operator=(const Owner&)=delete;
    Owner(Owner&&) noexcept=default;
    Owner& operator=(Owner&&)=delete;
    static constexpr bool runtimeReady() {return false;}
    static constexpr std::size_t DECODED_BYTES=Material::INPUT_BYTES;
    static bool supported() noexcept; // explicit ARM64 native codec error-path gate
    static std::optional<Owner> decode(Source::Bundle&& source);
    bool decoded() const;
    const Source::Bundle* source() const & {return mSource && mSource->verified()?&*mSource:nullptr;}
    const Source::Bundle* source() const &&=delete;
    std::optional<Material::Input> input() const &;
    std::optional<Material::Input> input() const &&=delete;
    // Existing typed binding is independently admitted by the material stage;
    // no correspondence to our raw byte-matched binding JSON is claimed.
    // Only successful construction releases decoded rows; encoded source is retained.
    std::optional<Material::Stage> consumeRowsToMaterial(const Mass::City& mass,const Details::Source& details,
        const Fac::Binding& binding,const Fac::ExpectedPins& pins,const Snapshot& frame);
    std::optional<Material::Stage> consumeVerifiedRowsToMaterial(const ForMeWorldCityJson::MassDocument& mass,
        const ForMeWorldCityJson::DetailsDocument& details,const Snapshot& frame);
private:
    Owner()=default;
    std::optional<Source::Bundle> mSource;
    std::array<std::vector<std::uint8_t>,7> mRows;
};
}
