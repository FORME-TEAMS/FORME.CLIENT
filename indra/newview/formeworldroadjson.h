/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldroadprojection.h"
#include "formeworldroadpaint.h"
#include <memory>
#include <set>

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

constexpr std::size_t MAX_SHOULDER_BYTES=4u*1024u*1024u;
inline constexpr std::string_view SHOULDER_CLASSIFICATION="draft-road-shoulder-source-geometry";

// Move-only ownership of both linked sides. Tile-id views reference stable
// set nodes in the heap-owned Storage, never the input JSON or DOM.
class ShoulderPair final
{
public:
    ShoulderPair(const ShoulderPair&)=delete;
    ShoulderPair& operator=(const ShoulderPair&)=delete;
    ShoulderPair(ShoulderPair&&) noexcept=default;
    ShoulderPair& operator=(ShoulderPair&&)=delete;
    ForMeWorldRoadProjection::Shoulders view() const &
    {
        if (!mStorage) return {};
        const auto& s=*mStorage;
        return {1,ROAD_ID,SHOULDER_CLASSIFICATION,COORDINATES,s.strip_sha,3,20,s.max_offset,s.stations,
            {s.left,s.left_triangles},{s.right,s.right_triangles}};
    }
    ForMeWorldRoadProjection::Shoulders view() const &&=delete;
    std::optional<std::string_view> verifiedSourceSha256() const &
    {
        if (!mStorage || !mStorage->verified_sha) return std::nullopt;
        return *mStorage->verified_sha;
    }
    std::optional<std::string_view> verifiedSourceSha256() const &&=delete;
    static constexpr bool runtimeReady() { return false; }
private:
    struct Storage
    {
        std::set<std::string> tiles;
        std::string strip_sha;
        std::optional<std::string> verified_sha;
        std::size_t stations=0;
        double max_offset=0;
        std::vector<ForMeWorldRoadProjection::ShoulderVertex> left,right;
        std::vector<ForMeWorldRoadProjection::Triangle> left_triangles,right_triangles;
    };
    ShoulderPair() : mStorage(std::make_unique<Storage>()) {}
    friend std::optional<ShoulderPair> decodeShoulders(std::string_view,const Ribbon&,std::optional<std::string_view>);
    std::unique_ptr<Storage> mStorage;
};

// Requires a Ribbon whose exact supplied bytes matched its caller's SHA-256,
// and whose verified digest equals the shoulder's declared source_strip_sha256.
// Optional shoulder SHA checks exact supplied bytes only. Tile hashes are
// syntax/metadata, not verified RAW32 contents; no trust/IO/runtime activation.
// Borrowed views may not outlive or be retained across the move of their owner.
std::optional<ShoulderPair> decodeShoulders(std::string_view text,const Ribbon& road,
    std::optional<std::string_view> expected_sha256=std::nullopt);

constexpr std::size_t MAX_MARKING_BYTES=4u*1024u*1024u;
inline constexpr std::string_view PAINT_CLASSIFICATION="draft-road-paint-source-geometry";

// Metadata only. Validated overlay triangles are never retained or emitted as
// renderer geometry; the existing procedural coverage path is the consumer.
class PaintProfile final
{
public:
    PaintProfile(const PaintProfile&)=delete;
    PaintProfile& operator=(const PaintProfile&)=delete;
    PaintProfile(PaintProfile&& other) noexcept;
    PaintProfile& operator=(PaintProfile&&)=delete;
    ForMeWorldRoadPaint::Profile view() const &
    {
        using namespace ForMeWorldRoadPaint;
        return {1,PAINT_CLASSIFICATION,ROAD_ID,COORDINATES,mRoadSha,mSourceFaceCount,3,
            {{{"left-accent",EDGE_MATERIAL,{.045,.055},{},{}},
              {"centre-accent",CENTRE_MATERIAL,{.495,.505},ON_M,PERIOD_M},
              {"right-accent",EDGE_MATERIAL,{.945,.955},{},{}}}}};
    }
    ForMeWorldRoadPaint::Profile view() const &&=delete;
    std::string_view verifiedSourceSha256() const & { return mVerifiedSha; }
    std::string_view verifiedSourceSha256() const &&=delete;
    static constexpr bool runtimeReady() { return false; }
private:
    PaintProfile()=default;
    friend std::optional<PaintProfile> decodePaint(std::string_view,const Ribbon&,std::string_view);
    std::string mVerifiedSha,mRoadSha;
    std::size_t mSourceFaceCount=0;
};

// Both exact byte pins are required: Ribbon previously byte-matched a caller
// pin, and supplied paint text must byte-match expected_sha256. Not a signed
// manifest or authentication. Never loads files, enables runtime or accepts
// overlay vertices for rendering. Borrowed views invalidate on move/destruction.
std::optional<PaintProfile> decodePaint(std::string_view text,const Ribbon& road,
    std::string_view expected_sha256);
}
