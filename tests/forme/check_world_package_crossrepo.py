#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Pinned OAR source-bootstrap -> client POSIX/typed frame smoke, no game."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT=Path(__file__).resolve().parents[2]
VIEW=ROOT/"indra/newview"
OAR_COMMIT="6d5e78657d36da6334739153afdb8c84b7e5cb9b"  # connector tree evidence, not local Git HEAD
PINS={
    "tools/package/build_world_package.py":"a74482dc3460b2f7c275152908d65996755ec67e",
    "tools/package/install_world_package.py":"2d984717cce711e2eeaf942e54990b77f3849316",
    "schemas/world-package.schema.json":"7cabad050de1172b2565fcd6ffba6dbb2e24abba",
    "schemas/spatial-index.schema.json":"1fa4a73b69ace826d4d02eb18db08919349ddd06",
    "world/world.manifest.json":"1574112967e83f4f8fadc6c4350f5639429e6112",
    "world/spatial-index.json":"83713dae7bf0ef8d80366ecb55aab52478da94e0",
    "docs/WORLD_COORDINATE_SYSTEM_RU.md":"774125c97a6f2b556e4b047318da8e7363f41d48",
    "source-assets/terrain/world-tile-T0306.manifest.json":"9c71c2e4ec7f31bb7cf8dd95f6d55abfc9592606",
    "source-assets/terrain/world-tile-T0102.manifest.json":"54a9a091b3171dcc8cb63906ef3143a2a711c66c",
    "world/hydrology/river-network-draft.geojson":"d17f7e64d454a3d9c537a8b5ae2555afcfbe0778",
    "world/hydrology/inland-waterbodies-draft.geojson":"59cfed8d33445179b9082de78fa04bff28d8d165",
    "world/hydrology/lake-01.manifest.json":"1230d0fe1a7c6550a0b943ed0d3db3af33326d36",
    "world/roads-and-transport/road-network-draft.geojson":"a9be309183e41bee3cf4bc38aeffca30b240fab6",
    "source-assets/vegetation/vegetation-assets.manifest.json":"9a2000b08560fc0e5d841cfa9850cc4b1f97518c",
    "requirements-world-validation.txt":"89099e36f214d8d0e0c7d4aacc19e2b4450f0744",
}
FILES=[
    "docs/WORLD_COORDINATE_SYSTEM_RU.md",
    "source-assets/terrain/world-tile-T0306.manifest.json",
    "source-assets/terrain/world-tile-T0102.manifest.json",
    "world/hydrology/river-network-draft.geojson",
    "world/hydrology/inland-waterbodies-draft.geojson",
    "world/hydrology/lake-01.manifest.json",
    "world/roads-and-transport/road-network-draft.geojson",
    "source-assets/vegetation/vegetation-assets.manifest.json",
]
PACKAGE="forme.world.base"; VERSION="0.1.0"; WORLD="FORME-WORLD-MAIN"; SCOPE="source-bootstrap"
LAYOUT="packages/forme.world.base/0.1.0"
COORDINATES={"unit":"metre","handedness":"right-handed","axes":{"x":"east","y":"north","z":"up"},
    "origin":{"x_m":0,"y_m":0,"z_m":0},"vertical_datum":"FORME_WORLD_LOCAL_ZERO",
    "rebase":{"enabled":True,"threshold_m":10000,"policy":"camera-relative-render-origin; preserve authoritative global coordinates"}}
BOUNDS={"min_m":{"x":0,"y":0,"z":0},"max_m":{"x":8192,"y":8192,"z":1200},"extent_m":{"x":8192,"y":8192,"z":1200}}
TILES=[{"tile_id":"T0306","grid_x":6,"grid_y":3,"origin_m":{"x":6144,"y":3072},"extent_m":{"x":1024,"y":1024},"status":"blockout","source_manifest":FILES[1]},
       {"tile_id":"T0102","grid_x":2,"grid_y":1,"origin_m":{"x":2048,"y":1024},"extent_m":{"x":1024,"y":1024},"status":"blockout","source_manifest":FILES[2]}]
SPATIAL={"schema_version":1,"world_id":WORLD,"coordinate_system":"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP","tile_size_m":1024,"tiles":[
    {"tile_id":"T0306","grid_x":6,"grid_y":3,"bounds_m":{"min_x":6144,"min_y":3072,"max_x":7168,"max_y":4096},"status":"blockout","manifest":FILES[1]},
    {"tile_id":"T0102","grid_x":2,"grid_y":1,"bounds_m":{"min_x":2048,"min_y":1024,"max_x":3072,"max_y":2048},"status":"blockout","manifest":FILES[2]}]}

def require(condition, label):
    if not condition:
        raise RuntimeError(label)

def git_blob(data):
    return hashlib.sha1(b"blob "+str(len(data)).encode("ascii")+b"\0"+data).hexdigest()

def export_pins(source,destination):
    # Fixed paths only; copy the exact verified bytes before executing tools.
    source=source.resolve(strict=True)
    require(source.is_dir(),"explicit OAR source root is not a directory")
    for name,pin in PINS.items():
        path=source
        for component in name.split("/"):
            path=path/component
            require(not path.is_symlink(),"symlink in pinned OAR input")
        require(path.is_file() and path.stat().st_size<=32*1024*1024,"missing or oversized pinned OAR input")
        data=path.read_bytes()
        require(git_blob(data)==pin,"pinned OAR input differs: "+name)
        output=destination/name
        output.parent.mkdir(parents=True,exist_ok=True)
        output.write_bytes(data)

def run_tool(tool,*args, cwd):
    result=subprocess.run([sys.executable,"-I","-B",str(tool),*map(str,args)],cwd=cwd,umask=0o077,
                          check=True,capture_output=True,text=True,timeout=120)
    require(result.stdout.startswith("PASS: "),"OAR tool did not report PASS")
    return json.loads(result.stdout[6:])

def read_json(path):
    require(path.is_file() and not path.is_symlink() and path.stat().st_size<=32*1024*1024,"invalid generated fixture JSON")
    return json.loads(path.read_text(encoding="utf-8"))

def lower_hash(value):
    return isinstance(value,str) and len(value)==64 and all(c in "0123456789abcdef" for c in value)

fixture=r'''
#include "formeworldframe.h"
#include "formeworldpackagedirectory.h"
#include <cassert>
#include <fcntl.h>
#include <iostream>
#include <unistd.h>
using namespace ForMeWorldPackageIndex;
using namespace ForMeWorldPackageIntegrity;
using namespace ForMeWorldPackageDirectory;
using namespace ForMeWorldFrame;
using ForMeWorldCoordinates::RenderPosition;
std::string line()
{
    std::string value;
    assert(std::getline(std::cin,value) && value.size()<=512);
    return value;
}
int main(int argc,char** argv)
{
    assert(argc==3);
    const std::string mode=argv[2];
    assert(mode=="accept" || mode=="reject");
    const auto package=line(),version=line(),scope=line(),hash=line();
    const auto active_package=line(),active_version=line(),active_scope=line(),active_hash=line(),active_layout=line();
    const auto count=std::stoul(line()); assert(count>0 && count<=MAX_FILES);
    std::vector<std::pair<std::string,std::string>> values; values.reserve(count);
    for (std::size_t n=0;n<count;++n)
    {
        const auto name=line(); const auto digest=line(); values.emplace_back(name,digest);
    }
    std::vector<DeclaredFile> declared;
    for (const auto& value:values) declared.push_back({value.first,value.second});
    const int fd=::open(argv[1],O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC); assert(fd>=0);
    const bool match=contentsMatchDirectory(fd,declared); assert(::close(fd)==0);
    assert(match==(mode=="accept"));
    if (!match) return 0;
    assert(pointerMetadataMatches({package,version,scope,hash},{active_package,active_version,active_scope,active_hash,active_layout}));
    // Python compared every coordinate/tile field to these exact pinned values.
    // This is a typed fixture bridge, not the native Boost JSON decoder.
    const std::string a="source-assets/terrain/world-tile-T0306.manifest.json", b="source-assets/terrain/world-tile-T0102.manifest.json";
    Manifest m{1,package,"FORME-WORLD-MAIN",version,scope,"metre","right-handed",{"east","north","up"},{0,0,0},"FORME_WORLD_LOCAL_ZERO",true,10000,
        "camera-relative-render-origin; preserve authoritative global coordinates",{0,0,0},{8192,8192,1200},{8192,8192,1200},{"docs/WORLD_COORDINATE_SYSTEM_RU.md",a,b,"world/hydrology/river-network-draft.geojson","world/hydrology/inland-waterbodies-draft.geojson","world/hydrology/lake-01.manifest.json","world/roads-and-transport/road-network-draft.geojson","source-assets/vegetation/vegetation-assets.manifest.json"},
        {{"T0306",6,3,{6144,3072},{1024,1024},"blockout",a},{"T0102",2,1,{2048,1024},{1024,1024},"blockout",b}}};
    Spatial s{1,m.world_id,"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP",1024,
        {{"T0306",6,3,{6144,3072,7168,4096},"blockout",a},{"T0102",2,1,{2048,1024,3072,2048},"blockout",b}}};
    const auto index=Index::build(m,s); assert(index && !index->runtimeReady() && !index->integrityVerified());
    Controller controller;
    const auto handle=controller.attach("synthetic-crossrepo",{m.world_id,package,version,scope},*index); assert(handle);
    const std::array<ProxyInput,1> first{{{"synthetic-proxy",{6273.25,3138.5,53}}}};
    Inputs input{{6272.25,3136.5,50},{0,0},0,0,0,2,first};
    assert(controller.update(*handle,1,input));
    auto frame=controller.snapshot();
    assert(frame && !frame->runtimeReady() && frame->origin.frame_sequence==1 && frame->plan.selected.size()==1);
    assert(frame->plan.selected[0].tile.id=="T0306" && frame->plan.selected[0].tile.status=="blockout");
    assert((frame->origin.proxies[0].local==RenderPosition{1,2,3}));
    const std::array<ProxyInput,1> second{{{"synthetic-proxy",{2049,1026,53}}}};
    input={{2048,1024,50},{0,0},0,0,0,2,second};
    assert(controller.update(*handle,2,input));
    frame=controller.snapshot();
    assert(frame && frame->origin.frame_sequence==2 && frame->origin.origin_generation==1 && frame->plan.selected.size()==1);
    assert(frame->plan.selected[0].tile.id=="T0102" && frame->plan.selected[0].tile.status=="blockout");
    assert(controller.detach(*handle) && !controller.snapshot());
    std::cout << "Native supplied inventory, pointer metadata and typed frame PASS\n";
}
'''

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--oar-root",type=Path,required=True,help="explicit pinned OAR source export or checkout")
    args=parser.parse_args()
    if sys.platform not in ("linux","darwin"):
        raise RuntimeError("POSIX fixture requires Linux/macOS; Windows reader unsupported")
    jsonschema_version=subprocess.run([sys.executable,"-I","-B","-c","import importlib.metadata; print(importlib.metadata.version('jsonschema'))"],check=True,capture_output=True,text=True,timeout=10).stdout.strip()
    with tempfile.TemporaryDirectory() as d:
        temp=Path(d); source=temp/"pinned-oar"; source.mkdir(mode=0o700)
        export_pins(args.oar_root,source)
        builder=source/"tools/package/build_world_package.py"
        installer=source/"tools/package/install_world_package.py"
        package=temp/"base.fwp"; install=temp/"install"
        built=run_tool(builder,"build","--root",source,"--output",package,cwd=temp)
        verified=run_tool(builder,"verify",package,cwd=temp)
        installed=run_tool(installer,"install",package,"--target",install,cwd=temp)
        directory=install/LAYOUT
        checked=run_tool(installer,"verify-installed",directory,cwd=temp)
        m=read_json(directory/"world/world.manifest.json")
        s=read_json(directory/"world/spatial-index.json")
        active=read_json(install/"active.json")
        require((m["schema_version"],m["package_id"],m["world_id"],m["version"],m["package_scope"])==(1,PACKAGE,WORLD,VERSION,SCOPE),"unexpected installed manifest identity")
        require(m["coordinate_system"]==COORDINATES and m["bounds"]==BOUNDS and m["tiles"]==TILES and m["package_files"]==FILES and s==SPATIAL,"installed coordinate metadata differs from typed fixture")
        manifest_hash=m["integrity"]["manifest_hash"]
        require(lower_hash(manifest_hash) and m["integrity"]["algorithm"]=="sha256","invalid claimed manifest hash")
        require(active=={"package_id":PACKAGE,"version":VERSION,"package_scope":SCOPE,"manifest_hash":manifest_hash,"install_path":LAYOUT},"unexpected active pointer")
        require(verified["verified"] and verified["manifest_hash"]==manifest_hash and checked["verified"] and installed["installed"],"OAR verification/installation missing")
        require(built["sha256"]==verified["archive_sha256"]==installed["archive_sha256"] and built["manifest_hash"]==manifest_hash,"cross-tool hash mismatch")
        inventory=m["integrity"]["content_hashes"]
        require(len(inventory)==len(FILES)+3 and {item["path"] for item in inventory}==set(FILES)|{"schemas/world-package.schema.json","schemas/spatial-index.schema.json","world/spatial-index.json"},"unexpected installed file inventory")
        require(all(lower_hash(item["sha256"]) for item in inventory),"invalid content hash")
        values=[PACKAGE,VERSION,SCOPE,manifest_hash,active["package_id"],active["version"],active["package_scope"],active["manifest_hash"],active["install_path"],str(len(inventory))]
        for item in inventory: values.extend((item["path"],item["sha256"]))
        require(all(v.isascii() and len(v)<=512 and "\n" not in v and "\r" not in v for v in values),"invalid fixture bridge value")
        bridge="\n".join(values)+"\n"
        cpp=temp/"crossrepo.cpp"; binary=temp/"crossrepo"
        cpp.write_text(fixture)
        subprocess.run(["c++","-std=c++20","-Wall","-Wextra","-Werror","-I",str(VIEW),str(cpp),str(VIEW/"formeworldpackagedirectory.cpp"),str(VIEW/"formeworldpackageintegrity.cpp"),"-lcrypto","-o",str(binary)],check=True,timeout=120)
        def native(mode):
            subprocess.run([str(binary),str(directory),mode],input=bridge,text=True,check=True,timeout=30)
        native("accept")
        changed=directory/"world/spatial-index.json"
        original=changed.read_bytes()
        try:
            changed.write_bytes(original+b" ")
            native("reject")
        finally:
            changed.write_bytes(original)
        native("accept")
        run_tool(installer,"verify-installed",directory,cwd=temp)
        print(json.dumps({"oar_reference":OAR_COMMIT,"verified_source_blobs":len(PINS),"jsonschema_version":jsonschema_version,"archive_sha256":built["sha256"],"manifest_hash":manifest_hash,"inventory_files":len(inventory),"native_tamper_rejected":True,"typed_frame_verified":True,"runtime_ready":False},sort_keys=True))

if __name__=="__main__":
    main()
