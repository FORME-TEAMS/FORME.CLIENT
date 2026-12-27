/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldpackageindex.h"
#include <algorithm>
#include <span>
#include <tuple>

namespace ForMeWorldTilePlan
{
using ForMeWorldPackageIndex::Index;
using ForMeWorldPackageIndex::Pair;
using ForMeWorldPackageIndex::Rect;
using ForMeWorldPackageIndex::TileInfo;
using ForMeWorldPackageIndex::MAX_TILES;
constexpr double MAX_PREDICTION_SECONDS=60.0; // planner input bound, not a measured runtime budget

enum class Reason { Current, NearCamera, PredictedCorridor, Retained };
struct Request
{
    Pair camera{}, velocity{}; // global XY metres and metres/second
    double prediction_seconds=0, enter_radius=0, exit_radius=0;
    std::size_t max_tiles=0;
    std::span<const std::string_view> previous;
};
struct Candidate
{
    TileInfo tile;
    Reason reason;
    double camera_distance, corridor_distance;
};
struct Plan
{
    Pair predicted{};
    std::vector<Candidate> selected;
    static constexpr bool runtimeReady() { return false; }
};

inline bool validPreviousId(std::string_view id)
{
    return id.size()==5 && id[0]=='T' && ForMeWorldPackageIndex::asciiDigit(id[1]) &&
           ForMeWorldPackageIndex::asciiDigit(id[2]) && ForMeWorldPackageIndex::asciiDigit(id[3]) &&
           ForMeWorldPackageIndex::asciiDigit(id[4]);
}
inline double axisGap(double a_min,double a_max,double b_min,double b_max)
{
    if (a_max<b_min) return b_min-a_max;
    if (b_max<a_min) return a_min-b_max;
    return 0;
}
inline double rectangleDistance(const Rect& a,const Rect& b)
{
    return std::hypot(axisGap(a[0],a[2],b[0],b[2]),axisGap(a[1],a[3],b[1],b[3]));
}

// Metadata-only planning. The swept AABB is conservative, not exact route,
// collision coverage or a resource/streaming readiness assertion.
inline std::optional<Plan> build(const Index& index,const Request& request)
{
    if (!std::isfinite(request.prediction_seconds) || request.prediction_seconds<0 ||
        request.prediction_seconds>MAX_PREDICTION_SECONDS || !std::isfinite(request.enter_radius) ||
        !std::isfinite(request.exit_radius) || request.enter_radius<0 || request.exit_radius<request.enter_radius ||
        request.max_tiles==0 || request.max_tiles>MAX_TILES || request.previous.size()>MAX_TILES)
        return std::nullopt;
    Plan result;
    for (std::size_t axis=0;axis<2;++axis)
    {
        if (!std::isfinite(request.camera[axis]) || !std::isfinite(request.velocity[axis])) return std::nullopt;
        const double displacement=request.velocity[axis]*request.prediction_seconds;
        if (!std::isfinite(displacement)) return std::nullopt;
        result.predicted[axis]=request.camera[axis]+displacement;
        if (!std::isfinite(result.predicted[axis])) return std::nullopt;
    }
    std::set<std::string_view> previous;
    for (auto id:request.previous)
        if (!validPreviousId(id) || !previous.insert(id).second) return std::nullopt;
    const Rect camera{request.camera[0],request.camera[1],request.camera[0],request.camera[1]};
    const Rect corridor{std::min(camera[0],result.predicted[0]),std::min(camera[1],result.predicted[1]),
                        std::max(camera[0],result.predicted[0]),std::max(camera[1],result.predicted[1])};
    const auto current=index.find(request.camera[0],request.camera[1]);
    const auto tiles=index.tiles();
    result.selected.reserve(tiles.size());
    for (const auto& tile:tiles)
    {
        const double distance=rectangleDistance(camera,tile.bounds);
        const double swept=rectangleDistance(corridor,tile.bounds);
        if (!std::isfinite(distance) || !std::isfinite(swept)) return std::nullopt;
        Reason reason;
        if (current && tile.id==current->id) reason=Reason::Current;
        else if (distance<=request.enter_radius) reason=Reason::NearCamera;
        else if (swept<=request.enter_radius) reason=Reason::PredictedCorridor;
        else if (previous.contains(tile.id) && swept<=request.exit_radius) reason=Reason::Retained;
        else continue;
        result.selected.push_back({tile,reason,distance,swept});
    }
    std::sort(result.selected.begin(),result.selected.end(),[](const Candidate& a,const Candidate& b)
    {
        return std::tie(a.reason,a.camera_distance,a.corridor_distance,a.tile.id)<
               std::tie(b.reason,b.camera_distance,b.corridor_distance,b.tile.id);
    });
    if (result.selected.size()>request.max_tiles) result.selected.resize(request.max_tiles);
    return result;
}
}
