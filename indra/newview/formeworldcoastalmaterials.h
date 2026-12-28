/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldcoastalarchive.h"
#include "formeworldroadasphalt.h"
#include "formeworldasphaltmips.h"

namespace ForMeWorldCoastalMaterials
{
namespace Coast=ForMeWorldCoastalArchive;
namespace Road=Coast::Road;
namespace Json=Coast::Json;
namespace Asphalt=ForMeWorldRoadAsphalt;
namespace Mips=ForMeWorldAsphaltMips;
using Road::Snapshot;
using Road::Pair;
constexpr std::string_view ASPHALT_BINDING="c7b928a01285118fbb3a381b94f30e01cd46c557c309491ca0007005840553fe";
constexpr std::string_view GRAVEL_BINDING="df5fffc8f95c825791d9d511304b42e0852074e5e3b98f166ecc241ccac6b323";
constexpr std::string_view GRAVEL_ID="FORME-MAT-POLYHAVEN-SANDY-GRAVEL";
constexpr std::string_view GRAVEL_MANIFEST="source-assets/textures/polyhaven/sandy_gravel/material.manifest.json";
constexpr std::string_view GRAVEL_SHA="b5b79313ef95cb3c0a2f5909677e72ae87886eadc822f449569672131b4a0c32";
constexpr std::array<std::string_view,3> GRAVEL_PNG{"cbbaee0b158ce41df9c9139cf0f2f415bb7ee939e428f01fa431c91e13bbc48f","c53898ed09b7c45dcc062dbbb558c6886a234ad6f4a0e341d2079ad50852bb3a","308713bf9c30690cf4545128d5089105a76ed6ceb5fc78b8ad36281d550432df"};
struct FileSpec {std::string_view path,sha;std::size_t size;};
constexpr std::array<FileSpec,10> FILES{{
    {"source-assets/materials/coastal-road-asphalt-binding.json",ASPHALT_BINDING,61191},
    {"source-assets/materials/coastal-road-shoulder-gravel-binding.json",GRAVEL_BINDING,102101},
    {Asphalt::MANIFEST_PATH,Asphalt::MANIFEST_SHA,2963},
    {"source-assets/textures/polyhaven/asphalt_01/base-color-1k.png",Mips::BASE_PNG_SHA,1835343},
    {"source-assets/textures/polyhaven/asphalt_01/normal-gl-1k.png",Mips::NORMAL_PNG_SHA,2392216},
    {"source-assets/textures/polyhaven/asphalt_01/roughness-1k.png",Mips::ROUGHNESS_PNG_SHA,389652},
    {GRAVEL_MANIFEST,GRAVEL_SHA,3236},
    {"source-assets/textures/polyhaven/sandy_gravel/base-color-1k.png",GRAVEL_PNG[0],2052482},
    {"source-assets/textures/polyhaven/sandy_gravel/normal-gl-1k.png",GRAVEL_PNG[1],2295918},
    {"source-assets/textures/polyhaven/sandy_gravel/roughness-1k.png",GRAVEL_PNG[2],436331}}};
struct Packet
{
    Asphalt::Packet asphalt;
    Coast::Paint::MipChain markings;
    Road::ShoulderPackets shoulders;
    std::array<std::vector<std::array<float,2>>,2> gravel_uv; // left/right, separate from old shoulder UV
    bool matchesFrame(const Snapshot& f) const
    {return Asphalt::matchesFrame(asphalt,f) && Road::matchesFrame(shoulders.left,f) && Road::matchesFrame(shoulders.right,f) && gravel_uv[0].size()==shoulders.left.positions.size() && gravel_uv[1].size()==shoulders.right.positions.size() && shoulders.left.surface==Road::SurfaceKind::LeftShoulder && shoulders.right.surface==Road::SurfaceKind::RightShoulder && shoulders.left.first_section==asphalt.ribbon.first_section && shoulders.right.first_section==asphalt.ribbon.first_section && shoulders.left.section_count==asphalt.ribbon.section_count && shoulders.right.section_count==asphalt.ribbon.section_count;}
    static constexpr bool runtimeReady(){return false;}
};
// Move-only frame-bound selected material source. Interval packets retain
// exactly the existing attributed geometry and metric UVs. Their individual
// marking chains are empty: one shared analytic marking chain belongs here.
class SelectedPacket final
{
public:
    SelectedPacket(const SelectedPacket&)=delete;
    SelectedPacket& operator=(const SelectedPacket&)=delete;
    SelectedPacket(SelectedPacket&& other) noexcept;
    SelectedPacket& operator=(SelectedPacket&&)=delete;
    const std::vector<Packet>& intervals() const & {return mIntervals;}
    const std::vector<Packet>& intervals() const &&=delete;
    const Coast::Paint::MipChain& markings() const & {return mMarkings;}
    const Coast::Paint::MipChain& markings() const &&=delete;
    bool matchesFrame(const Snapshot& frame) const;
    static constexpr bool runtimeReady(){return false;}
private:
    friend class Owner;
    SelectedPacket()=default;
    // Only the original selected metadata is retained here; no duplicate
    // portable geometry or paint storage.
    Coast::SelectedCorridor mBinding;
    std::vector<Packet> mIntervals;
    Coast::Paint::MipChain mMarkings;
};

namespace Detail
{
struct Uvs
{
    std::array<std::vector<Pair>,3> value;
    double min_width=0,max_width=0;
    Asphalt::Binding asphaltView() const
    {return {1,"licensed-road-visual-material-source-binding",Asphalt::ROAD_ID,Json::COORDINATES,Asphalt::MATERIAL_ID,Asphalt::MANIFEST_PATH,Asphalt::UV_CONVENTION,Coast::RIBBON_SHA,Asphalt::MANIFEST_SHA,{2.1,2.1},1540,1538,min_width,max_width,value[0]};}
};
std::optional<Uvs> parse(std::string_view world_manifest,const std::array<std::vector<std::byte>,10>& bytes,
    const Json::Ribbon& ribbon,const Json::ShoulderPair& shoulders);
}
class Owner final
{
public:
    Owner(const Owner&)=delete;Owner& operator=(const Owner&)=delete;
    Owner(Owner&&) noexcept=default;Owner& operator=(Owner&&)=delete;
    static std::optional<Owner> decode(std::span<const std::byte> archive,const Coast::Owner& road);
    // material 0 asphalt,1 gravel; map 0 base RGB,1 GL +Y RGB,2 roughness L.
    std::optional<Coast::Integrity::SuppliedFile> encodedMap(std::size_t material,std::size_t map) const &;
    std::optional<Coast::Integrity::SuppliedFile> encodedMap(std::size_t,std::size_t) const &&=delete;
    std::optional<Packet> project(const Coast::Owner& road,const Snapshot& frame,std::size_t first,std::size_t count,std::size_t width,std::size_t height) const;
    std::optional<SelectedPacket> projectSelected(const Coast::Owner& road,const ForMeWorldFrame::Controller& controller,
        const ForMeWorldFrame::Attachment& attachment,std::uint64_t sequence,
        std::size_t section_budget,std::size_t interval_budget,std::size_t width,std::size_t height) const;
    static constexpr bool runtimeReady(){return false;}
private:
    struct Storage {Json::Ribbon ribbon;Detail::Uvs uv;std::array<std::vector<std::byte>,10> bytes;};
    explicit Owner(std::unique_ptr<Storage> s):mStorage(std::move(s)){}
    std::unique_ptr<Storage> mStorage;
};
}
