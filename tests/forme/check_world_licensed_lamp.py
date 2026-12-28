#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""CPU source street-lamp projection; optional exact glTF/bin/placement fixture."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import subprocess
import tempfile

ROOT=Path(__file__).resolve().parents[2]
VIEW=ROOT/'indra/newview'
assert 'formeworldlicensedlamp.h' in (VIEW/'CMakeLists.txt').read_text()
p=argparse.ArgumentParser();p.add_argument('--asset-dir',type=Path);p.add_argument('--street-kit',type=Path);p.add_argument('--binding',type=Path);args=p.parse_args()
if any((args.asset_dir,args.street_kit,args.binding)) and not all((args.asset_dir,args.street_kit,args.binding)):p.error('all three artifact arguments required')
fixture=r'''
#include "formeworldlicensedlamp.h"
#include <cassert>
#include <iostream>
using namespace ForMeWorldLicensedLamp;
using ForMeWorldPackageIndex::Manifest;
using ForMeWorldPackageIndex::Spatial;
using ForMeWorldFrame::Controller;
using ForMeWorldFrame::Inputs;
void synthetic()
{
    assert((Detail::toEnu({1,2,3})==RenderPosition{1,-3,2}));
    assert((Detail::rotate(2,3,0)==std::array<double,2>{2,3}));
    assert((Detail::rotate(2,3,1)==std::array<double,2>{-3,2}));
    assert((Detail::rotate(2,3,2)==std::array<double,2>{-2,-3}));
    assert((Detail::rotate(2,3,3)==std::array<double,2>{3,-2}));
    Mesh m{};m.positions={{0,0,0},{1,0,0},{0,1,0}};m.uv={{0,0},{1,0},{0,1}};m.indices={0,1,2};
    assert(Detail::triangle(m,0));m.indices[2]=1;assert(!Detail::triangle(m,0));m.indices[2]=2;m.uv[2]={1,0};assert(!Detail::triangle(m,0));
    assert(!Detail::meshes(Geometry{},MANIFEST_SHA));
    std::cout << "PASS synthetic ENU and cardinal rotation, degenerate geometry/UV and absent asset rejection\n";
}
struct Fixture
{
    std::vector<std::string> strings;
    std::array<std::vector<RenderPosition>,PRIMITIVES> positions,normals;
    std::array<std::vector<UV>,PRIMITIVES> uv;
    std::array<std::vector<std::uint16_t>,PRIMITIVES> indices;
    std::array<Primitive,PRIMITIVES> primitives{};
    std::array<FallbackPlacement,PLACEMENTS> placements{};
    std::array<Replacement,REPLACEMENTS> replacements{};
    Geometry asset{};StreetParent parent{};Binding binding{};
    std::string_view token(){strings.emplace_back();assert(std::cin>>strings.back());return strings.back();}
    void read()
    {
        strings.reserve(200);
        for (std::size_t i=0;i<PRIMITIVES;++i)
        {
            auto& p=primitives[i];int blend=0,sided=0;std::size_t nv=0,ni=0;
            assert(std::cin>>p.material_index>>blend>>sided>>nv>>ni && nv==VCOUNTS[i] && ni==3*TCOUNTS[i]);
            p.alpha=blend?AlphaMode::Blend:AlphaMode::Opaque;p.double_sided=sided!=0;
            positions[i].resize(nv);normals[i].resize(nv);uv[i].resize(nv);indices[i].resize(ni);
            for (auto& v:positions[i]) for (auto& x:v) assert(std::cin>>x);
            for (auto& v:normals[i]) for (auto& x:v) assert(std::cin>>x);
            for (auto& v:uv[i]) for (auto& x:v) assert(std::cin>>x);
            for (auto& v:indices[i]) assert(std::cin>>v);
            p.positions=positions[i];p.normals=normals[i];p.uv=uv[i];p.indices=indices[i];
        }
        asset={ASSET,"CC0-1.0",MANIFEST_SHA,GLTF_SHA,BUFFER_SHA,primitives};
        parent={token(),token(),token(),token(),token(),token(),token(),token(),token(),placements};
        for (auto& p:placements)
        {
            p.id=token();p.asset_id=token();p.source_piece_id=token();
            for (auto& x:p.origin) assert(std::cin>>x);
            assert(std::cin>>p.quarter_turns_ccw);for (auto& x:p.bounds) assert(std::cin>>x);
        }
        assert(std::cin>>binding.schema_version);
        binding.classification=token();binding.world_id=token();binding.tile_id=token();binding.coordinate_system=token();
        binding.source_asset_manifest_path=token();binding.replacement_asset_id=token();
        binding.source_scope="visual authoring only; original lamp asset and original placements preserved as fallback; no runtime substitution or collision";
        binding.source_asset_manifest_sha256=token();binding.source_street_sha256=token();binding.source_promenades_sha256=token();
        binding.source_details_sha256=token();binding.source_mass_sha256=token();binding.source_inventory_sha256=token();binding.terrain_sha256=token();
        for (auto& row:binding.source_to_local_enu_transform_row_major) for (auto& v:row) assert(std::cin>>v);
        assert(std::cin>>binding.scale>>binding.geometry_vertex_count>>binding.geometry_triangle_count>>binding.replacement_count>>binding.preserved_other_instance_count>>
            binding.expanded_vertex_count>>binding.expanded_triangle_count>>binding.minimum_all_instance_pair_clearance);
        for (auto& p:replacements)
        {
            p.id=token();p.source_piece_id=token();p.fallback_asset_id=token();p.replacement_asset_id=token();assert(std::cin>>p.quarter_turns_ccw);
            for (auto& v:p.fallback_origin) assert(std::cin>>v);
            for (auto& v:p.replacement_origin) assert(std::cin>>v);
            for (auto& v:p.replacement_bounds) assert(std::cin>>v);
            assert(std::cin>>p.ground_anchor_delta>>p.terrain_min>>p.terrain_max>>p.terrain_grid_intersections>>p.path_clearance>>p.building_clearance>>p.draft_exclusion_clearance);
        }
        binding.replacements=replacements;std::string extra;assert(!(std::cin>>extra));
    }
};
int main(int argc,char**)
{
    synthetic();if (argc==1) return 0;assert(argc==2);
    Fixture s;s.read();
    Manifest m{1,"forme.world.base","FORME-WORLD-MAIN","0.1.0","source-bootstrap","metre","right-handed",{"east","north","up"},{0,0,0},"FORME_WORLD_LOCAL_ZERO",true,10000,
        "camera-relative-render-origin; preserve authoritative global coordinates",{0,0,0},{8192,8192,1200},{8192,8192,1200},{},{}};
    Spatial spatial{1,m.world_id,"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP",1024,{}};
    m.tiles.push_back({"T0403",3,4,{3072,4096},{1024,1024},"planned",std::nullopt});
    spatial.tiles.push_back({"T0403",3,4,Mass::BOUNDS,"planned",std::nullopt});
    const auto index=ForMeWorldPackageIndex::Index::build(m,spatial);assert(index);
    Controller controller;const auto owner=controller.attach("lamp",index->identity(),*index);assert(owner);
    Inputs request{{3400,4400,200},{0,0},0,0,0,1,{}};
    assert(controller.update(*owner,1,request));const auto frame=controller.snapshot();assert(frame);
    auto packet=project(s.asset,s.parent,s.binding,MANIFEST_SHA,STREET_SHA,*frame);
    assert(packet && matchesFrame(*packet,*frame) && !packet->runtimeReady() && packet->fallbacks.size()==28 && packet->instances.size()==12);
    std::size_t nv=0,nt=0;
    for (std::size_t i=0;i<PRIMITIVES;++i)
    {
        const auto& mesh=packet->meshes[i];const auto& source=s.primitives[i];
        assert(mesh.material_index==source.material_index && mesh.alpha==source.alpha && mesh.double_sided==source.double_sided && mesh.indices==s.indices[i] && mesh.uv==s.uv[i]);
        for (std::size_t j=0;j<mesh.positions.size();++j)
        {
            const auto& p=source.positions[j];const auto& n=source.normals[j];
            assert((mesh.positions[j]==RenderPosition{p[0],-p[2],p[1]} && mesh.normals[j]==RenderPosition{n[0],-n[2],n[1]}));
        }
        nv+=mesh.positions.size();nt+=mesh.indices.size()/3;
    }
    assert(nv==17664 && nt==30610);
    packet->meshes[0].material_index=1;assert(!matchesFrame(*packet,*frame));packet->meshes[0].material_index=0;
    for (std::size_t i=0;i<PLACEMENTS;++i)
    {
        const auto& p=packet->fallbacks[i];const auto& a=s.placements[i];
        assert(p.id==a.id && p.asset_id==a.asset_id && p.source_piece_id==a.source_piece_id && p.origin==a.origin && p.quarter_turns_ccw==a.quarter_turns_ccw && p.bounds==a.bounds);
    }
    for (std::size_t i=0;i<REPLACEMENTS;++i)
    {
        const auto& p=packet->instances[i];const auto& a=s.replacements[i];
        assert(p.id==a.id && p.source_piece_id==a.source_piece_id && p.quarter_turns_ccw==a.quarter_turns_ccw && p.global_origin==a.replacement_origin && p.global_bounds==a.replacement_bounds);
        assert(p.render_origin==*ForMeWorldCoordinates::toRenderLocal(a.replacement_origin,frame->origin.render_origin));
    }
    auto wrong=s.binding;wrong.source_asset_manifest_sha256="bad";assert(!project(s.asset,s.parent,wrong,MANIFEST_SHA,STREET_SHA,*frame));
    auto repl=s.replacements;wrong=s.binding;wrong.replacements=repl;repl[0].fallback_origin[2]+=1;assert(!project(s.asset,s.parent,wrong,MANIFEST_SHA,STREET_SHA,*frame));
    repl=s.replacements;repl[0].quarter_turns_ccw=(repl[0].quarter_turns_ccw+1)%4;assert(!project(s.asset,s.parent,wrong,MANIFEST_SHA,STREET_SHA,*frame));
    repl=s.replacements;repl[0].replacement_bounds[0]+=.01;assert(!project(s.asset,s.parent,wrong,MANIFEST_SHA,STREET_SHA,*frame));
    auto badAsset=s.asset;auto prim=s.primitives;badAsset.primitives=prim;auto indices=s.indices[0];indices[0]=65535;prim[0].indices=indices;
    assert(!project(badAsset,s.parent,s.binding,MANIFEST_SHA,STREET_SHA,*frame));
    prim=s.primitives;prim[1].alpha=AlphaMode::Opaque;assert(!project(badAsset,s.parent,s.binding,MANIFEST_SHA,STREET_SHA,*frame));
    auto missing=*frame;missing.plan.selected.clear();assert(!project(s.asset,s.parent,s.binding,MANIFEST_SHA,STREET_SHA,missing));
    auto collapsed=*frame;collapsed.origin.render_origin={1e20,1e20,1e20};assert(!project(s.asset,s.parent,s.binding,MANIFEST_SHA,STREET_SHA,collapsed));
    request.camera={15000,4400,200};request.enter_radius=20000;request.exit_radius=20000;assert(controller.update(*owner,2,request));
    const auto next=controller.snapshot();assert(next && !matchesFrame(*packet,*next));
    auto rebased=project(s.asset,s.parent,s.binding,MANIFEST_SHA,STREET_SHA,*next);assert(rebased && matchesFrame(*rebased,*next));
    for (std::size_t i=0;i<PRIMITIVES;++i) assert(rebased->meshes[i].positions==packet->meshes[i].positions && rebased->meshes[i].normals==packet->meshes[i].normals && rebased->meshes[i].uv==packet->meshes[i].uv && rebased->meshes[i].indices==packet->meshes[i].indices);
    assert(rebased->instances[0].render_origin!=packet->instances[0].render_origin);
    std::cout << "PASS exact licensed lamp: 3 reusable primitives /17664 vertices /30610 triangles, 12 replacement bindings, 28 fallback records, selected frame and rebase\n";
}
'''
with tempfile.TemporaryDirectory() as work:
    work=Path(work);cpp=work/'lamp.cpp';binary=work/'lamp';cpp.write_text(fixture,encoding='utf-8')
    subprocess.run(['c++','-std=c++20','-O2','-Wall','-Wextra','-Werror','-I',str(VIEW),str(cpp),'-o',str(binary)],check=True)
    if not args.asset_dir:
        subprocess.run([str(binary)],check=True)
    else:
        root=args.asset_dir
        def pinned(path,sha):
            b=path.read_bytes();assert hashlib.sha256(b).hexdigest()==sha;return b
        manifest=json.loads(pinned(root/'asset.manifest.json','7d002041f2ecd2303ece4c08653488e577a1e61a1349bfd3ab84fe1b0bce02e1'))
        gltf=json.loads(pinned(root/'street_lamp_01.gltf','2b05b970492f9e93794f50b1fe3686552366a9dafeba810b2da3819f909df279'))
        raw=pinned(root/'street_lamp_01.bin','c283db9b6d95835d9e8fc1692829acadcb21a0623b2daaa7231cec1440488401')
        street=json.loads(pinned(args.street_kit,'60f67f6c7e2e2b3bea83c101e39bf6d5fe4486063ba1f3701575c05154f16414'))
        binding=json.loads(pinned(args.binding,'e11bdb4339f64eb5affc449b5652551638a9f7558f119c5f0f53f61c4880e5dd'))
        assert manifest['asset_id']=='FORME-STREET-ASSET-POLYHAVEN-LAMP-01' and manifest['license']=='CC0-1.0'
        assert manifest['local_enu_transform_row_major']==[[1,0,0],[0,0,-1],[0,1,0]] and manifest['scale']==1
        assert gltf['buffers']==[{'byteLength':748908,'uri':'street_lamp_01.bin'}] and len(raw)==748908
        assert gltf['nodes']==[{'mesh':0,'name':'street_lamp_01'}] and gltf['scenes']==[{'name':'Scene','nodes':[0]}] and gltf['scene']==0
        assert len(gltf['meshes'])==1 and len(gltf['materials'])==3 and len(gltf['meshes'][0]['primitives'])==3
        tokens=[]
        def add(*values):tokens.extend(str(v) if isinstance(v,str) else repr(v) for v in values)
        def accessor(i,kind,ctype,fmt,count):
            a=gltf['accessors'][i];v=gltf['bufferViews'][a['bufferView']]
            assert a['componentType']==ctype and a['type']==kind and a['count']==count and a.get('byteOffset',0)==0
            assert 'sparse' not in a and not a.get('normalized',False) and v['buffer']==0 and 'byteStride' not in v
            start=v['byteOffset'];length=v['byteLength'];assert start>=0 and length==struct.calcsize(fmt)*count and start+length<=len(raw)
            result=list(struct.iter_unpack(fmt,raw[start:start+length]));assert len(result)==count;return result
        for i,(primitive,nv,nt) in enumerate(zip(gltf['meshes'][0]['primitives'],(17260,256,148),(30050,336,224))):
            assert primitive['material']==i and primitive.get('mode',4)==4
            mat=gltf['materials'][i];assert mat['doubleSided'] and mat.get('alphaMode','OPAQUE')==('BLEND' if i==1 else 'OPAQUE')
            attrs=primitive['attributes'];assert set(attrs)=={'POSITION','NORMAL','TEXCOORD_0'}
            add(i,int(i==1),1,nv,3*nt)
            for rows in (accessor(attrs['POSITION'],'VEC3',5126,'<fff',nv),accessor(attrs['NORMAL'],'VEC3',5126,'<fff',nv),
                         accessor(attrs['TEXCOORD_0'],'VEC2',5126,'<ff',nv),accessor(primitive['indices'],'SCALAR',5123,'<H',3*nt)):
                for row in rows:add(*row)
        assert street['instance_count']==len(street['instances'])==28
        add(*(street[k] for k in ('classification','world_id','tile_id','coordinate_system','source_mass_sha256','source_details_sha256','source_promenades_sha256','source_inventory_sha256','terrain_sha256')))
        for row in street['instances']:
            add(row['instance_id'],row['asset_id'],row['source_piece_id'],*row['origin_m'],row['quarter_turns_ccw'],*row['bounds_xy_m'])
        assert binding['source_scope']=='visual authoring only; original lamp asset and original placements preserved as fallback; no runtime substitution or collision'
        assert len(binding['replacements'])==12
        add(binding['schema_version'],*(binding[k] for k in ('classification','world_id','tile_id','coordinate_system','source_asset_manifest_path','replacement_asset_id',
            'source_asset_manifest_sha256','source_street_sha256','source_promenades_sha256','source_details_sha256','source_mass_sha256','source_inventory_sha256','terrain_sha256')))
        for row in binding['source_to_local_enu_transform_row_major']:add(*row)
        add(*(binding[k] for k in ('scale','geometry_vertex_count','geometry_triangle_count','replacement_count','preserved_other_instance_count','expanded_vertex_count','expanded_triangle_count','minimum_all_instance_pair_clearance_m')))
        for row in binding['replacements']:
            add(row['instance_id'],row['source_piece_id'],row['fallback_asset_id'],row['replacement_visual_asset_id'],row['quarter_turns_ccw'],*row['fallback_origin_m'],
                *row['replacement_origin_m'],*row['replacement_bounds_xy_m'],row['ground_anchor_delta_m'],row['terrain_min_m'],row['terrain_max_m'],row['terrain_grid_intersections'],
                row['path_clearance_m'],row['building_clearance_m'],row['draft_exclusion_clearance_m'])
        subprocess.run([str(binary),'actual'],input=' '.join(tokens),text=True,check=True)
