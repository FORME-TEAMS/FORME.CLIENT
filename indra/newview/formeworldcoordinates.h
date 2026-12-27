/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>

namespace ForMeWorldCoordinates
{
using GlobalPosition = std::array<double, 3>;
using RenderPosition = std::array<float, 3>;
constexpr double REBASE_DISTANCE_METRES = 10000.0;

// Metres, right-handed X east / Y north / Z up. No mapping to legacy
// region handles, simulation cells, package IDs or persistent entity IDs.
inline std::optional<GlobalPosition> relativePosition(const GlobalPosition& global,
                                                       const GlobalPosition& origin)
{
    GlobalPosition relative{};
    for (std::size_t i = 0; i < relative.size(); ++i)
    {
        if (!std::isfinite(global[i]) || !std::isfinite(origin[i])) return std::nullopt;
        relative[i] = global[i] - origin[i];
        if (!std::isfinite(relative[i])) return std::nullopt;
    }
    return relative;
}

// Narrow only after subtracting the render origin in binary64.
// This is ordinary float rounding, not an authority or simulation transform.
inline std::optional<RenderPosition> toRenderLocal(const GlobalPosition& global,
                                                    const GlobalPosition& render_origin)
{
    const auto relative = relativePosition(global, render_origin);
    if (!relative) return std::nullopt;
    RenderPosition result{};
    constexpr double limit = std::numeric_limits<float>::max();
    for (std::size_t i = 0; i < result.size(); ++i)
    {
        if (std::abs((*relative)[i]) > limit) return std::nullopt;
        result[i] = static_cast<float>((*relative)[i]);
    }
    return result;
}

// Advisory only: no origin selection, state mutation or renderer hookup.
inline std::optional<bool> needsRebase(const GlobalPosition& camera_global,
                                       const GlobalPosition& render_origin)
{
    const auto relative = relativePosition(camera_global, render_origin);
    if (!relative) return std::nullopt;
    for (double component : *relative)
        if (std::abs(component) > REBASE_DISTANCE_METRES) return true;
    // The remaining components are bounded, so hypot cannot overflow.
    return std::hypot((*relative)[0], (*relative)[1], (*relative)[2]) > REBASE_DISTANCE_METRES;
}
}
