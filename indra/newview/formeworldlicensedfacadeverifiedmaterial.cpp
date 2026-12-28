/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldlicensedfacadetexturedecode.h"

namespace ForMeWorldLicensedFacadeTextureDecode
{
std::optional<Material::Stage> Owner::consumeVerifiedRowsToMaterial(const ForMeWorldCityJson::MassDocument& mass,
    const ForMeWorldCityJson::DetailsDocument& details,const Snapshot& frame)
{
    const auto* bundle=source();
    if (!decoded() || !bundle) return std::nullopt;
    namespace Binding=ForMeWorldLicensedFacadeJson;
    const auto document=Binding::decode(*bundle,mass,details,frame);
    if (!document || document->verifiedSourceSha256()!=Source::BINDING_SHA) return std::nullopt;
    return consumeRowsToMaterial(mass.view(),details.view(),document->view(),Binding::PINS,frame);
}
}
