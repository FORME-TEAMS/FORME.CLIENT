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
}
std::optional<Owner> Owner::decode(std::span<const std::byte> archive)
{
    if (archive.size()!=ARCHIVE_BYTES) return std::nullopt;
    try
    {
        std::array<std::vector<std::byte>,MEMBERS.size()> bytes;
        {
            const std::vector<std::byte> owned(archive.begin(),archive.end());
            if (!digest(owned,ARCHIVE_SHA)) return std::nullopt;
            for (std::size_t i=0;i<MEMBERS.size();++i)
            {
                auto member=payload(owned,MEMBERS[i]);if (!member) return std::nullopt;
                bytes[i]=std::move(*member);
            }
        }
        std::array<Integrity::DeclaredFile,MEMBERS.size()-1> declared{};
        for (std::size_t i=1;i<MEMBERS.size();++i) declared[i-1]={MEMBERS[i].name,MEMBERS[i].sha};
        auto index=Detail::decodeIndex(text(bytes[0]),text(bytes[1]),declared);if (!index) return std::nullopt;
        auto ribbon=Json::decode(text(bytes[2]),RIBBON_SHA);if (!ribbon) return std::nullopt;
        auto shoulders=Json::decodeShoulders(text(bytes[3]),*ribbon,SHOULDERS_SHA);if (!shoulders) return std::nullopt;
        auto paint=Json::decodePaint(text(bytes[4]),*ribbon,PAINT_SHA);if (!paint) return std::nullopt;
        std::array<std::vector<std::byte>,12> sources;
        for (std::size_t i=0;i<sources.size();++i) sources[i]=std::move(bytes[2+i]);
        auto storage=std::make_unique<Storage>(Storage{std::move(*index),std::move(*ribbon),std::move(*shoulders),std::move(*paint),std::move(sources)});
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
    const auto at=std::find(TILES.begin(),TILES.end(),tile);if (at==TILES.end()) return std::nullopt;
    const auto i=static_cast<std::size_t>(at-TILES.begin());return TerrainSource{*at,MEMBERS[5+i].sha,1024,mStorage->sources[3+i]};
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
