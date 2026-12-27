/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldcoordinates.h"
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace ForMeWorldPackageIndex
{
using ForMeWorldCoordinates::GlobalPosition;
using Pair = std::array<double, 2>;
using Rect = std::array<double, 4>; // min X, min Y, max X, max Y
constexpr std::size_t MAX_TILES = 10000;
constexpr std::size_t MAX_FILES = 16384;
constexpr std::size_t MAX_PATH_BYTES = 512;
constexpr std::uint64_t MAX_TILE_SIZE = (std::uint64_t{1} << 53) / 100;

struct ManifestTile
{
    std::string id;
    int x = 0, y = 0;
    Pair origin{}, extent{};
    std::string status;
    std::optional<std::string> source;
};
struct SpatialTile
{
    std::string id;
    int x = 0, y = 0;
    Rect bounds{};
    std::string status;
    std::optional<std::string> source;
};
struct Manifest
{
    int schema_version = 0;
    std::string package_id, world_id, version, scope;
    std::string unit, handedness;
    std::array<std::string, 3> axes;
    GlobalPosition origin{};
    std::string datum;
    bool rebase_enabled = false;
    double threshold = 0;
    std::string rebase_policy;
    GlobalPosition minimum{}, maximum{}, extent{};
    std::vector<std::string> package_files;
    std::vector<ManifestTile> tiles;
};
struct Spatial
{
    int schema_version = 0;
    std::string world_id, coordinate_system;
    std::uint64_t tile_size = 0;
    std::vector<SpatialTile> tiles;
};
struct IndexIdentity
{
    std::string world_id, package_id, version, scope;
    bool operator==(const IndexIdentity&) const = default;
};
struct TileInfo
{
    std::string id;
    int x = 0, y = 0;
    Rect bounds{};
    std::string status;
};

inline bool asciiDigit(char c) { return c >= '0' && c <= '9'; }
inline bool asciiLower(char c) { return c >= 'a' && c <= 'z'; }
inline bool asciiUpper(char c) { return c >= 'A' && c <= 'Z'; }

inline bool packageId(std::string_view value)
{
    constexpr std::string_view prefix = "forme.world.";
    if (value.size() <= prefix.size() || value.size() > 128 || !value.starts_with(prefix)) return false;
    value.remove_prefix(prefix.size());
    if (!asciiLower(value.front()) && !asciiDigit(value.front())) return false;
    for (char c : value)
        if (!asciiLower(c) && !asciiDigit(c) && c != '.' && c != '-') return false;
    return true;
}
inline bool worldId(std::string_view value)
{
    constexpr std::string_view prefix = "FORME-WORLD-";
    if (value.size() <= prefix.size() || value.size() > 128 || !value.starts_with(prefix)) return false;
    value.remove_prefix(prefix.size());
    for (char c : value)
        if (!asciiUpper(c) && !asciiDigit(c) && c != '-') return false;
    return true;
}
inline bool versionId(std::string_view value)
{
    if (value.empty() || value.size() > 64) return false;
    unsigned dots = 0;
    bool digit = false;
    for (char c : value)
    {
        if (asciiDigit(c)) { digit = true; continue; }
        if (c != '.' || !digit || ++dots > 2) return false;
        digit = false;
    }
    return dots == 2 && digit;
}
// Inert canonical relative identifiers only. No path is opened by this module.
inline bool relativeName(std::string_view value)
{
    if (value.empty() || value.size() > MAX_PATH_BYTES) return false;
    for (unsigned char c : value)
        if (c < 0x20 || c == 0x7f || c == '\\' || c == ':') return false;
    while (true)
    {
        const auto slash = value.find('/');
        const auto part = value.substr(0, slash);
        if (part.empty() || part == "." || part == "..") return false;
        if (slash == std::string_view::npos) return true;
        value.remove_prefix(slash + 1);
    }
}
inline bool statusName(std::string_view value)
{
    return value == "planned" || value == "blockout" || value == "source-ready" ||
           value == "validated" || value == "released";
}
inline bool tileId(std::string_view id, int x, int y)
{
    return x >= 0 && x < 100 && y >= 0 && y < 100 && id.size() == 5 && id[0] == 'T' &&
           id[1] == '0' + y / 10 && id[2] == '0' + y % 10 &&
           id[3] == '0' + x / 10 && id[4] == '0' + x % 10;
}

class Index
{
    using Key = std::pair<int, int>;
    std::uint64_t mSize = 0;
    IndexIdentity mIdentity;
    GlobalPosition mMinimum{},mMaximum{};
    std::map<Key, TileInfo> mTiles;
    Index() = default;

    double boundary(int grid) const { return static_cast<double>(mSize * static_cast<unsigned>(grid)); }
    std::optional<int> gridCoordinate(double coordinate) const
    {
        if (!std::isfinite(coordinate) || coordinate < 0 || coordinate >= boundary(100)) return std::nullopt;
        int lower = 0, upper = 100;
        while (upper - lower > 1)
        {
            const int middle = lower + (upper - lower) / 2;
            if (coordinate < boundary(middle)) upper = middle;
            else lower = middle;
        }
        return lower;
    }

public:
    // These are not verified package bytes, renderer resources or permission.
    static constexpr bool runtimeReady() { return false; }
    static constexpr bool integrityVerified() { return false; }
    std::size_t size() const { return mTiles.size(); }
    IndexIdentity identity() const { return mIdentity; }
    std::pair<GlobalPosition,GlobalPosition> worldBounds() const { return {mMinimum,mMaximum}; }
    // Bounded value snapshot; no resource paths or mutable internal references.
    std::vector<TileInfo> tiles() const
    {
        std::vector<TileInfo> result;
        result.reserve(mTiles.size());
        for (const auto& entry:mTiles) result.push_back(entry.second);
        return result;
    }
    std::optional<TileInfo> find(double x, double y) const
    {
        const auto gx = gridCoordinate(x), gy = gridCoordinate(y);
        if (!gx || !gy) return std::nullopt;
        const auto it = mTiles.find({*gx, *gy});
        return it == mTiles.end() ? std::nullopt : std::optional<TileInfo>{it->second};
    }

    // Only the typed v1 source-bootstrap coordinate/index profile is supported.
    // Success means these metadata agree, not a fully validated JSON or package.
    static std::optional<Index> build(const Manifest& manifest, const Spatial& spatial)
    {
        if (manifest.schema_version != 1 || spatial.schema_version != 1 ||
            manifest.scope != "source-bootstrap" || !packageId(manifest.package_id) ||
            !worldId(manifest.world_id) || !versionId(manifest.version) ||
            spatial.world_id != manifest.world_id ||
            spatial.coordinate_system != "FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP" ||
            manifest.unit != "metre" || manifest.handedness != "right-handed" ||
            manifest.axes != std::array<std::string,3>{"east","north","up"} ||
            manifest.origin != GlobalPosition{0,0,0} || manifest.datum != "FORME_WORLD_LOCAL_ZERO" ||
            !manifest.rebase_enabled || manifest.threshold != ForMeWorldCoordinates::REBASE_DISTANCE_METRES ||
            manifest.rebase_policy != "camera-relative-render-origin; preserve authoritative global coordinates" ||
            spatial.tile_size < 128 || spatial.tile_size > MAX_TILE_SIZE ||
            manifest.tiles.empty() || manifest.tiles.size() > MAX_TILES ||
            spatial.tiles.size() != manifest.tiles.size() || manifest.package_files.size() > MAX_FILES)
            return std::nullopt;
        for (std::size_t axis = 0; axis < 3; ++axis)
        {
            const double lo = manifest.minimum[axis], hi = manifest.maximum[axis], extent = manifest.extent[axis];
            if (!std::isfinite(lo) || !std::isfinite(hi) || !std::isfinite(extent) ||
                lo >= hi || extent <= 0 || hi - lo != extent) return std::nullopt;
        }
        std::set<std::string_view> files;
        for (const auto& file : manifest.package_files)
            if (!relativeName(file) || !files.insert(file).second) return std::nullopt;
        std::map<Key, const SpatialTile*> indexed;
        for (const auto& tile : spatial.tiles)
        {
            if (!tileId(tile.id,tile.x,tile.y) || !statusName(tile.status) ||
                (tile.source && !relativeName(*tile.source)) ||
                !indexed.emplace(Key{tile.x,tile.y}, &tile).second) return std::nullopt;
        }
        Index result;
        result.mSize = spatial.tile_size;
        result.mIdentity = {manifest.world_id,manifest.package_id,manifest.version,manifest.scope};
        result.mMinimum = manifest.minimum;
        result.mMaximum = manifest.maximum;
        for (const auto& tile : manifest.tiles)
        {
            if (!tileId(tile.id,tile.x,tile.y) || !statusName(tile.status) ||
                (tile.source && (!relativeName(*tile.source) || !files.contains(*tile.source))))
                return std::nullopt;
            const double x = result.boundary(tile.x), y = result.boundary(tile.y);
            const Rect rectangle{x,y,result.boundary(tile.x+1),result.boundary(tile.y+1)};
            if (tile.origin != Pair{x,y} ||
                tile.extent != Pair{static_cast<double>(result.mSize),static_cast<double>(result.mSize)} ||
                x < manifest.minimum[0] || y < manifest.minimum[1] ||
                rectangle[2] > manifest.maximum[0] || rectangle[3] > manifest.maximum[1])
                return std::nullopt;
            const auto it = indexed.find({tile.x,tile.y});
            if (it == indexed.end()) return std::nullopt;
            const auto& entry = *it->second;
            if (entry.id != tile.id || entry.bounds != rectangle || entry.status != tile.status ||
                entry.source != tile.source ||
                !result.mTiles.emplace(Key{tile.x,tile.y}, TileInfo{tile.id,tile.x,tile.y,rectangle,tile.status}).second)
                return std::nullopt;
        }
        return result;
    }
};
}
