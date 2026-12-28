/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "linden_common.h"
#include "../formeworldpavementnative.h"
#include "lltut.h"
#include <type_traits>
#include <utility>

namespace
{
namespace Native=ForMeWorldPavementNative;
namespace M=ForMeWorldPavementMips;
namespace Pav=ForMeWorldPedestrianPavement;
namespace Mass=ForMeWorldCityProjection;
using ForMeWorldPackageIndex::Manifest;
using ForMeWorldPackageIndex::Spatial;
using ForMeWorldPackageIndex::Index;
using ForMeWorldFrame::Controller;
using ForMeWorldFrame::Inputs;
std::optional<Index> grid()
{
    Manifest m{1,"forme.world.base","FORME-WORLD-MAIN","0.1.0","source-bootstrap","metre","right-handed",
        {"east","north","up"},{0,0,0},"FORME_WORLD_LOCAL_ZERO",true,10000,
        "camera-relative-render-origin; preserve authoritative global coordinates",
        {0,0,-100},{8192,8192,1200},{8192,8192,1300},{},{}};
    Spatial s{1,m.world_id,"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP",1024,{}};
    m.tiles.push_back({"T0403",3,4,{3072,4096},{1024,1024},"planned",std::nullopt});
    s.tiles.push_back({"T0403",3,4,Mass::BOUNDS,"planned",std::nullopt});
    return Index::build(m,s);
}
Pav::Packet shape(const Pav::Snapshot& frame)
{
    // Metadata/shape association fixture only, NOT authored source geometry.
    constexpr std::array<std::string_view,25> suffixes{"APP-B01","APP-B02","APP-B03","APP-B04","APP-B05","APP-B06","APP-B07","APP-B08","APP-B09",
        "H01-01","H01-02","H01-03","H01-V01","H01-V02","H02-01","H02-02","H02-03","H02-V01","H02-V02","V01-01","V01-02","V01-03","V02-01","V02-02","V02-03"};
    constexpr std::array<std::size_t,25> vertices{282,252,306,324,276,336,318,330,306,1104,1344,1152,64,64,1104,1344,1152,64,64,1016,1232,1056,1016,1232,1056};
    constexpr std::array<std::size_t,25> triangles{460,410,500,530,450,550,520,540,500,1918,2338,2002,98,98,1918,2338,2002,98,98,1764,2142,1834,1764,2142,1834};
    Pav::Packet p{};p.material_id=Pav::MATERIAL_ID;p.material_manifest_path=Pav::MANIFEST_PATH;
    p.source_promenade_sha256=Pav::PROMENADE_SHA;p.source_material_manifest_sha256=Pav::MANIFEST_SHA;
    p.texture_repeat_m={Pav::REPEAT,Pav::REPEAT};p.uv_anchor_xy_m=Pav::ANCHOR;
    p.geometry.binding={frame.identity,frame.origin.attachment,frame.origin.frame_sequence,frame.origin.origin_generation,
        frame.origin.render_origin,std::string(Mass::TILE),Mass::BOUNDS,{}};
    for (std::size_t i=0;i<suffixes.size();++i)
    {
        std::string id=std::string(Pav::Ped::PREFIX)+std::string(suffixes[i]);Pav::Ped::Mesh mesh{};mesh.id=id;
        mesh.positions.resize(vertices[i]);mesh.tile_uv_m.resize(vertices[i]);mesh.indices.resize(3*triangles[i]);
        p.geometry.pieces.push_back(std::move(mesh));p.pieces.push_back({std::move(id),std::vector<Pav::RenderUV>(vertices[i])});
    }
    return p;
}
}
namespace tut
{
struct world_pavement_native_data {};
typedef test_group<world_pavement_native_data> world_pavement_native_t;
typedef world_pavement_native_t::object world_pavement_native_object_t;
world_pavement_native_t world_pavement_native_tests("ForMeWorldPavementNative");
template<> template<>
void world_pavement_native_object_t::test<1>()
{
    static_assert(!std::is_copy_constructible_v<Native::Stage> && std::is_move_constructible_v<Native::Stage>);
    const auto index=grid();ensure("pavement index",index.has_value());
    Controller controller,other;
    const auto owner=controller.attach("pavement-native",index->identity(),*index),foreign=other.attach("pavement-native",index->identity(),*index);
    ensure("pavement owner",owner.has_value() && foreign.has_value());
    Inputs request{{3400,4400,200},{0,0},0,0,0,1,{}};
    ensure("pavement frames",controller.update(*owner,1,request) && other.update(*foreign,1,request));
    const auto frame=controller.snapshot(),foreign_frame=other.snapshot();ensure("pavement snapshots",frame.has_value() && foreign_frame.has_value());
    auto pavement=shape(*frame);ensure("typed shape only",Pav::matchesFrame(pavement,*frame));
    std::vector<std::uint8_t> base(3*M::PIXELS),normal(3*M::PIXELS),rough(M::PIXELS);
    for (std::size_t i=0;i<M::PIXELS;++i)
    {
        const std::uint8_t v=i%2?255:0;
        for (std::size_t k=0;k<3;++k) base[3*i+k]=v;
        normal[3*i]=i%2?204:51;normal[3*i+1]=128;normal[3*i+2]=230;rough[i]=v;
    }
    const M::Input pixels{Pav::MATERIAL_ID,Pav::MANIFEST_SHA,M::BASE_PNG_SHA,M::NORMAL_PNG_SHA,M::ROUGHNESS_PNG_SHA,
        M::SIDE,M::SIDE,base,normal,rough};
    const auto reference=M::build(pixels,Pav::MANIFEST_SHA);auto stage=Native::Stage::build(pixels,pavement,*frame);
    ensure("native pavement stage",reference.has_value() && stage.has_value());
    ensure("native association",stage->matchesPavement(pavement,*frame) && stage->matchesFrame(*frame) && !stage->matchesFrame(*foreign_frame) &&
        !stage->runtimeReady() && stage->levels()==11 && stage->pieces().size()==25 && stage->sourcePins().promenade_sha256==Pav::PROMENADE_SHA);
    ensure("native invalid selector",!stage->image(Native::Map::BaseSrgb,11) && !stage->image(static_cast<Native::Map>(99),0));
    for (std::size_t i=0;i<stage->pieces().size();++i)
        ensure("native metadata only",stage->pieces()[i].id==pavement.pieces[i].piece_id &&
            stage->pieces()[i].vertex_count==pavement.geometry.pieces[i].positions.size() &&
            stage->pieces()[i].triangle_count==pavement.geometry.pieces[i].indices.size()/3);
    std::fill(base.begin(),base.end(),17);std::fill(normal.begin(),normal.end(),128);std::fill(rough.begin(),rough.end(),19);
    constexpr std::array maps{Native::Map::BaseSrgb,Native::Map::NormalGl,Native::Map::RoughnessLinear};
    std::size_t total=0;
    for (std::size_t i=0;i<stage->levels();++i)
    {
        const auto& level=reference->levels[i];
        const std::array<const std::vector<std::uint8_t>*,3> expected{&level.base_srgb,&level.normal_gl,&level.roughness_linear};
        for (std::size_t k=0;k<maps.size();++k)
        {
            const auto* image=stage->image(maps[k],i);ensure("native owned image",image!=nullptr);
            LLImageDataSharedLock lock(image);
            ensure("native exact RGB/RGB/L bytes",image->getWidth()==level.width && image->getHeight()==level.height &&
                image->getComponents()==(k==2?1:3) && image->getDataSize()==static_cast<S32>(expected[k]->size()) &&
                image->getData() && std::equal(expected[k]->begin(),expected[k]->end(),image->getData()));
            total+=static_cast<std::size_t>(image->getDataSize());
        }
    }
    ensure("native byte budget",total==Native::Stage::MAX_NATIVE_BYTES);
    ensure("native invalid normal source",!Native::Stage::build(pixels,pavement,*frame));
    auto bad=pavement;bad.texture_repeat_m[0]++;ensure("native wrong phase",!stage->matchesPavement(bad,*frame));
    bad=pavement;bad.pieces[0].piece_id="wrong";ensure("native wrong ID",!Native::Stage::build(pixels,bad,*frame));
    bad=pavement;bad.geometry.pieces[0].indices.resize(bad.geometry.pieces[0].indices.size()+3);
    bad.geometry.pieces[1].indices.resize(bad.geometry.pieces[1].indices.size()-3);
    ensure("native mismatched piece shape",Pav::matchesFrame(bad,*frame) && !stage->matchesPavement(bad,*frame));
    const auto* first=stage->image(Native::Map::BaseSrgb,0);Native::Stage moved(std::move(*stage));
    ensure("native move ownership",!stage->levels() && stage->pieces().empty() && !stage->image(Native::Map::BaseSrgb,0) &&
        !stage->matchesFrame(*frame) && moved.image(Native::Map::BaseSrgb,0)==first && first->getNumRefs()==1 && moved.matchesPavement(pavement,*frame));
    auto rebased=*frame;rebased.origin.frame_sequence++;rebased.origin.origin_generation++;rebased.origin.render_origin={-6000,13000,200};
    ensure("native stale frame",!moved.matchesFrame(rebased) && !moved.matchesPavement(shape(rebased),rebased));
}
}
