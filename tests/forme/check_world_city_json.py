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
parser.add_argument('--materials',type=Path)
args=parser.parse_args()
if bool(args.city)!=bool(args.details): parser.error('--city and --details must be supplied together')
if args.materials and not (args.city and args.details): parser.error('--materials requires --city and --details')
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
def full_material_fixture():
    m=copy.deepcopy(mass);d=copy.deepcopy(details);m['buildings']=[];d['buildings']=[]
    uses={'residential':'RESIDENTIAL','commercial':'COMMERCIAL','mixed-use':'MIXED','public':'PUBLIC','leisure':'LEISURE'}
    for i,(use,tag) in enumerate(uses.items()):
        b=copy.deepcopy(mass['buildings'][0]);g=copy.deepcopy(details['buildings'][0]);dx=40*i
        key=f'B{i+1:02}';a='FORME-BUILDING-CENTRAL-'+key+'-BLOCKOUT';ident=a+'@T0403:'+key
        b.update(key=key,asset_id=a,instance_id=ident,use=use)
        for k in (0,2): b['bounds_xy_m'][k]+=dx
        g.update(key=key,parent_asset_id=a,parent_instance_id=ident,use=use)
        for k in (0,3): g['parent_bounds_m'][k]+=dx
        for k in (0,2): g['expanded_bounds_xy_m'][k]+=dx
        b.update(mesh(g['parent_bounds_m']))
        for c in g['components']:
            c['component_id']=ident+'/'+c['component_key']
            if c['kind']!='roof-crown': c['material_id']='FORME-MAT-'+tag+'-ACCENT'
            for k in (0,3): c['bounds_m'][k]+=dx
            c.update(mesh(c['bounds_m']))
        m['buildings'].append(b);d['buildings'].append(g)
    m.update(building_count=5,vertex_count=40,triangle_count=60)
    mb=encoded(m);d.update(building_count=5,component_count=25,facade_panel_count=20,roof_crown_count=5,vertex_count=200,triangle_count=300,source_parent_sha256=sha(mb));db=encoded(d)
    palette={'FORME-MAT-'+tag+'-'+role:dict(base_color_linear_rgb=[.2,.3,.4],roughness=.8,metallic=0)
             for tag in uses.values() for role in ('WALL','ACCENT')}
    for name in ('FORME-MAT-CITY-BASE','FORME-MAT-CITY-ROOF','FORME-MAT-ROOF-CROWN-ACCENT'):
        palette[name]=dict(base_color_linear_rgb=[.2,.3,.4],roughness=.8,metallic=0)
    solids=[]
    def add(sid,parent,kind,geometry,mats):
        v=geometry['vertices'];lo=v[0];hi=v[6];faces=[]
        axes=(('bottom',0,1,1,-1),('roof',0,1,1,1),('south',0,1,2,1),('east',1,1,2,1),('north',0,-1,2,1),('west',1,-1,2,1))
        for i,(name,ua,us,va,vs) in enumerate(axes):
            indices=sorted(set(FACES[2*i]+FACES[2*i+1]))
            faces.append(dict(face=name,material_id=mats[i],triangle_indices=[2*i,2*i+1],vertex_indices=indices,
                              uv_m=[[v[k][ua]-lo[ua] if us==1 else hi[ua]-v[k][ua],v[k][va]-lo[va] if vs==1 else hi[va]-v[k][va]] for k in indices]))
        solids.append(dict(source_solid_id=sid,parent_instance_id=parent,kind=kind,faces=faces))
    for b,g in zip(m['buildings'],d['buildings']):
        ident=b['instance_id'];add(ident,ident,'mass',b,['FORME-MAT-CITY-BASE','FORME-MAT-CITY-ROOF']+['FORME-MAT-'+uses[b['use']]+'-WALL']*4)
        for c in g['components']: add(c['component_id'],ident,c['kind'],c,[c['material_id']]*6)
    mat=dict(META,classification='draft-city-material-uv-source-assignments',provenance='Original FORME untextured matte palette; no external assets.',
             uv_units='metres-per-face-local-origin',material_count=13,solid_count=30,face_count=180,triangle_count=360,face_corner_count=720,
             source_mass_sha256=sha(mb),source_details_sha256=sha(db),source_palette_sha256=D,terrain_sha256=D,source_inventory_sha256=D,materials=palette,solids=solids)
    return mb,db,mat
fixture=r'''
#include "formeworldcityjson.h"
#include "formeworldcitymesh.h"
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
    assert(argc==10);
    static_assert(!std::is_copy_constructible_v<MassDocument> && std::is_move_constructible_v<MassDocument>);
    static_assert(!std::is_copy_constructible_v<DetailsDocument> && std::is_move_constructible_v<DetailsDocument>);
    static_assert(!std::is_copy_constructible_v<MaterialsDocument> && std::is_move_constructible_v<MaterialsDocument>);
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
    if (mode=="valid-materials" || mode=="reject-materials" || mode=="reject-materials-frame")
    {
        auto materialText=read(argv[8]);auto current=*frame;
        if (mode=="reject-materials-frame") current.plan.selected.clear();
        auto material=decodeMaterials(materialText,*parent,*details,argv[9],current);
        if (mode!="valid-materials") {assert(!material);return 0;}
        assert(material && material->verifiedSourceSha256()==argv[9] && !material->runtimeReady());
        const auto before=ForMeWorldCityMesh::build(parent->view(),details->view(),material->view(),argv[3],argv[5],current);
        assert(before);materialText.assign(materialText.size(),'x');
        MaterialsDocument moved(std::move(*material));
        assert(!material->verifiedSourceSha256() && material->view().solids.empty());
        material.reset();parent.reset();details.reset();detailsText.assign(detailsText.size(),'x');
        const auto v=moved.view();assert(v.material_count==13 && v.solid_count==std::stoul(argv[6])+std::stoul(argv[7]));
        assert(v.solids[0].source_solid_id=="FORME-BUILDING-CENTRAL-B01-BLOCKOUT@T0403:B01" && v.solids[0].faces[0].material_id=="FORME-MAT-CITY-BASE");
        auto freshMass=decodeMass(read(argv[2]),argv[3]);assert(freshMass);
        auto freshDetails=decodeDetails(read(argv[4]),*freshMass,argv[5],current);assert(freshDetails);
        const auto after=ForMeWorldCityMesh::build(freshMass->view(),freshDetails->view(),v,argv[3],argv[5],current);
        assert(after && before->groups.size()==after->groups.size() && after->groups.size()==std::stoul(argv[6]));
        std::size_t faces=0,corners=0,indices=0;
        for (std::size_t g=0;g<after->groups.size();++g)
        {
            const auto& a=before->groups[g];const auto& b=after->groups[g];
            assert(a.parent_instance_id==b.parent_instance_id && a.batches.size()==b.batches.size());
            for (std::size_t i=0;i<b.batches.size();++i)
            {
                const auto& x=a.batches[i];const auto& y=b.batches[i];
                assert(x.material_index==y.material_index && x.positions==y.positions && x.normals==y.normals && x.tangents==y.tangents && x.uv_m==y.uv_m && x.indices==y.indices);
                faces+=y.faces.size();corners+=y.positions.size();indices+=y.indices.size();
            }
        }
        assert(faces==v.face_count && corners==v.face_corner_count && indices==3*v.triangle_count);
        std::cout << "PASS all three pinned owning inputs to CPU batches: " << v.solid_count << " solids / " << faces << " faces / " << corners << " corners\n";
        return 0;
    }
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
    def run(mode,m,d,mp=None,dp=None,n=1,c=5,materials_data=b'',mat_pin=None):
        a=work/'mass.json';b=work/'details.json';q=work/'materials.json';a.write_bytes(m);b.write_bytes(d);q.write_bytes(materials_data)
        subprocess.run([str(binary),mode,str(a),mp or sha(m),str(b),dp or sha(d),str(n),str(c),str(q),mat_pin or sha(materials_data)],check=True)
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
    fm,fd,mat=full_material_fixture();mb=encoded(mat)
    run('valid-materials',fm,fd,n=5,c=25,materials_data=mb)
    run('reject-materials-frame',fm,fd,n=5,c=25,materials_data=mb)
    run('reject-materials',fm,fd,n=5,c=25,materials_data=mb,mat_pin=D)
    run('reject-materials',fm,fd,n=5,c=25,materials_data=b' '*(2*1024*1024+1))
    run('reject-materials',fm,fd,n=5,c=25,materials_data=mb.replace(b'"face":"bottom"',b'"face":"bottom","\\u0066ace":"bottom"',1))
    for change in (lambda x:x.update(source_mass_sha256=D),lambda x:x.update(source_details_sha256=D),lambda x:x.update(solid_count=4161),
                   lambda x:x['materials']['FORME-MAT-CITY-BASE'].update(roughness=.1),lambda x:x['materials']['FORME-MAT-CITY-BASE'].update(extra=0),
                   lambda x:x['materials'].pop('FORME-MAT-CITY-BASE'),lambda x:x['solids'][0]['faces'][0]['triangle_indices'].__setitem__(0,1.0),
                   lambda x:x['solids'][0]['faces'][0]['vertex_indices'].__setitem__(0,8),lambda x:x['solids'][0]['faces'][0]['uv_m'][0].__setitem__(0,9),
                   lambda x:x['solids'].reverse()):
        bad=copy.deepcopy(mat);change(bad);run('reject-materials',fm,fd,n=5,c=25,materials_data=encoded(bad))
    print('PASS synthetic re-pinned material digest, palette, count, duplicate, integer, UV and ordering rejection')
    if args.city:
        real_mass=args.city.read_bytes();real_details=args.details.read_bytes()
        assert sha(real_mass)=='e31f2ad3da8330dcd5e71b7ccf19f5f535ecd47b1ed070e5aee21f407ff40f09'
        assert sha(real_details)=='6150a00ff52422ed3394a423d5527d05a6e3ff62cabeb1b3576ac9b69f13ac57'
        run('valid',real_mass,real_details,n=9,c=1165)
        if args.materials:
            raw_materials=args.materials.read_bytes()
            assert sha(raw_materials)=='e5ba17660b307527c3fd9e1b1e3b19c18a580a43473073426451008ec39ca15b'
            run('valid-materials',real_mass,real_details,n=9,c=1165,materials_data=raw_materials)
