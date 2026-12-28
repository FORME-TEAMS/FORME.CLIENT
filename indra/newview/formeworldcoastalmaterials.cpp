/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldcoastalmaterials.h"
#include "formeworldfixedarchive.h"
namespace ForMeWorldCoastalMaterials
{
namespace
{
using namespace ForMeWorldFixedArchiveDetail;
constexpr Member WORLD{Coast::MANIFEST,Coast::MANIFEST_V011_SHA,45053594,4197,14587,0xf3d34561};
constexpr std::array<std::array<std::size_t,3>,10> RANGE{{
    {32742796,11814,0x45830430},{32754705,37271,0x69c6ff6a},{37481225,1407,0xf356ca68},
    {35656808,1824321,0xbea44e9},{37482722,2392946,0xc650bceb},{39875758,389772,0x65abd5ed},
    {42304585,1478,0x9462dfad},{40265623,2038864,0x77b2211b},{42306155,2296623,0xa6afda78},{44602870,436466,0xc4ef8351}}};
bool v011(const Coast::Owner& road)
{return road.index() && road.index()->identity()==ForMeWorldPackageIndex::IndexIdentity{"FORME-WORLD-MAIN","forme.world.coastal-source","0.1.1","source-bootstrap"};}
bool sameRibbon(const Road::Packet& a,const Road::Packet& b)
{return a.identity==b.identity && a.attachment==b.attachment && a.frame_sequence==b.frame_sequence && a.origin_generation==b.origin_generation && a.render_origin==b.render_origin && a.road_id==b.road_id && a.first_section==b.first_section && a.section_count==b.section_count && a.required_tiles==b.required_tiles && a.surface==b.surface && a.positions==b.positions && a.uv==b.uv && a.indices==b.indices && a.normals==b.normals && a.tangents==b.tangents;}
}
std::optional<Owner> Owner::decode(std::span<const std::byte> archive,const Coast::Owner& road)
{
    if (archive.size()!=Coast::ARCHIVE_V011_BYTES) return std::nullopt;
    try
    {
        if (!v011(road)) return std::nullopt;
        const auto sources=road.sources();if (!sources) return std::nullopt;
        std::array<std::vector<std::byte>,10> bytes;std::vector<std::byte> manifest;
        {
            const std::vector<std::byte> owned(archive.begin(),archive.end());if (!digest(owned,Coast::ARCHIVE_V011_SHA)) return std::nullopt;
            auto m=payload(owned,WORLD);if (!m) return std::nullopt;manifest=std::move(*m);
            for (std::size_t i=0;i<FILES.size();++i)
            {
                auto member=payload(owned,Member{FILES[i].path,FILES[i].sha,RANGE[i][0],RANGE[i][1],FILES[i].size,static_cast<std::uint32_t>(RANGE[i][2])});
                if (!member) return std::nullopt;
                bytes[i]=std::move(*member);
            }
        }
        auto ribbon=Json::decode((*sources)[0].bytes,Coast::RIBBON_SHA);if (!ribbon) return std::nullopt;
        const auto shoulders=Json::decodeShoulders((*sources)[1].bytes,*ribbon,Coast::SHOULDERS_SHA);if (!shoulders) return std::nullopt;
        if (!Json::decodePaint((*sources)[2].bytes,*ribbon,Coast::PAINT_SHA)) return std::nullopt;
        auto uv=Detail::parse(text(manifest),bytes,*ribbon,*shoulders);if (!uv) return std::nullopt;
        return std::optional<Owner>{Owner(std::make_unique<Storage>(Storage{std::move(*ribbon),std::move(*uv),std::move(bytes)}))};
    }
    catch (const std::bad_alloc&) {return std::nullopt;}
}
std::optional<Coast::Integrity::SuppliedFile> Owner::encodedMap(std::size_t material,std::size_t map) const &
{
    if (!mStorage || material>1 || map>2) return std::nullopt;
    const auto i=3+4*material+map;return Coast::Integrity::SuppliedFile{FILES[i].path,mStorage->bytes[i]};
}
std::optional<Packet> Owner::project(const Coast::Owner& road,const Snapshot& frame,std::size_t first,std::size_t count,std::size_t width,std::size_t height) const
{
    if (!mStorage) return std::nullopt;
    try
    {
        if (!v011(road)) return std::nullopt;
        auto corridor=road.project(frame,first,count,width,height);if (!corridor) return std::nullopt;
        auto asphalt=Asphalt::build(mStorage->ribbon.view(),mStorage->uv.asphaltView(),Coast::RIBBON_SHA,Asphalt::MANIFEST_SHA,frame,first,count);
        if (!asphalt || !sameRibbon(asphalt->ribbon,corridor->painted.ribbon)) return std::nullopt;
        Packet out{std::move(*asphalt),std::move(corridor->painted.chain),std::move(corridor->shoulders),{}};
        for (std::size_t s=0;s<2;++s)
        {
            const auto& p=s==0?out.shoulders.left:out.shoulders.right;auto& uv=out.gravel_uv[s];
            const auto& original=mStorage->uv.value[1+s];if (2*first>original.size() || p.positions.size()>original.size()-2*first) return std::nullopt;
            uv.reserve(p.positions.size());
            for (std::size_t i=0;i<p.positions.size();++i)
            {
                const auto& v=original[2*first+i];const std::array<float,2> narrowed{static_cast<float>(v[0]),static_cast<float>(v[1])};
                if (!std::isfinite(narrowed[0]) || !std::isfinite(narrowed[1])) return std::nullopt;
                uv.push_back(narrowed);
            }
            for (std::size_t i=0;i<p.indices.size();i+=3) if (!Road::Detail::positive(uv[p.indices[i]],uv[p.indices[i+1]],uv[p.indices[i+2]])) return std::nullopt;
        }
        if (!out.matchesFrame(frame)) return std::nullopt;
        return out;
    }
    catch (const std::bad_alloc&) {return std::nullopt;}
}
}
