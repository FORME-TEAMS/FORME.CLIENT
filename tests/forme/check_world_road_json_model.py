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


parser=argparse.ArgumentParser()
parser.add_argument("--coast-strip",type=Path)
args=parser.parse_args()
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

# Actual existing typed header ABI constraints only (no Boost parser or fake implementation).
ownership=r'''
#include "formeworldroadjson.h"
#include <type_traits>
#include <utility>
using namespace ForMeWorldRoadJson;
static_assert(!std::is_copy_constructible_v<Ribbon> && std::is_move_constructible_v<Ribbon>);
template<class T> concept RvalueView=requires(T&& t){std::move(t).view();};
static_assert(!RvalueView<Ribbon>);
void check(const Ribbon& r) { const auto view=r.view();(void)view; }
'''
subprocess.run(["c++","-std=c++20","-Wall","-Wextra","-Werror","-I",str(VIEW),"-fsyntax-only","-x","c++","-"],
               input=ownership,text=True,check=True)
print("Actual C++ owning Ribbon header and non-temporary view constraint PASS (no native decoder)")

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
