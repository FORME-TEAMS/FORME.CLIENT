#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Independent offline source contract model, not the native Boost.JSON decoder."""
import argparse
import hashlib
import json
import math
from pathlib import Path
import re
import subprocess
import tempfile

ROOT=Path(__file__).resolve().parents[2]
VIEW=ROOT/"indra/newview"
MAX_BYTES=4*1024*1024


def unique(items):
    result={}
    for key,value in items:
        if key in result:
            raise ValueError("duplicate key")
        result[key]=value
    return result


def finite(value):
    assert type(value) in (int,float) and math.isfinite(value)
    assert type(value) is not int or abs(value)<=2**53
    return float(value)


def integer(value,maximum):
    assert type(value) is int and 0<=value<=maximum
    return value


def keys(obj,expected):
    assert type(obj) is dict and set(obj)==set(expected.split())


def point(value):
    assert type(value) is list and len(value)==3
    x,y,z=map(finite,value)
    assert 0<=x<=8192 and 0<=y<=8192 and 0<=z<=1200
    return x,y,z


def cross(a,b,c):
    return (b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0])


def close(a,b):
    return math.isclose(a,b,abs_tol=1e-9,rel_tol=1e-12)


def source_model(text,expected=None):
    if not 0<len(text)<=MAX_BYTES:
        raise ValueError("byte limit")
    if expected is not None and hashlib.sha256(text).hexdigest()!=expected:
        raise ValueError("pin mismatch")
    def invalid_constant(value):
        raise ValueError(value)
    d=json.loads(text.decode("utf-8"),object_pairs_hook=unique,parse_constant=invalid_constant)
    keys(d,"schema_version classification coordinate_system road_id corridor_width_m miter_limit uv_convention source_vertices stations source_profile_sha256 source_axis_sha256 source_sha256 terrain_generator_sha256 authoring_max_grade_percent authoring_max_offset_m vertices triangles projected_area_m2 horizontal_length_m section_count")
    assert integer(d["schema_version"],1)==1 and d["classification"]=="draft-road-ribbon-source-geometry"
    assert d["coordinate_system"]=="FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP" and d["road_id"]=="ROAD-COAST-01"
    assert d["uv_convention"]=="U 0 left / 1 right; V horizontal chainage metres"
    assert [finite(d[k]) for k in ("corridor_width_m","miter_limit","authoring_max_grade_percent","authoring_max_offset_m")]==[26,2,8,20]
    assert all(type(d[k]) is str and re.fullmatch("[0-9a-f]{64}",d[k]) for k in ("source_profile_sha256","source_axis_sha256","source_sha256","terrain_generator_sha256"))
    sources,stations,vertices,faces=(d[k] for k in ("source_vertices","stations","vertices","triangles"))
    assert all(type(x) is list for x in (sources,stations,vertices,faces))
    assert 2<=len(sources)<=len(stations)<=2048 and len(vertices)==2*len(stations) and len(faces)==len(vertices)-2
    assert integer(d["section_count"],2047)==len(stations)-1
    sources=list(map(point,sources))
    positions,uvs=[],[]
    for i,vertex in enumerate(vertices):
        keys(vertex,"position_m uv")
        positions.append(point(vertex["position_m"]))
        assert type(vertex["uv"]) is list and len(vertex["uv"])==2
        u,v=map(finite,vertex["uv"])
        assert u==i%2 and 0<=v<=20000
        uvs.append((u,v))
    seen=[];prior=None
    for i,station in enumerate(stations):
        keys(station,"x_m y_m source_z_m terrain_z_m chainage_m terrain_grade_percent source_vertex_index design_z_m design_grade_percent design_offset_m earthwork terrain_grade_exceeds_design_limit needs_authored_resolution")
        centre=point([station[k] for k in ("x_m","y_m","design_z_m")])
        source_z,terrain,chainage,offset=map(finite,[station[k] for k in ("source_z_m","terrain_z_m","chainage_m","design_offset_m")])
        assert 0<=source_z<=1200 and 0<=terrain<=1200 and abs(offset)<=20 and offset==centre[2]-terrain
        assert station["needs_authored_resolution"] is False
        assert station["earthwork"]==("fill" if offset>0 else "cut" if offset<0 else "none")
        left,right=positions[2*i:2*i+2]
        assert uvs[2*i][1]==uvs[2*i+1][1]==chainage and left[2]==right[2]==centre[2]
        assert all(close((left[k]+right[k])/2,centre[k]) for k in (0,1))
        assert 26-1e-9<=math.dist(left,right)<=52+1e-9
        source_index=station["source_vertex_index"]
        if source_index is not None:
            source_index=integer(source_index,len(sources)-1)
            assert sources[source_index]==(centre[0],centre[1],source_z)
            seen.append(source_index)
        else:
            assert 0<i<len(stations)-1
        if prior is None:
            assert chainage==0 and station["terrain_grade_percent"] is None and station["design_grade_percent"] is None
            assert station["terrain_grade_exceeds_design_limit"] is False
        else:
            p,old_terrain,old_chainage=prior
            run=math.dist(p[:2],centre[:2])
            assert run>0 and 0<chainage-old_chainage<=128 and close(chainage-old_chainage,run)
            tg,dg=map(finite,[station["terrain_grade_percent"],station["design_grade_percent"]])
            assert close(tg,100*(terrain-old_terrain)/run) and close(dg,100*(centre[2]-p[2])/run) and abs(dg)<=8+1e-9
            assert station["terrain_grade_exceeds_design_limit"] is (abs(tg)>8)
        prior=centre,terrain,chainage
    assert seen==list(range(len(sources)))
    areas=[]
    for i,face in enumerate(faces):
        a=i-i%2
        assert type(face) is list and len(face)==3
        assert [integer(k,len(vertices)-1) for k in face]==([a,a+1,a+2] if i%2==0 else [a+1,a+3,a+2])
        area=cross(*(positions[j] for j in face))/2
        assert area>1e-7
        areas.append(area)
        if i%2==0:
            corners=[positions[k] for k in (a,a+1,a+3,a+2)]
            assert all(cross(corners[k],corners[(k+1)%4],corners[(k+2)%4])>1e-7 for k in range(4))
            assert all(max(v[k] for v in corners)-min(v[k] for v in corners)<=128 for k in (0,1))
    horizontal=finite(d["horizontal_length_m"]);area=finite(d["projected_area_m2"])
    assert 0<horizontal<=20000 and area>0 and close(horizontal,uvs[-1][1])
    assert math.isclose(area,math.fsum(areas),abs_tol=1e-6,rel_tol=1e-10)
    assert math.isclose(area,26*horizontal,abs_tol=1e-6,rel_tol=1e-10)
    return len(stations),len(vertices),len(faces)


def reject(data,pin=None):
    try:
        source_model(data,pin)
    except (ValueError,TypeError,KeyError,AssertionError,OverflowError,UnicodeError):
        return
    raise AssertionError("invalid input unexpectedly admitted by model")


def shoulder_model(text,road_text,road_pin,expected=None):
    assert road_pin is not None
    source_model(road_text,road_pin)
    assert 0<len(text)<=MAX_BYTES
    if expected is not None:
        assert hashlib.sha256(text).hexdigest()==expected
    d=json.loads(text.decode("utf-8"),object_pairs_hook=unique)
    road=json.loads(road_text)
    keys(d,"schema_version classification coordinate_system road_id nominal_shoulder_width_m station_count sides max_abs_design_offset_m authoring_max_offset_m source_inventory_sha256 source_strip_sha256 verified_consumed_tiles")
    assert integer(d["schema_version"],1)==1 and d["classification"]=="draft-road-shoulder-source-geometry"
    assert d["coordinate_system"]==road["coordinate_system"] and d["road_id"]==road["road_id"]
    assert finite(d["nominal_shoulder_width_m"])==3 and finite(d["authoring_max_offset_m"])==20
    assert type(d["source_inventory_sha256"]) is str and re.fullmatch("[0-9a-f]{64}",d["source_inventory_sha256"])
    assert d["source_strip_sha256"]==road_pin
    stations=integer(d["station_count"],2048)
    assert stations==len(road["stations"])
    tile_ids=[];consumed=set()
    assert type(d["verified_consumed_tiles"]) is list and len(d["verified_consumed_tiles"])<=64
    for tile in d["verified_consumed_tiles"]:
        keys(tile,"id sha256")
        assert type(tile["id"]) is str and re.fullmatch("T0[0-7]0[0-7]",tile["id"])
        assert type(tile["sha256"]) is str and re.fullmatch("[0-9a-f]{64}",tile["sha256"])
        tile_ids.append(tile["id"])
    assert tile_ids==sorted(set(tile_ids))
    offsets=[]
    keys(d["sides"],"left right")
    for side in ("left","right"):
        left=side=="left"
        surface=d["sides"][side]
        keys(surface,"vertices triangles projected_area_m2")
        vertices,faces=surface["vertices"],surface["triangles"]
        assert type(vertices) is list and type(faces) is list
        assert len(vertices)==2*stations and len(faces)==2*stations-2
        positions=[]
        for i,v in enumerate(vertices):
            inner=i%2==int(left)
            keys(v,"position_m role chainage_m "+("road_vertex_index" if inner else "tile_id design_offset_m"))
            p=point(v["position_m"]);positions.append(p)
            station=i//2
            edge_index=2*station+int(not left)
            edge=point(road["vertices"][edge_index]["position_m"])
            assert finite(v["chainage_m"])==road["vertices"][edge_index]["uv"][1]
            if inner:
                assert v["role"]=="road-inner" and integer(v["road_vertex_index"],len(vertices)-1)==edge_index and p==edge
            else:
                assert v["role"]=="terrain-outer" and p[0]<8192 and p[1]<8192
                tile=f"T{int(p[1]//1024):02d}{int(p[0]//1024):02d}"
                assert v["tile_id"]==tile and tile in tile_ids
                consumed.add(tile)
                offset=finite(v["design_offset_m"])
                assert offset==edge[2]-p[2] and abs(offset)<=20
                offsets.append(abs(offset))
                a,b=(point(x["position_m"]) for x in road["vertices"][2*station:2*station+2])
                assert all(close(p[k],edge[k]+(-1 if left else 1)*(b[k]-a[k])*3/26) for k in (0,1))
        areas=[]
        for i,face in enumerate(faces):
            n=i-i%2
            assert type(face) is list and len(face)==3
            assert [integer(k,len(vertices)-1) for k in face]==([n,n+1,n+2] if i%2==0 else [n+1,n+3,n+2])
            area=cross(*(positions[j] for j in face))/2
            assert area>1e-7
            areas.append(area)
            if i%2==0:
                corners=[positions[k] for k in (n,n+1,n+3,n+2)]
                assert all(cross(corners[k],corners[(k+1)%4],corners[(k+2)%4])>1e-7 for k in range(4))
                assert all(max(v[k] for v in corners)-min(v[k] for v in corners)<=128 for k in (0,1))
        declared=finite(surface["projected_area_m2"])
        assert declared>0 and math.isclose(declared,math.fsum(areas),abs_tol=1e-6,rel_tol=1e-10)
    assert consumed==set(tile_ids) and finite(d["max_abs_design_offset_m"])==max(offsets)
    return stations,4*stations,4*stations-4,len(consumed)


def reject_shoulder(data,road,road_pin,pin=None):
    try:
        shoulder_model(data,road,road_pin,pin)
    except (ValueError,TypeError,KeyError,AssertionError,OverflowError,UnicodeError):
        return
    raise AssertionError("invalid shoulder accepted by independent model")


def paint_model(text,road_text,road_pin,expected):
    assert road_pin is not None
    source_model(road_text,road_pin)
    assert 0<len(text)<=MAX_BYTES and hashlib.sha256(text).hexdigest()==expected
    d=json.loads(text.decode("utf-8"),object_pairs_hook=unique)
    road=json.loads(road_text)
    # Independent resource census of the parsed tree; not SAX callback tests.
    # Count the admitted document's container starts, keys and scalar events.
    def census(value,depth=0):
        assert depth<=16
        if type(value) is dict:
            assert len(value)<=32
            assert all(len(k.encode("utf-8"))<=64 for k in value)
            return 1+len(value)+sum(census(v,depth+1) for v in value.values())
        if type(value) is list:
            assert len(value)<=16384
            return 1+sum(census(v,depth+1) for v in value)
        if type(value) is str:
            assert len(value.encode("utf-8"))<=512
        return 1
    assert census(d)<=1000000
    keys(d,"schema_version classification coordinate_system road_id source_strip_sha256 source_face_count surface_count vertex_count triangle_count surfaces")
    assert integer(d["schema_version"],1)==1 and d["classification"]=="draft-road-paint-source-geometry"
    assert d["coordinate_system"]==road["coordinate_system"] and d["road_id"]==road["road_id"]
    assert d["source_strip_sha256"]==road_pin
    assert integer(d["source_face_count"],4094)==len(road["triangles"]) and integer(d["surface_count"],3)==3
    assert type(d["surfaces"]) is list and len(d["surfaces"])==3
    assert integer(d["vertex_count"],49152)==sum(len(s["vertices"]) for s in d["surfaces"])
    assert integer(d["triangle_count"],16383)==sum(len(s["triangles"]) for s in d["surfaces"])
    bands=[("left-accent","FORME-ROAD-EDGE-PAINT",.045,.055,None,None),
           ("centre-accent","FORME-ROAD-CENTRE-PAINT",.495,.505,4,10),
           ("right-accent","FORME-ROAD-EDGE-PAINT",.945,.955,None,None)]
    length=road["vertices"][-1]["uv"][1]
    for surface,(ident,material,low,high,on,period) in zip(d["surfaces"],bands):
        keys(surface,"id material_id u_bounds dash_on_m dash_period_m uv_area projected_area_m2 vertices triangles")
        assert surface["id"]==ident and surface["material_id"]==material
        assert type(surface["u_bounds"]) is list and list(map(finite,surface["u_bounds"]))==[low,high]
        if on is None:
            assert surface["dash_on_m"] is None and surface["dash_period_m"] is None
        else:
            assert finite(surface["dash_on_m"])==on and finite(surface["dash_period_m"])==period
        vertices,faces=surface["vertices"],surface["triangles"]
        assert type(vertices) is list and type(faces) is list
        assert len(vertices)<=16384 and len(faces)<=5461 and len(vertices)==3*len(faces)
        uv_areas=[];xy_areas=[];last_parent=0
        for i,face in enumerate(faces):
            assert type(face) is list and [integer(k,len(vertices)-1) for k in face]==[3*i,3*i+1,3*i+2]
            points=[];uvs=[];parents=[]
            for j in face:
                v=vertices[j]
                keys(v,"position_m uv source_face_index")
                p=point(v["position_m"])
                assert type(v["uv"]) is list and len(v["uv"])==2
                uv=tuple(map(finite,v["uv"]))
                assert low-1e-10<=uv[0]<=high+1e-10 and 0<=uv[1]<=length+1e-10
                parent=integer(v["source_face_index"],len(road["triangles"])-1)
                a,b,c=(road["vertices"][k] for k in road["triangles"][parent])
                u0,u1,u2=(v["uv"] for v in (a,b,c))
                det=cross(u0,u1,u2)
                assert det>1e-12
                w1=cross(u0,uv,u2)/det;w2=cross(u0,u1,uv)/det;w0=1-w1-w2
                assert min(w0,w1,w2)>=-1e-10 and max(w0,w1,w2)<=1+1e-10
                # Independent weighted-sum form rather than native affine
                # delta equation; tolerances allow binary64 arithmetic order.
                for k in range(3):
                    expect=math.fsum((w0*a["position_m"][k],w1*b["position_m"][k],w2*c["position_m"][k]))
                    assert close(p[k],expect)
                points.append(p);uvs.append(uv);parents.append(parent)
            assert parents[0]==parents[1]==parents[2] and parents[0]>=last_parent
            last_parent=parents[0]
            if on is not None:
                phase=math.floor(min(v[1] for v in uvs)/period)
                assert max(v[1] for v in uvs)<=phase*period+on+1e-10
            uv_area=cross(*uvs)/2;xy_area=cross(*points)/2
            assert uv_area>1e-12 and xy_area>0
            uv_areas.append(uv_area);xy_areas.append(xy_area)
        cycles=math.floor(length/period) if on else 0
        on_length=(cycles*on+min(on,length-cycles*period)) if on else length
        expected_uv=on_length*(high-low)
        declared_uv=finite(surface["uv_area"]);declared_xy=finite(surface["projected_area_m2"])
        assert declared_uv>=0 and declared_xy>=0
        assert math.isclose(math.fsum(uv_areas),declared_uv,rel_tol=1e-10,abs_tol=1e-9)
        assert math.isclose(math.fsum(uv_areas),expected_uv,rel_tol=1e-10,abs_tol=1e-9)
        assert math.isclose(math.fsum(xy_areas),declared_xy,rel_tol=1e-10,abs_tol=1e-6)
    return d["vertex_count"],d["triangle_count"]


def reject_paint(data,road,road_pin,pin):
    try:
        paint_model(data,road,road_pin,pin)
    except (ValueError,TypeError,KeyError,AssertionError,OverflowError,UnicodeError):
        return
    raise AssertionError("invalid paint accepted by independent model")


parser=argparse.ArgumentParser()
parser.add_argument("--coast-strip",type=Path)
parser.add_argument("--shoulders",type=Path)
parser.add_argument("--markings",type=Path)
args=parser.parse_args()
if (args.shoulders is not None or args.markings is not None) and args.coast_strip is None:
    parser.error("--shoulders or --markings requires --coast-strip")
native=(VIEW/"tests/formeworldroadjson_test.cpp").read_text()
fixture=re.search(r'fixture=R"JSON\((.*?)\)JSON";',native,re.S).group(1).encode()
pin="0575e1b9c8e0e477a924f1c19c824180e766ef63e11ab623b7e2bbe296d5bbc6"
assert source_model(fixture,pin)==(2,4,2) and source_model(fixture+b" ")==(2,4,2)
reject(fixture+b" ",pin)
negative=[
    (b'"schema_version":1',b'"schema_version":1,"schema_vers\\u0069on":1'),
    (b'"position_m":[87,100,10]',b'"position_m":[87,100,10],"position_m":[87,100,10]'),
    (b'"section_count":1',b'"section_count":1,"extra":null'),
    (b'"earthwork":"none"',b'"earthwork":"none","extra":1'),
    (b'"schema_version":1',b'"schema_version":true'),
    (b'"section_count":1',b'"section_count":1.0'),
    (b'"position_m":[87,100,10]',b'"position_m":[87,100,1e309]'),
    (b'"position_m":[87,100,10]',b'"position_m":[87,100,9007199254740993]'),
    (b'"source_vertex_index":0',b'"source_vertex_index":1'),
    (b'"uv":[0,10]',b'"uv":[0,9]'),
    (b'"triangles":[[0,1,2]',b'"triangles":[[0,1,3]'),
    (b'"projected_area_m2":260',b'"projected_area_m2":259'),
    (b'"corridor_width_m":26',b'"corridor_width_m":27'),
    (b'"source_z_m":0',b'"source_z_m":1201'),
    (b'"needs_authored_resolution":false',b'"needs_authored_resolution":true'),
    (b'"terrain_grade_percent":5',b'"terrain_grade_percent":4'),
]
for old,new in negative:
    assert old in fixture
    reject(fixture.replace(old,new,1))
reject(fixture+b" {}")
reject(b" "*(MAX_BYTES+1))
print("Independent Python road JSON source-model: synthetic accepted; 19 invalid cases rejected (not native decoder)")
shoulder_fixture=re.search(r'shoulder_fixture=R"SHOULDER\((.*?)\)SHOULDER";',native,re.S).group(1).encode()
shoulder_pin="229e933b625cd2cfcd41779e3d83a3481d745281bde079809cbfb4cb60b6754b"
assert shoulder_model(shoulder_fixture,fixture,pin,shoulder_pin)==(2,8,4,1)
assert shoulder_model(shoulder_fixture+b" ",fixture,pin)==(2,8,4,1)
reject_shoulder(shoulder_fixture+b" ",fixture,pin,shoulder_pin)
reject_shoulder(shoulder_fixture,fixture,None)
reject_shoulder(shoulder_fixture,fixture+b" ",pin)
negative_shoulder=[
    (b'"station_count":2',b'"station_count":2,"station_count":2'),
    (b'"station_count":2',b'"station_count":2,"extra":1'),
    (b'"tile_id":"T0000"',b'"tile_id":"T0000","road_vertex_index":0'),
    (pin.encode(),b"a"*64),
    (b'"id":"T0000"',b'"id":"T0001"'),
    (b'"tile_id":"T0000"',b'"tile_id":"T0001"'),
    (b'"station_count":2',b'"station_count":2.0'),
    (b'"position_m":[84,100,9]',b'"position_m":[83,100,9]'),
    (b'"road_vertex_index":0',b'"road_vertex_index":1'),
    (b'"design_offset_m":1',b'"design_offset_m":2'),
    (b'"projected_area_m2":30',b'"projected_area_m2":29'),
    (b'"id":"T0000"',b'"id":"T0000","id":"T0000"'),
    (b'"sha256":"'+b"b"*64+b'"',b'"sha256":"bad"'),
    (b'"max_abs_design_offset_m":1',b'"max_abs_design_offset_m":2'),
]
for old,new in negative_shoulder:
    assert old in shoulder_fixture
    reject_shoulder(shoulder_fixture.replace(old,new,1),fixture,pin)
# Extraneous but syntactically valid declared tile is not consumed.
extra=json.loads(shoulder_fixture)
extra["verified_consumed_tiles"].append({"id":"T0001","sha256":"c"*64})
reject_shoulder(json.dumps(extra).encode(),fixture,pin)
reject_shoulder(shoulder_fixture+b" {}",fixture,pin)
reject_shoulder(b" "*(MAX_BYTES+1),fixture,pin)
print("Independent Python shoulder JSON source-model: synthetic accepted; 20 invalid cases rejected (not native decoder)")
paint_fixture=re.search(r'paint_fixture=R"PAINT\((.*?)\)PAINT";',native,re.S).group(1).encode()
paint_pin="d5f0365888eeac9f0b4f9e107049e2a9bb1c517bee0f7b20db9d263a634989da"
assert paint_model(paint_fixture,fixture,pin,paint_pin)==(30,10)
reject_paint(paint_fixture,fixture,None,paint_pin)
reject_paint(paint_fixture,fixture,pin,"")
reject_paint(paint_fixture+b" ",fixture,pin,paint_pin)
reject_paint(b" "*(MAX_BYTES+1),fixture,pin,paint_pin)
mutations=re.search(r'paint_negatives\{\{(.*?)\}\};',native,re.S).group(1)
negatives=[json.loads("["+line.strip().removeprefix("{").removesuffix(",").removesuffix("}")+"]") for line in mutations.splitlines() if line.strip()]
assert len(negatives)==14
for old,new,digest in negatives:
    assert old.encode() in paint_fixture
    amended=paint_fixture.replace(old.encode(),new.encode(),1)
    assert hashlib.sha256(amended).hexdigest()==digest
    reject_paint(amended,fixture,pin,digest)
print("Independent Python paint JSON source-model: synthetic accepted; 14 exact-pin structural/geometry negatives + 4 byte/bound negatives rejected (not native decoder)")

# Actual existing typed header ABI constraints only (no Boost parser or fake implementation).
ownership=r'''
#include "formeworldroadjson.h"
#include <type_traits>
#include <utility>
using namespace ForMeWorldRoadJson;
static_assert(!std::is_copy_constructible_v<Ribbon> && std::is_move_constructible_v<Ribbon>);
template<class T> concept RvalueView=requires(T&& t){std::move(t).view();};
static_assert(!RvalueView<Ribbon>);
static_assert(!std::is_copy_constructible_v<ShoulderPair> && std::is_move_constructible_v<ShoulderPair>);
static_assert(!RvalueView<ShoulderPair>);
static_assert(!std::is_copy_constructible_v<PaintProfile> && std::is_move_constructible_v<PaintProfile>);
static_assert(!RvalueView<PaintProfile>);
void checkPaint(const PaintProfile& p) { const auto view=p.view(); (void)view; }
void checkShoulders(const ShoulderPair& s) { const auto view=s.view(); (void)view; }
void check(const Ribbon& r) { const auto view=r.view();(void)view; }
'''
subprocess.run(["c++","-std=c++20","-Wall","-Wextra","-Werror","-I",str(VIEW),"-fsyntax-only","-x","c++","-"],
               input=ownership,text=True,check=True)
print("Actual C++ owning Ribbon/ShoulderPair/PaintProfile headers and non-temporary view constraints PASS (no native decoder)")

if args.coast_strip is not None:
    with args.coast_strip.open("rb") as f:
        data=f.read(MAX_BYTES+1)
    actual_pin="bb181101753bbb3f24f3308098d5759c695035f607649705df58ae87de328d7d"
    assert source_model(data,actual_pin)==(770,1540,1538)
    reject(data+b" ",actual_pin)
    print("Actual pinned OAR road schema/metadata/stations/geometry model: 770 stations / 1540 vertices / 1538 triangles PASS")
    # Actual C++ byte-digest helper, separately from absent Boost.JSON decoder.
    cpp_source=r'''
#include "formeworldpackageintegrity.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace ForMeWorldPackageIntegrity;
int main(int argc,char** argv)
{
    assert(argc==2);
    std::ifstream in(argv[1],std::ios::binary);
    std::string bytes(4*1024*1024+1,'\0');
    in.read(bytes.data(),static_cast<std::streamsize>(bytes.size()));
    bytes.resize(static_cast<std::size_t>(in.gcount()));
    assert(bytes.size()==477841);
    constexpr std::string_view name="coast-strip.json",pin="bb181101753bbb3f24f3308098d5759c695035f607649705df58ae87de328d7d";
    const std::array<DeclaredFile,1> declared{{{name,pin}}};
    auto match=[&]()
    {
        const std::array<SuppliedFile,1> supplied{{{name,std::as_bytes(std::span<const char>(bytes.data(),bytes.size()))}}};
        return contentsMatch(declared,supplied);
    };
    assert(match());bytes.push_back(' ');assert(!match());
    std::cout << "Actual C++ supplied-byte integrity helper: exact OAR pin and whitespace tamper PASS (no JSON parser)\n";
}
'''
    with tempfile.TemporaryDirectory() as temp:
        cpp=Path(temp)/"road-pin.cpp";binary=Path(temp)/"road-pin"
        cpp.write_text(cpp_source)
        subprocess.run(["c++","-std=c++20","-Wall","-Wextra","-Werror","-I",str(VIEW),str(cpp),
                        str(VIEW/"formeworldpackageintegrity.cpp"),"-lcrypto","-o",str(binary)],check=True)
        subprocess.run([str(binary),str(args.coast_strip)],check=True)

if args.shoulders is not None:
    with args.shoulders.open("rb") as f:
        shoulder_data=f.read(MAX_BYTES+1)
    actual_shoulder_pin="899c5bf713a69e3c4cf734b6c45706430f322b50404c9a727582a82918a76ec3"
    assert shoulder_model(shoulder_data,data,actual_pin,actual_shoulder_pin)==(770,3080,3076,9)
    reject_shoulder(shoulder_data+b" ",data,actual_pin,actual_shoulder_pin)
    print("Actual pinned OAR shoulder schema/linked geometry/metadata model: 770 stations / 3080 vertices / 3076 triangles / 9 tiles PASS")
    with tempfile.TemporaryDirectory() as temp:
        cpp=Path(temp)/"shoulder-pin.cpp";binary=Path(temp)/"shoulder-pin"
        cpp.write_text(cpp_source.replace("477841","551077").replace("coast-strip.json","coast-shoulders.json").replace(actual_pin,actual_shoulder_pin))
        subprocess.run(["c++","-std=c++20","-Wall","-Wextra","-Werror","-I",str(VIEW),str(cpp),
                        str(VIEW/"formeworldpackageintegrity.cpp"),"-lcrypto","-o",str(binary)],check=True)
        subprocess.run([str(binary),str(args.shoulders)],check=True)

if args.markings is not None:
    with args.markings.open("rb") as f:
        paint_data=f.read(MAX_BYTES+1)
    actual_paint_pin="c26367a54b3b349b3c73d4d7916cce115a8dd7fe0af9d9a9ffcbc8755b1d6991"
    assert paint_model(paint_data,data,actual_pin,actual_paint_pin)==(26208,8736)
    reject_paint(paint_data+b" ",data,actual_pin,actual_paint_pin)
    print("Actual pinned OAR marking schema/linked parent UV+XYZ/coverage model: 26208 vertices / 8736 triangle-local faces / 3 bands PASS")
    with tempfile.TemporaryDirectory() as temp:
        cpp=Path(temp)/"paint-pin.cpp";binary=Path(temp)/"paint-pin"
        cpp.write_text(cpp_source.replace("477841","3412512").replace("coast-strip.json","coast-markings.json").replace(actual_pin,actual_paint_pin))
        subprocess.run(["c++","-std=c++20","-Wall","-Wextra","-Werror","-I",str(VIEW),str(cpp),
                        str(VIEW/"formeworldpackageintegrity.cpp"),"-lcrypto","-o",str(binary)],check=True)
        subprocess.run([str(binary),str(args.markings)],check=True)
