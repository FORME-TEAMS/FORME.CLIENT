/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldcityjson.h"
#include "formeworldlicensedfacadesource.h"

namespace ForMeWorldLicensedFacadeJson
{
namespace Fac=ForMeWorldLicensedFacade;
namespace Source=ForMeWorldLicensedFacadeSource;
namespace City=ForMeWorldCityJson;
inline constexpr Fac::ExpectedPins PINS{Fac::MANIFEST_SHA,Fac::MASS_SHA,Fac::DETAILS_SHA,Fac::PROMENADE_SHA,Fac::STREET_SHA};
// Parsed exact known source, owns all strings and ID spans; no DOM, parent,
// bundle or frame references retained. Revalidate when projecting another frame.
class BindingDocument final
{
public:
    BindingDocument(const BindingDocument&)=delete;
    BindingDocument& operator=(const BindingDocument&)=delete;
    BindingDocument(BindingDocument&&) noexcept=default;
    BindingDocument& operator=(BindingDocument&&)=delete;
    Fac::Binding view() const &
    {
        if (!mStorage) return {};
        auto value=mStorage->metadata;value.sections=mStorage->sections;value.bays=mStorage->bays;return value;
    }
    Fac::Binding view() const &&=delete;
    std::optional<std::string_view> verifiedSourceSha256() const &
    {if (!mStorage) return std::nullopt;return Source::BINDING_SHA;}
    std::optional<std::string_view> verifiedSourceSha256() const &&=delete;
    static constexpr bool runtimeReady() {return false;}
private:
    struct Storage
    {
        std::set<std::string> strings;
        Fac::Binding metadata{};
        std::array<Fac::Section,Fac::SECTIONS> sections{};
        std::array<Fac::Bay,Fac::BAYS> bays{};
        std::array<std::vector<std::string_view>,Fac::SECTIONS> section_bays,section_fallbacks;
        std::array<std::vector<std::string_view>,Fac::BAYS> bay_fallbacks;
        std::string_view own(std::string value) {return *strings.insert(std::move(value)).first;}
    };
    BindingDocument() :mStorage(std::make_unique<Storage>()) {}
    friend std::optional<BindingDocument> decode(const Source::Bundle&,const City::MassDocument&,const City::DetailsDocument&,const Fac::Snapshot&);
    std::unique_ptr<Storage> mStorage;
};
// Only exact known bundle bytes plus byte-verified parent mass/details.
// Promenade/street/terrain/inventory digests remain declared links, not proof
// of those files or runtime package admission.
std::optional<BindingDocument> decode(const Source::Bundle& source,const City::MassDocument& mass,
    const City::DetailsDocument& details,const Fac::Snapshot& frame);
}
