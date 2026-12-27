#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Supplied-text decoder; requires already installed Boost.JSON 1.90 headers."""
from pathlib import Path
import os
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
VIEW = ROOT / "indra/newview"
fixture = r'''
#include "formeworldpackagejson.h"
#include <boost/json/src.hpp>
#include <cassert>
#include <iostream>
#include <string>
using namespace ForMeWorldPackageJson;
int main()
{
    const std::string m=R"JSON({
      "schema_version":1,"package_id":"forme.world.base","world_id":"FORME-WORLD-MAIN","version":"0.1.0",
      "display_name":"Synthetic source metadata","package_scope":"source-bootstrap",
      "coordinate_system":{"unit":"metre","handedness":"right-handed","axes":{"x":"east","y":"north","z":"up"},
        "origin":{"x_m":0,"y_m":0,"z_m":0},"vertical_datum":"FORME_WORLD_LOCAL_ZERO",
        "rebase":{"enabled":true,"threshold_m":10000,"policy":"camera-relative-render-origin; preserve authoritative global coordinates"}},
      "bounds":{"min_m":{"x":0,"y":0,"z":0},"max_m":{"x":8192,"y":8192,"z":1200},"extent_m":{"x":8192,"y":8192,"z":1200}},
      "tiles":[{"tile_id":"T0306","grid_x":6,"grid_y":3,"origin_m":{"x":6144,"y":3072},"extent_m":{"x":1024,"y":1024},"status":"blockout","source_manifest":"source-assets/tile.json"}],
      "dependencies":[],"integrity":{"algorithm":"sha256","manifest_hash":null,"content_hashes":[]},
      "build":{"status":"draft","deterministic":true,"created_utc":null,"toolchain":"synthetic"},"package_files":["source-assets/tile.json"]
    })JSON";
    const std::string s=R"JSON({"schema_version":1,"world_id":"FORME-WORLD-MAIN","coordinate_system":"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP","tile_size_m":1024,"tiles":[{"tile_id":"T0306","grid_x":6,"grid_y":3,"bounds_m":{"min_x":6144,"min_y":3072,"max_x":7168,"max_y":4096},"status":"blockout","manifest":"source-assets/tile.json"}]})JSON";
    auto replaced=[](std::string value,const std::string& from,const std::string& to)
    {
        const auto pos=value.find(from); assert(pos!=std::string::npos); value.replace(pos,from.size(),to);return value;
    };
    auto valid=decode(m,s);
    assert(valid && valid->size()==1 && !valid->runtimeReady() && !valid->integrityVerified());
    assert(valid->find(6144,3072) && valid->find(6144,3072)->id=="T0306" && !valid->find(7168,3072));
    auto large_m=m;
    for (int i=0;i<4;++i) large_m=replaced(large_m,"8192","2161727821113816.0");
    large_m=replaced(large_m,"T0306","T0023");
    large_m=replaced(large_m,"\"grid_x\":6","\"grid_x\":23");
    large_m=replaced(large_m,"\"grid_y\":3","\"grid_y\":0");
    large_m=replaced(large_m,"6144","2071655828567407.0");
    large_m=replaced(large_m,"3072","0.0");
    for (int i=0;i<2;++i) large_m=replaced(large_m,"1024","90071992546409.0");
    auto large_s=replaced(s,"T0306","T0023");
    large_s=replaced(large_s,"\"grid_x\":6","\"grid_x\":23");
    large_s=replaced(large_s,"\"grid_y\":3","\"grid_y\":0");
    large_s=replaced(large_s,"\"tile_size_m\":1024","\"tile_size_m\":90071992546409");
    large_s=replaced(large_s,"6144","2071655828567407.0");
    large_s=replaced(large_s,"3072","0.0");
    large_s=replaced(large_s,"7168","2161727821113816.0");
    large_s=replaced(large_s,"4096","90071992546409.0");
    const auto large=decode(large_m,large_s);
    assert(large && large->find(2071655828567407.0,0.0) && large->find(2071655828567407.0,0.0)->id=="T0023");
    assert(!large->find(std::nextafter(2071655828567407.0,0.0),0.0));
    assert(!large->find(2161727821113816.0,0.0));
    assert(decode(m+" \t\r\n",s));
    assert(decode(replaced(m,"\"tile_id\"","\"\\u0074ile_id\""),s));
    assert(!decode(m+"{}",s));
    assert(!decode(m,""));
    assert(!decode("[]",s));
    assert(!decode(replaced(m,"\"schema_version\":1","\"schema_version\":1,\"schema_version\":1"),s));
    assert(!decode(replaced(m,"\"tile_id\":\"T0306\"","\"tile_id\":\"T0306\",\"\\u0074ile_id\":\"T0306\""),s));
    assert(!decode(replaced(m,"\"deterministic\":true","\"deterministic\":true,\"deterministic\":true"),s));
    assert(!decode(m,replaced(s,"\"max_x\":7168","\"max_x\":7168,\"max_x\":7168")));
    assert(!decode(replaced(m,"\"display_name\":\"Synthetic source metadata\",","\"unknown\":0,"),s));
    assert(!decode(replaced(m,"\"unit\":\"metre\",",""),s));
    assert(!decode(replaced(m,"\"unit\":\"metre\"","\"unit\":42"),s));
    assert(!decode(replaced(m,"\"grid_x\":6","\"grid_x\":6.0"),s));
    assert(!decode(replaced(m,"\"grid_x\":6","\"grid_x\":18446744073709551615"),s));
    assert(!decode(replaced(m,"\"threshold_m\":10000","\"threshold_m\":1e9999"),s));
    assert(!decode(replaced(m,"\"threshold_m\":10000","\"threshold_m\":NaN"),s));
    assert(!decode(replaced(m,"\"threshold_m\":10000","\"threshold_m\":9007199254740993"),s));
    assert(!decode(replaced(m,"\"tile_id\":\"T0306\"","\"tile_id\":\"T0603\""),s));
    assert(!decode(replaced(m,"source-bootstrap","runtime-world"),s));
    assert(!decode(m,replaced(s,"7168","7167")));
    assert(!decode(replaced(m,"source-assets/tile.json","../unsafe"),s));
    assert(!decode(replaced(m,"\"dependencies\":[]","\"dependencies\":[{\"asset_id\":\"A\",\"version\":\"1\",\"required\":1}]"),s));
    assert(!decode(replaced(m,"\"manifest_hash\":null","\"manifest_hash\":\"wrong\""),s));
    assert(!decode(replaced(m,"\"algorithm\":\"sha256\"","\"algorithm\":\"other\""),s));
    assert(!decode(replaced(m,"Synthetic source metadata",std::string(513,'a')),s));
    assert(!decode(replaced(m,"Synthetic source metadata",std::string(1,static_cast<char>(0xff))),s));
    assert(!decode(replaced(m,"Synthetic source metadata","\\uD800"),s));
    assert(!decode(replaced(m,"\"dependencies\":[]","\"dependencies\":"+std::string(17,'[')+std::string(17,']')),s));
    assert(!decode(replaced(m,"\"grid_x\":6","\"grid_x\":1"+std::string(129,'0')),s));
    assert(!decode(replaced(m,"\"schema_version\":1","/* comment */\"schema_version\":1"),s));
    assert(!decode(replaced(m,"\"toolchain\":\"synthetic\"","\"toolchain\":\"synthetic\","),s));
    assert(!decode(std::string(MAX_DOCUMENT_BYTES+1,' '),s));
    std::cout << "Supplied world package JSON decoder: strict schema projection and duplicate/limit rejection PASS\n";
}
'''
with tempfile.TemporaryDirectory() as d:
    cpp=Path(d)/"package_json.cpp"; binary=Path(d)/"package_json"
    cpp.write_text(fixture)
    command=["c++","-std=c++20","-Wall","-Wextra","-Werror","-I",str(VIEW)]
    if os.environ.get("BOOST_INCLUDE_DIR"):
        command.extend(["-isystem",os.environ["BOOST_INCLUDE_DIR"]])
    subprocess.run(command+[str(cpp),str(VIEW/"formeworldpackagejson.cpp"),
                            str(VIEW/"formeworldpackageintegrity.cpp"),"-lcrypto","-o",str(binary)],check=True)
    subprocess.run([str(binary)],check=True)
