/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldasphaltmips.h"
#include "formeworldpedestrianpavement.h"

namespace ForMeWorldPavementMips
{
namespace Common=ForMeWorldAsphaltMips;
namespace Pavement=ForMeWorldPedestrianPavement;
using Common::Input;
using Common::Chain;
using Common::Level;
using Common::SIDE;
using Common::PIXELS;
using Common::LEVEL_COUNT;
using Common::MAX_OUTPUT_BYTES;
using Common::MAX_WORKING_SAMPLES;
constexpr std::string_view BASE_PNG_SHA="5900a8081625c9abdea15ffc880c6c4da0c6f597a0bf3bb022d9d8c1c1760d2e";
constexpr std::string_view NORMAL_PNG_SHA="3818f0eeb2221c77cff6ee1323932e8d4ab20e1b5d66193c697cd0d7237bf3da";
constexpr std::string_view ROUGHNESS_PNG_SHA="bd311325b28d86395d77e3416f24a89ea529078311943c3a11758df73a74b51b";
// Exact approved declared labels and already decoded tightly packed RGB/RGB/L
// rows. Levels retain original row order and bytes at level zero. No image IO,
// encoded-byte verification, package trust, material activation or GL.
inline std::optional<Chain> build(const Input& input,std::string_view expected_manifest_digest)
{
    if (input.material_id!=Pavement::MATERIAL_ID || expected_manifest_digest!=Pavement::MANIFEST_SHA ||
        input.manifest_sha256!=expected_manifest_digest || input.base_png_sha256!=BASE_PNG_SHA ||
        input.normal_png_sha256!=NORMAL_PNG_SHA || input.roughness_png_sha256!=ROUGHNESS_PNG_SHA) return std::nullopt;
    return Common::Detail::buildPixels(input);
}
// Association of existing typed metadata and image shape only. The existing
// promenade geometry/UV/fallback, source identity and frame remain unchanged.
inline bool matchesMaterial(const Chain& chain,const Pavement::Packet& pavement)
{
    return chain.material_id==Pavement::MATERIAL_ID && pavement.material_id==chain.material_id &&
        pavement.material_manifest_path==Pavement::MANIFEST_PATH && chain.manifest_sha256==Pavement::MANIFEST_SHA &&
        pavement.source_material_manifest_sha256==chain.manifest_sha256 && pavement.source_promenade_sha256==Pavement::PROMENADE_SHA &&
        pavement.texture_repeat_m==Pavement::Pair{Pavement::REPEAT,Pavement::REPEAT} && pavement.uv_anchor_xy_m==Pavement::ANCHOR &&
        chain.base_png_sha256==BASE_PNG_SHA && chain.normal_png_sha256==NORMAL_PNG_SHA && chain.roughness_png_sha256==ROUGHNESS_PNG_SHA &&
        Common::Detail::chainShape(chain);
}
inline bool matchesFrame(const Chain& chain,const Pavement::Packet& pavement,const Pavement::Snapshot& frame)
{
    return matchesMaterial(chain,pavement) && Pavement::matchesFrame(pavement,frame);
}
}
