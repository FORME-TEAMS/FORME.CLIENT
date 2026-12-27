#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Strict supplied city JSON and byte pins; requires installed Boost.JSON 1.90."""
import argparse
import copy
import hashlib
import json
import os
from pathlib import Path
import subprocess
import tempfile

ROOT=Path(__file__).resolve().parents[2]
VIEW=ROOT/'indra/newview'
assert 'formeworldcityjson.h' in (VIEW/'CMakeLists.txt').read_text()
parser=argparse.ArgumentParser()
parser.add_argument('--city',type=Path)
parser.add_argument('--details',type=Path)
args=parser.parse_args()
if bool(args.city)!=bool(args.details): parser.error('--city and --details must be supplied together')
D='a'*64
FACES=[[0,2,1],[0,3,2],[4,5,6],[4,6,7],[0,1,5],[0,5,4],[1,2,6],[1,6,5],[2,3,7],[2,7,6],[3,0,4],[3,4,7]]
PATHS=('source-assets/buildings/central-city-T0403-blockout.json','world/region-index/planning-tiles.csv',
       'world/roads-and-transport/road-network-draft.geojson','world/hydrology/river-network-draft.geojson',
       'world/hydrology/inland-waterbodies-draft.geojson','source-assets/terrain/generate_world_tile.py')
META=dict(schema_version=1,world_id='FORME-WORLD-MAIN',tile_id='T0403',coordinate_system='FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP')
def mesh(b):
    x,y,z,X,Y,Z=b
    return dict(vertices=[[a,c,h] for h in (z,Z) for a,c in ((x,y),(X,y),(X,Y),(x,Y))],triangles=FACES)
def encoded(value): return json.dumps(value,ensure_ascii=True,separators=(',',':'),sort_keys=True).encode()
def sha(data): return hashlib.sha256(data).hexdigest()
asset='FORME-BUILDING-CENTRAL-B01-BLOCKOUT'; instance=asset+'@T0403:B01'
box=[3300,4400,100,3320,4420,122]
mass=dict(META,classification='draft-city-massing-source-geometry',provenance='Original FORME authoring; procedural volume-only study, no external assets.',
          building_count=1,vertex_count=8,triangle_count=12,source_sha256=dict.fromkeys(PATHS,D),source_inventory_sha256=D,
          terrain_sha256=D,terrain_samples_per_axis=1024,authoring_exclusion_margin_m=8,
          buildings=[dict(key='B01',asset_id=asset,instance_id=instance,use='residential',bounds_xy_m=[3300,4400,3320,4420],
                          authored_mass_height_m=20,terrain_min_m=100,terrain_max_m=102,terrain_grid_intersections=100,
                          draft_exclusion_distance_m=10,base_z_m=100,roof_z_m=122,**mesh(box))])
mass_bytes=encoded(mass)
components=[]
for side,b in [('south',[3302,4399.9,104,3304,4400,106]),('east',[3320,4402,104,3320.1,4404,106]),
               ('north',[3302,4420,104,3304,4420.1,106]),('west',[3299.9,4402,104,3300,4404,106]),
               ('roof',[3305,4405,122,3315,4415,124])]:
    key=side+'-r01-b01' if side!='roof' else 'roof-crown'
    components.append(dict(component_key=key,component_id=instance+'/'+key,kind='roof-crown' if side=='roof' else 'facade-panel',
                           anchor_face=side,material_id='FORME-MAT-ROOF-CROWN-ACCENT' if side=='roof' else 'FORME-MAT-RESIDENTIAL-ACCENT',
                           bounds_m=b,**mesh(b)))
details=dict(META,classification='draft-city-decorative-detail-source-geometry',provenance='Original FORME decorative source massing details; no external assets.',
             source_parent_sha256=sha(mass_bytes),source_style_sha256=D,terrain_sha256=D,source_inventory_sha256=D,building_count=1,
             component_count=5,facade_panel_count=4,roof_crown_count=1,vertex_count=40,triangle_count=60,
             buildings=[dict(parent_asset_id=asset,parent_instance_id=instance,key='B01',use='residential',parent_bounds_m=box,
                             expanded_bounds_xy_m=[3299.9,4399.9,3320.1,4420.1],component_count=5,components=components)])
details_bytes=encoded(details)
fixture=r'''
#include "formeworldcityjson.h"
#include <boost/json/src.hpp>
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <type_traits>
using namespace ForMeWorldCityJson;
using ForMeWorldPackageIndex::Manifest;
using ForMeWorldPackageIndex::Spatial;
using ForMeWorldFrame::Controller;
using ForMeWorldFrame::Inputs;
std::string read(const char* path)
{
    std::ifstream in(path,std::ios::binary);assert(in);
    return {std::istreambuf_iterator<char>(in),std::istreambuf_iterator<char>()};
}
int main(int argc,char** argv)
{
    assert(argc==8);
    static_assert(!std::is_copy_constructible_v<MassDocument> && std::is_move_constructible_v<MassDocument>);
    static_assert(!std::is_copy_constructible_v<DetailsDocument> && std::is_move_constructible_v<DetailsDocument>);
    const std::string mode=argv[1];auto massText=read(argv[2]);auto detailsText=read(argv[4]);
    auto mass=decodeMass(massText,argv[3]);
    if (mode=="reject-mass") {assert(!mass);return 0;}
    assert(mass && mass->verifiedSourceSha256()==argv[3] && Mass::valid(mass->view()) && !mass->runtimeReady());
    massText.assign(massText.size(),'x');
    auto parent=std::optional<MassDocument>{std::move(*mass)};
    assert(!mass->verifiedSourceSha256() && mass->view().buildings.empty());mass.reset();
    assert(Mass::valid(parent->view()));
    Manifest m{1,"forme.world.base","FORME-WORLD-MAIN","0.1.0","source-bootstrap","metre","right-handed",
        {"east","north","up"},{0,0,0},"FORME_WORLD_LOCAL_ZERO",true,10000,
        "camera-relative-render-origin; preserve authoritative global coordinates",{0,0,0},{8192,8192,1200},{8192,8192,1200},{},{}};
    Spatial s{1,m.world_id,"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP",1024,{}};
    m.tiles.push_back({"T0403",3,4,{3072,4096},{1024,1024},"planned",std::nullopt});
    s.tiles.push_back({"T0403",3,4,Mass::BOUNDS,"planned",std::nullopt});
    const auto index=ForMeWorldPackageIndex::Index::build(m,s);assert(index);
    Controller controller;const auto owner=controller.attach("city-json",index->identity(),*index);assert(owner);
    Inputs request{{3400,4400,200},{0,0},0,0,0,1,{}};
    assert(controller.update(*owner,1,request));auto frame=controller.snapshot();assert(frame);
    if (mode=="reject-frame") frame->plan.selected.clear();
    auto details=decodeDetails(detailsText,*parent,argv[5],*frame);
    if (mode=="reject-details" || mode=="reject-frame") {assert(!details);return 0;}
    assert(details && details->verifiedSourceSha256()==argv[5] && !details->runtimeReady());
    const auto before=Details::project(parent->view(),details->view(),argv[3],*frame);assert(before);
    detailsText.assign(detailsText.size(),'x');DetailsDocument moved(std::move(*details));
    assert(!details->verifiedSourceSha256() && details->view().buildings.empty());details.reset();parent.reset();
    auto v=moved.view();assert(v.building_count==std::stoul(argv[6]) && v.component_count==std::stoul(argv[7]));
    assert(v.buildings[0].parent_instance_id=="FORME-BUILDING-CENTRAL-B01-BLOCKOUT@T0403:B01" &&
        v.buildings[0].components[0].id.starts_with(v.buildings[0].parent_instance_id));
    auto fresh=decodeMass(read(argv[2]),argv[3]);assert(fresh);
    const auto after=Details::project(fresh->view(),moved.view(),argv[3],*frame);assert(after && before->groups.size()==after->groups.size());
    for (std::size_t g=0;g<after->groups.size();++g)
    {
        assert(before->groups[g].parent_instance_id==after->groups[g].parent_instance_id && before->groups[g].components.size()==after->groups[g].components.size());
        for (std::size_t i=0;i<after->groups[g].components.size();++i)
            assert(before->groups[g].components[i].id==after->groups[g].components[i].id && before->groups[g].components[i].positions==after->groups[g].components[i].positions);
    }
    std::cout << "PASS exact city byte pins, strict owning decode and typed projection " << v.building_count << " buildings / " << v.component_count << " details\n";
}
'''
with tempfile.TemporaryDirectory() as work:
    work=Path(work);cpp=work/'city_json.cpp';binary=work/'city_json';cpp.write_text(fixture,encoding='utf-8')
    command=['c++','-std=c++20','-Wall','-Wextra','-Werror','-I',str(VIEW)]
    if os.environ.get('BOOST_INCLUDE_DIR'): command.extend(['-isystem',os.environ['BOOST_INCLUDE_DIR']])
    subprocess.run(command+[str(cpp),str(VIEW/'formeworldpackagejson.cpp'),str(VIEW/'formeworldpackageintegrity.cpp'),'-lcrypto','-o',str(binary)],check=True)
    def run(mode,m,d,mp=None,dp=None,n=1,c=5):
        a=work/'mass.json';b=work/'details.json';a.write_bytes(m);b.write_bytes(d)
        subprocess.run([str(binary),mode,str(a),mp or sha(m),str(b),dp or sha(d),str(n),str(c)],check=True)
    run('valid',mass_bytes,details_bytes)
    run('reject-frame',mass_bytes,details_bytes)
    run('reject-mass',mass_bytes,details_bytes,mp=D)
    run('reject-details',mass_bytes,details_bytes,dp=D)
    run('reject-mass',b' '*(2*1024*1024+1),details_bytes)
    run('reject-details',mass_bytes,b' '*(2*1024*1024+1))
    run('reject-mass',mass_bytes.replace(b'"schema_version":1',b'"schema_version":1,"\\u0073chema_version":1',1),details_bytes)
    run('reject-mass',mass_bytes.replace(b'"key":"B01"',b'"key":"B01","key":"B01"',1),details_bytes)
    run('reject-details',mass_bytes,details_bytes.replace(b'"component_key":',b'"component_key":"wrong","component_key":',1))
    for change in (lambda x:x.update(schema_version=1.0),lambda x:x.update(unknown=0),lambda x:x.pop('source_sha256'),
                   lambda x:x['buildings'][0]['triangles'][0].reverse(),lambda x:x['buildings'][0].update(terrain_grid_intersections=True),
                   lambda x:x.update(building_count=65),lambda x:x.update(terrain_samples_per_axis=1e999)):
        bad=copy.deepcopy(mass);change(bad);run('reject-mass',encoded(bad),details_bytes)
    for change in (lambda x:x.update(source_parent_sha256=D),lambda x:x.update(component_count=4),lambda x:x.update(component_count=4097),
                   lambda x:x['buildings'][0].update(component_count=501),lambda x:x['buildings'][0]['components'][0].update(anchor_face='east'),
                   lambda x:x['buildings'][0]['components'][0].update(extra=0),lambda x:x['buildings'][0]['components'][0].update(material_id='wrong')):
        bad=copy.deepcopy(details);change(bad);run('reject-details',mass_bytes,encoded(bad))
    print('PASS synthetic re-pinned duplicate, type, unknown-field, topology, pin, limits and frame rejection')
    if args.city:
        real_mass=args.city.read_bytes();real_details=args.details.read_bytes()
        assert sha(real_mass)=='e31f2ad3da8330dcd5e71b7ccf19f5f535ecd47b1ed070e5aee21f407ff40f09'
        assert sha(real_details)=='6150a00ff52422ed3394a423d5527d05a6e3ff62cabeb1b3576ac9b69f13ac57'
        run('valid',real_mass,real_details,n=9,c=1165)
