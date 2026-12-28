/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldroadjson.h"
#include "formeworldpackageintegrity.h"

namespace ForMeWorldCoastalArchive
{
namespace Road=ForMeWorldRoadProjection;
namespace Json=ForMeWorldRoadJson;
namespace Paint=ForMeWorldRoadPaint;
namespace Integrity=ForMeWorldPackageIntegrity;
using Index=ForMeWorldPackageIndex::Index;
using Road::Snapshot;
constexpr std::size_t ARCHIVE_BYTES=43570616;
constexpr std::string_view ARCHIVE_SHA="09137f8839671e22d83a18fe3e9f3fc26fe2624d7af9fa83bbc74df3f03359d8";
constexpr std::string_view MANIFEST="world/world.manifest.json",SPATIAL="world/spatial-index.json";
constexpr std::string_view MANIFEST_SHA="a2cede9b38d79a04021167002131a1b894d19748bbe9eabd2ce1c4e03c128cc2";
constexpr std::string_view SPATIAL_SHA="5e0d192baf14897ec667a3c89f1a36f0e8d6bf9c213966d544780c1ad2cf8a80";
constexpr std::string_view RIBBON_SHA="bb181101753bbb3f24f3308098d5759c695035f607649705df58ae87de328d7d";
constexpr std::string_view SHOULDERS_SHA="899c5bf713a69e3c4cf734b6c45706430f322b50404c9a727582a82918a76ec3";
constexpr std::string_view PAINT_SHA="c26367a54b3b349b3c73d4d7916cce115a8dd7fe0af9d9a9ffcbc8755b1d6991";
constexpr std::array<std::string_view,9> TILES{"T0005","T0105","T0106","T0205","T0305","T0405","T0505","T0605","T0705"};
constexpr std::array<std::string_view,9> TERRAIN_SHA{
    "5f0cd4908a2b0ad05d57405f467dbaa43f919eb5741414750b88b1104e4a1feb",
    "9c0ed9ec62c4e2416b59daddcafc3684ca7638b38233baf805681d49ad9a2dab",
    "e6bb81736b9af7fc93f066218d940777307e223c1673319c2c682a8c1d762f02",
    "f8c200efdec3147beaf908a3b0d17403a1523ae8816e0eb5054a8f2a432c863e",
    "575678480ab694ebc01c6f092bb445a26a63eed7017cc1e9a08d7c9ba933aec8",
    "40bb0b2ba1bfc05bcc5afd09bb4babe4af88652fff21210d9c4694cb54f51efe",
    "ec505abf86bf159bba7b28fafc3d6057e37d3bf7b7248364c5ea529cf08fca4d",
    "8a5543472803255f928bc3fb5a0178b199c7a5a7b44a4e0ac574313d1f5a0b1c",
    "261b3569cb85e82841e9613432d8232bc1fe144de613592ca2b6bd3bded4dd21"};
// Distinct fixed releases. Keep v0.1.0 names/pins unchanged for existing callers.
enum class Revision { V010,V011 };
constexpr std::size_t ARCHIVE_V011_BYTES=45063799;
constexpr std::string_view ARCHIVE_V011_SHA="36321760b63670802923490305984ee6b0ca25cae437cb6855cfcc66b4b7c511";
constexpr std::string_view MANIFEST_V011_SHA="65dabd69ec0cd34bf76d73a449e4a1fb4272d23ddd54c586a6f9a3d5ec727bd8";
constexpr std::string_view SPATIAL_V011_SHA="b84473c7339e4758867dbd9a845869be137cda99b5fe0dd71aea6189621a8f2c";
constexpr std::array<std::string_view,10> TILES_V011{"T0005","T0006","T0105","T0106","T0205","T0305","T0405","T0505","T0605","T0705"};
constexpr std::array<std::string_view,10> TERRAIN_SHA_V011{TERRAIN_SHA[0],
    "79c43de6f97582faf99d1b1df683b5ae0ece6ab13bef1c69b5ee958ddb7ae6c4",TERRAIN_SHA[1],TERRAIN_SHA[2],TERRAIN_SHA[3],TERRAIN_SHA[4],TERRAIN_SHA[5],TERRAIN_SHA[6],TERRAIN_SHA[7],TERRAIN_SHA[8]};
inline constexpr std::span<const std::string_view> tilesFor(Revision revision)
{
    if (revision==Revision::V010) return TILES;
    if (revision==Revision::V011) return TILES_V011;
    return {};
}
inline constexpr std::span<const std::string_view> terrainPinsFor(Revision revision)
{
    if (revision==Revision::V010) return TERRAIN_SHA;
    if (revision==Revision::V011) return TERRAIN_SHA_V011;
    return {};
}
constexpr std::size_t RAW_BYTES=1024u*1024u*4u;
struct TextSource {std::string_view bytes,sha256;};
struct TerrainSource {std::string_view tile,sha256;std::size_t resolution;std::span<const std::byte> bytes;};
struct Corridor
{
    Paint::PaintedMipRibbon painted;
    Road::ShoulderPackets shoulders;
    bool matchesFrame(const Snapshot& frame) const
    {return Road::matchesFrame(painted.ribbon,frame) && Road::matchesFrame(shoulders.left,frame) && Road::matchesFrame(shoulders.right,frame);}
    static constexpr bool runtimeReady() {return false;}
};
// A compact CPU corridor for the selected frame. Complete intervals only;
// one shared analytic marking chain, never a copy per disconnected range.
struct SelectedSection
{
    Road::Packet ribbon;
    Road::ShoulderPackets shoulders;
};
struct SelectedCorridor
{
    Road::IndexIdentity identity;
    Road::Attachment attachment;
    std::uint64_t frame_sequence=0,origin_generation=0;
    Road::GlobalPosition render_origin{};
    std::vector<ForMeWorldPackageIndex::TileInfo> selected_tiles;
    std::vector<SelectedSection> sections;
    Paint::MipChain markings;
    bool matchesFrame(const Snapshot& frame) const;
    static constexpr bool runtimeReady(){return false;}
};
// Two fixed coastal source-bootstrap archive revisions. No ZIP directory/path
// loader, file IO, installation, trust, gameplay or renderer activation.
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
    // Borrowed exact source bytes for existing native source builder (order:
    // ribbon, shoulders, paint); terrain is explicit per tile, never retained
    // in the frame controller automatically. Views invalidate on owner move/destruction.
    std::optional<std::array<TextSource,3>> sources() const &;
    std::optional<std::array<TextSource,3>> sources() const &&=delete;
    std::optional<TerrainSource> terrain(std::string_view tile) const &;
    std::optional<TerrainSource> terrain(std::string_view) const &&=delete;
    // Retain every terrain source selected by the current frame as one batch.
    // Requires exact selected tile metadata and this archive's pinned sources.
    bool retainSelectedTerrain(ForMeWorldFrame::Controller& controller,
        const ForMeWorldFrame::Attachment& attachment,std::uint64_t sequence) const;
    std::optional<Corridor> project(const Snapshot& frame,std::size_t first_section,std::size_t section_count,
        std::size_t width,std::size_t height) const;
    // Derive and project maximal contiguous intervals whose complete
    // ribbon AND left/right source AABBs are covered by selected tiles.
    // Reject over-budget requests rather than silently dropping sections;
    // a valid frame with no eligible sections returns an empty result.
    std::optional<SelectedCorridor> projectSelected(const ForMeWorldFrame::Controller& controller,
        const ForMeWorldFrame::Attachment& attachment,std::uint64_t sequence,
        std::size_t section_budget,std::size_t interval_budget,std::size_t width,std::size_t height) const;
    static constexpr bool runtimeReady() {return false;}
private:
    struct Storage
    {
        Revision revision;
        Index index;
        Json::Ribbon ribbon;
        Json::ShoulderPair shoulders;
        Json::PaintProfile paint;
        std::array<std::vector<std::byte>,13> sources; // 3 text + up to10 RAW
    };
    explicit Owner(std::unique_ptr<Storage> storage):mStorage(std::move(storage)){}
    std::unique_ptr<Storage> mStorage;
};
namespace Detail
{
std::optional<Index> decodeIndex(std::string_view manifest,std::string_view spatial,std::span<const Integrity::DeclaredFile> selected,Revision revision=Revision::V010);
}
}
