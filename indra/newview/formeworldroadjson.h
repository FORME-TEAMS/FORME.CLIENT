/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldroadprojection.h"

namespace ForMeWorldRoadJson
{
constexpr std::size_t MAX_RIBBON_BYTES=4u*1024u*1024u;
inline constexpr std::string_view ROAD_ID="ROAD-COAST-01";
inline constexpr std::string_view CLASSIFICATION="draft-road-ribbon-source-geometry";
inline constexpr std::string_view COORDINATES="FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP";
inline constexpr std::string_view UV_CONVENTION="U 0 left / 1 right; V horizontal chainage metres";

// The admitted geometry owns its storage. A view borrows vectors from this
// owner; do not retain it across owner destruction or move, or from a temporary.
class Ribbon final
{
public:
    Ribbon(const Ribbon&)=delete;
    Ribbon& operator=(const Ribbon&)=delete;
    Ribbon(Ribbon&& other) noexcept;
    Ribbon& operator=(Ribbon&&)=delete;
    ForMeWorldRoadProjection::Strip view() const &
    {
        return {1,ROAD_ID,CLASSIFICATION,COORDINATES,UV_CONVENTION,mVertices,mTriangles};
    }
    ForMeWorldRoadProjection::Strip view() const &&=delete;
    const std::optional<std::string>& verifiedSourceSha256() const & { return mVerifiedSha; }
    const std::optional<std::string>& verifiedSourceSha256() const &&=delete;
    static constexpr bool runtimeReady() { return false; }
private:
    friend std::optional<Ribbon> decode(std::string_view,std::optional<std::string_view>);
    Ribbon()=default;
    std::vector<ForMeWorldRoadProjection::Vertex> mVertices;
    std::vector<ForMeWorldRoadProjection::Triangle> mTriangles;
    std::optional<std::string> mVerifiedSha;
};

// Explicit supplied OAR v1 coastal ribbon JSON. Optional expected digest is
// compared to the exact supplied bytes, not a signature, package or trust
// check; absence leaves verifiedSourceSha256() empty. No path/IO/activation.
std::optional<Ribbon> decode(std::string_view text,std::optional<std::string_view> expected_sha256=std::nullopt);
}
