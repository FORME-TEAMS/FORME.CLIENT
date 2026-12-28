/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldcoastalarchive.h"
#include "formeworldfixedarchive.h"

namespace ForMeWorldCoastalArchive
{
namespace
{
using ForMeWorldFixedArchiveDetail::Member;
using ForMeWorldFixedArchiveDetail::digest;
using ForMeWorldFixedArchiveDetail::payload;
using ForMeWorldFixedArchiveDetail::text;
constexpr std::array<Member,14> MEMBERS{{
    {MANIFEST,MANIFEST_SHA,43560852,4028,13852,0x42204d1e},
    {SPATIAL,SPATIAL_SHA,43560398,399,1882,0xfcbf8c19},
    {"build/source/ROAD-COAST-01/strip.json",RIBBON_SHA,828866,96791,477841,0x678f67a5},
    {"build/source/ROAD-COAST-01/shoulders.json",SHOULDERS_SHA,691888,136911,551077,0x62ab0f16},
    {"build/source/ROAD-COAST-01/markings.json",PAINT_SHA,147283,448149,3412512,0x18ab0e8e},
    {"build/source/ROAD-COAST-01/terrain/T0005.raw",TERRAIN_SHA[0],1034553,3621677,RAW_BYTES,0xbbf7bbb5},
    {"build/source/ROAD-COAST-01/terrain/T0105.raw",TERRAIN_SHA[1],4656304,3612938,RAW_BYTES,0xff8be287},
    {"build/source/ROAD-COAST-01/terrain/T0106.raw",TERRAIN_SHA[2],8269316,1607501,RAW_BYTES,0x4011f90e},
    {"build/source/ROAD-COAST-01/terrain/T0205.raw",TERRAIN_SHA[3],9876891,3543446,RAW_BYTES,0x462880c9},
    {"build/source/ROAD-COAST-01/terrain/T0305.raw",TERRAIN_SHA[4],13420411,3234069,RAW_BYTES,0xffbdd22d},
    {"build/source/ROAD-COAST-01/terrain/T0405.raw",TERRAIN_SHA[5],16654554,3321896,RAW_BYTES,0x6294f4b7},
    {"build/source/ROAD-COAST-01/terrain/T0505.raw",TERRAIN_SHA[6],19976524,3799122,RAW_BYTES,0x20e80dab},
    {"build/source/ROAD-COAST-01/terrain/T0605.raw",TERRAIN_SHA[7],23775720,3829204,RAW_BYTES,0x68ea95c2},
    {"build/source/ROAD-COAST-01/terrain/T0705.raw",TERRAIN_SHA[8],27604998,3639483,RAW_BYTES,0x77c0dad0}}};
constexpr std::array<Member,15> MEMBERS_V011{{
    {MANIFEST,MANIFEST_V011_SHA,45053594,4197,14587,0xf3d34561},
    {SPATIAL,SPATIAL_V011_SHA,45053119,420,2072,0x4e10dcce},
    MEMBERS[2],MEMBERS[3],MEMBERS[4],MEMBERS[5],
    {"build/source/ROAD-COAST-01/terrain/T0006.raw",TERRAIN_SHA_V011[1],4656304,1489717,RAW_BYTES,0xe844fa9f},
    {"build/source/ROAD-COAST-01/terrain/T0105.raw",TERRAIN_SHA_V011[2],6146095,3612938,RAW_BYTES,0xff8be287},
    {"build/source/ROAD-COAST-01/terrain/T0106.raw",TERRAIN_SHA_V011[3],9759107,1607501,RAW_BYTES,0x4011f90e},
    {"build/source/ROAD-COAST-01/terrain/T0205.raw",TERRAIN_SHA_V011[4],11366682,3543446,RAW_BYTES,0x462880c9},
    {"build/source/ROAD-COAST-01/terrain/T0305.raw",TERRAIN_SHA_V011[5],14910202,3234069,RAW_BYTES,0xffbdd22d},
    {"build/source/ROAD-COAST-01/terrain/T0405.raw",TERRAIN_SHA_V011[6],18144345,3321896,RAW_BYTES,0x6294f4b7},
    {"build/source/ROAD-COAST-01/terrain/T0505.raw",TERRAIN_SHA_V011[7],21466315,3799122,RAW_BYTES,0x20e80dab},
    {"build/source/ROAD-COAST-01/terrain/T0605.raw",TERRAIN_SHA_V011[8],25265511,3829204,RAW_BYTES,0x68ea95c2},
    {"build/source/ROAD-COAST-01/terrain/T0705.raw",TERRAIN_SHA_V011[9],29094789,3639483,RAW_BYTES,0x77c0dad0}}};
}
std::optional<Owner> Owner::decode(std::span<const std::byte> archive)
{
    if (archive.size()!=ARCHIVE_BYTES && archive.size()!=ARCHIVE_V011_BYTES) return std::nullopt;
    const bool v011=archive.size()==ARCHIVE_V011_BYTES;
    const auto revision=v011?Revision::V011:Revision::V010;
    const std::span<const Member> members=v011?std::span<const Member>(MEMBERS_V011):std::span<const Member>(MEMBERS);
    try
    {
        std::array<std::vector<std::byte>,15> bytes;
        {
            const std::vector<std::byte> owned(archive.begin(),archive.end());
            if (!digest(owned,v011?ARCHIVE_V011_SHA:ARCHIVE_SHA)) return std::nullopt;
            for (std::size_t i=0;i<members.size();++i)
            {
                auto member=payload(owned,members[i]);if (!member) return std::nullopt;
                bytes[i]=std::move(*member);
            }
        }
        std::array<Integrity::DeclaredFile,14> declared{};
        for (std::size_t i=1;i<members.size();++i) declared[i-1]={members[i].name,members[i].sha};
        auto index=Detail::decodeIndex(text(bytes[0]),text(bytes[1]),std::span<const Integrity::DeclaredFile>(declared).first(members.size()-1),revision);if (!index) return std::nullopt;
        auto ribbon=Json::decode(text(bytes[2]),RIBBON_SHA);if (!ribbon) return std::nullopt;
        auto shoulders=Json::decodeShoulders(text(bytes[3]),*ribbon,SHOULDERS_SHA);if (!shoulders) return std::nullopt;
        auto paint=Json::decodePaint(text(bytes[4]),*ribbon,PAINT_SHA);if (!paint) return std::nullopt;
        std::array<std::vector<std::byte>,13> sources;
        for (std::size_t i=0;i<members.size()-2;++i) sources[i]=std::move(bytes[2+i]);
        auto storage=std::make_unique<Storage>(Storage{revision,std::move(*index),std::move(*ribbon),std::move(*shoulders),std::move(*paint),std::move(sources)});
        return std::optional<Owner>{Owner(std::move(storage))};
    }
    catch (const std::bad_alloc&) {return std::nullopt;}
}
std::optional<std::array<TextSource,3>> Owner::sources() const &
{
    if (!mStorage) return std::nullopt;
    std::array<TextSource,3> result{};
    for (std::size_t i=0;i<result.size();++i) result[i]={text(mStorage->sources[i]),MEMBERS[2+i].sha};
    return result;
}
std::optional<TerrainSource> Owner::terrain(std::string_view tile) const &
{
    if (!mStorage) return std::nullopt;
    const auto tiles=tilesFor(mStorage->revision);const auto pins=terrainPinsFor(mStorage->revision);
    const auto at=std::find(tiles.begin(),tiles.end(),tile);if (at==tiles.end()) return std::nullopt;
    const auto i=static_cast<std::size_t>(at-tiles.begin());return TerrainSource{*at,pins[i],1024,mStorage->sources[3+i]};
}
bool Owner::retainSelectedTerrain(ForMeWorldFrame::Controller& controller,
    const ForMeWorldFrame::Attachment& attachment,std::uint64_t sequence) const
{
    if (!mStorage) return false;
    const auto frame=controller.snapshot();
    if (!frame || frame->identity!=mStorage->index.identity() ||
        frame->origin.attachment!=attachment || frame->origin.frame_sequence!=sequence ||
        frame->plan.selected.empty() || frame->plan.selected.size()>tilesFor(mStorage->revision).size())
        return false;
    const auto known=mStorage->index.tiles();
    std::array<ForMeWorldFrame::TerrainInput,TILES_V011.size()> input{};
    std::size_t count=0;
    for (const auto& selected:frame->plan.selected)
    {
        const auto& wanted=selected.tile;
        const auto actual=std::find_if(known.begin(),known.end(),[&](const auto& tile)
            {return tile.id==wanted.id && tile.x==wanted.x && tile.y==wanted.y &&
                tile.bounds==wanted.bounds && tile.status==wanted.status;});
        const auto source=terrain(wanted.id);
        if (actual==known.end() || !source) return false;
        input[count++]={source->tile,source->resolution,source->sha256,source->bytes};
    }
    return controller.retainTerrainSources(attachment,sequence,std::span<const ForMeWorldFrame::TerrainInput>(input).first(count));
}
std::optional<Corridor> Owner::project(const Snapshot& frame,std::size_t first_section,std::size_t section_count,
    std::size_t width,std::size_t height) const
{
    if (!mStorage) return std::nullopt;
    try
    {
        if (frame.identity!=mStorage->index.identity()) return std::nullopt;
        auto painted=Paint::buildMipChain(mStorage->ribbon.view(),mStorage->paint.view(),RIBBON_SHA,frame,first_section,section_count,width,height);
        if (!painted) return std::nullopt;
        auto shoulders=Road::projectAttributedShoulders(mStorage->ribbon.view(),mStorage->shoulders.view(),RIBBON_SHA,frame,first_section,section_count);
        if (!shoulders) return std::nullopt;
        Corridor result{std::move(*painted),std::move(*shoulders)};
        if (!result.matchesFrame(frame)) return std::nullopt;
        return result;
    }
    catch (const std::bad_alloc&) {return std::nullopt;}
}
}
