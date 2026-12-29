#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Boost.JSON implementation ownership and source-level link wiring (no build)."""
import argparse
from pathlib import Path
import re
import subprocess
import xml.etree.ElementTree as ET

ROOT=Path(__file__).resolve().parents[2]
OWNER="indra/llcommon/llsdjson.cpp"
STANDALONE_OWNERS={"tests/forme/check_world_package_json.py","tests/forme/check_world_city_json.py"}
IMPLEMENTATION=re.compile(r'^\s*#\s*include\s*[<"]boost/json/src\.hpp[>"]',re.M)
CPP_EXT={".cpp",".cc",".cxx",".c",".h",".hh",".hpp",".hxx",".inl",".ipp",".mm",".m"}
CONSUMER=re.compile(r'boost\s*::\s*json|boost/json|boost_json',re.I)


def source_paths(root):
    # A Git checkout uses only tracked paths. A source archive may lack .git;
    # then scan the actual indra/tests/scripts tree, not build dependencies.
    if (root/".git").exists():
        data=subprocess.check_output(["git","-C",str(root),"ls-files","-z","--","indra","tests","scripts"])
        paths=(root/p.decode("utf-8") for p in data.split(b"\0") if p)
    else:
        paths=(p for folder in ("indra","tests","scripts") for p in (root/folder).rglob("*"))
    for path in paths:
        if path.suffix.lower() not in CPP_EXT|{".py"}:
            continue
        if not path.is_file() or path.is_symlink():
            raise AssertionError(f"source unavailable or symbolic link: {path}")
        yield path


def ownership(prod,standalone):
    assert prod==[OWNER],f"expected one production Boost.JSON implementation TU; observed {prod}"
    assert standalone==sorted(STANDALONE_OWNERS),f"each standalone executable must own exactly one isolated implementation; observed {standalone}"


def llsd_map(node):
    children=list(node)
    assert node.tag=="map" and len(children)%2==0
    return {children[i].text:children[i+1] for i in range(0,len(children),2)}


def verify_pin(text):
    root=llsd_map(ET.fromstring(text).find("map"))
    boost=llsd_map(llsd_map(root["installables"])["boost"])
    version=boost["version"].text
    assert version=="1.90.0-c7a9feb",f"Boost version changed: verify JSON ownership/API before updating pin ({version})"
    platforms=llsd_map(boost["platforms"])
    for name in ("darwin64","linux64","windows64"):
        archive=llsd_map(llsd_map(platforms[name])["archive"])
        assert archive["hash_algorithm"].text=="sha1" and re.fullmatch("[0-9a-f]{40}",archive["hash"].text)
        assert f"/v{version}/boost-1.90-{name}-" in archive["url"].text
    return version


def block(text,head):
    # These checked CMake source/link lists use a newline-closing parenthesis.
    match=re.search(head+r'\s+([\s\S]*?)\n\s*\)',text)
    assert match, f"missing CMake block: {head}"
    return match.group(1).split()


def wiring(common,viewer,boost,top,helper,runtime,standalone,city_standalone):
    assert block(common,r'set\(\s*llcommon_SOURCE_FILES').count("llsdjson.cpp")==1
    assert re.search(r'add_library\s*\(\s*llcommon\s+\$\{llcommon_SOURCE_FILES\}\s*\)',common)
    assert "ll::boost" in block(common,r'target_link_libraries\(\s*llcommon')
    production_sources=block(viewer,r'set\(\s*viewer_SOURCE_FILES')
    assert all(production_sources.count(p)==1 for p in ("formeworldpackagejson.cpp","formeworldroadnative.cpp","formeworldroadsource.cpp"))
    viewer_links=block(viewer,r'target_link_libraries\(\s*\$\{VIEWER_BINARY_NAME\}\s*\n\s*llaudio')
    assert "llcommon" in viewer_links and "ll::openssl" in viewer_links
    test=re.search(r'LL_ADD_INTEGRATION_TEST\(\s*formeworldroadjson\s+"([^"]+)"\s+"([^"]+)"\s*\)',viewer)
    assert test and set(test.group(1).split(";"))=={"formeworldpackagejson.cpp","formeworldpackageintegrity.cpp","formeworldroadsource.cpp","formeworldroadnative.cpp"}
    assert {"llimage","llmath","llcommon","ll::boost","ll::openssl"}<=set(test.group(2).split(";"))
    native_test=re.search(r'LL_ADD_INTEGRATION_TEST\(\s*formeworldroadnative\s+"([^"]+)"\s+"([^"]+)"\s*\)',viewer)
    assert native_test and set(native_test.group(1).split(";"))=={"formeworldroadnative.cpp","formeworldasphaltnative.cpp"}
    assert set(native_test.group(2).split(";"))=={"llimage","llmath","llcommon"}
    assert "add_executable(INTEGRATION_TEST_${testname} ${source_files})" in helper
    assert "target_link_libraries(INTEGRATION_TEST_${testname} ${libraries})" in helper
    assert "${additional_source_files}" in helper
    assert "include(conanbuildinfo OPTIONAL RESULT_VARIABLE USE_CONAN )" in top
    conan,prebuilt=boost.split("use_prebuilt_binary(boost)",1)
    assert "CONAN_PKG::boost" in conan
    # Deliberate existing one-TU policy: do not introduce a second compiled
    # implementation by adding a separate boost_json library in non-Conan.
    assert not re.search(r"boost_json|BOOST_JSON_LIBRARY",prebuilt)
    assert not IMPLEMENTATION.search(runtime) and "#include <boost/json.hpp>" in runtime
    # Each Python test compiles a separate executable and therefore owns one
    # isolated Boost.JSON implementation TU. They are never linked together.
    assert len(IMPLEMENTATION.findall(standalone))==1
    assert len(IMPLEMENTATION.findall(city_standalone))==1
    assert 'str(VIEW/"formeworldpackagejson.cpp")' in standalone
    assert 'str(VIEW/"formeworldpackageintegrity.cpp"),"-lcrypto"' in standalone
    assert "str(VIEW/'formeworldpackagejson.cpp')" in city_standalone
    assert "str(VIEW/'formeworldpackageintegrity.cpp')" in city_standalone
    assert "binary=work/'city_json'" in city_standalone and "str(binary)" in city_standalone
    assert "llcommon" not in city_standalone and "boost_json" not in city_standalone
    assert not re.search(r'"-l(?:llcommon|boost_json)"',standalone)


def expect_fail(fn):
    try:
        fn()
    except AssertionError:
        return
    raise AssertionError("broken ownership/link wiring unexpectedly accepted")


parser=argparse.ArgumentParser()
parser.add_argument("--explicit-source-export",action="store_true",
                    help="check a bounded evidence export; do not claim a whole-checkout scan")
args=parser.parse_args()
prod=[];standalone_owners=[];consumers=[];count=0
for path in source_paths(ROOT):
    rel=path.relative_to(ROOT).as_posix()
    text=path.read_text(encoding="utf-8",errors="replace")
    count+=1
    if CONSUMER.search(text):
        consumers.append(rel)
    if IMPLEMENTATION.search(text):
        if path.suffix.lower() in CPP_EXT:prod.append(rel)
        else:standalone_owners.append(rel)
ownership(sorted(prod),sorted(standalone_owners))
read=lambda p:(ROOT/p).read_text(encoding="utf-8")
version=verify_pin(read("autobuild.xml"))
common=read("indra/llcommon/CMakeLists.txt")
viewer=read("indra/newview/CMakeLists.txt")
boost=read("indra/cmake/Boost.cmake")
top=read("indra/CMakeLists.txt")
helper=read("indra/cmake/LLAddBuildTest.cmake")
runtime=read("indra/newview/formeworldpackagejson.cpp")
standalone=read("tests/forme/check_world_package_json.py")
city_standalone=read("tests/forme/check_world_city_json.py")
wiring(common,viewer,boost,top,helper,runtime,standalone,city_standalone)
# Negative controls isolated in memory, no source changes.
expect_fail(lambda:ownership([],sorted(standalone_owners)))
expect_fail(lambda:ownership([OWNER,"indra/newview/duplicate.cpp"],sorted(standalone_owners)))
expect_fail(lambda:wiring(common,viewer.replace("llimage;llmath;llcommon;ll::boost;ll::openssl","llimage;llmath;ll::boost;ll::openssl"),
                          boost,top,helper,runtime,standalone,city_standalone))
expect_fail(lambda:wiring(common,viewer,boost+"\nfind_library(BOOST_JSON_LIBRARY NAMES boost_json)\n",
                          top,helper,runtime,standalone,city_standalone))
expect_fail(lambda:wiring(common,viewer,boost,top,helper,runtime,standalone.replace('"-lcrypto"','"-lcrypto","-lboost_json"'),city_standalone))
expect_fail(lambda:wiring(common,viewer.replace("formeworldpackageintegrity.cpp;formeworldroadsource.cpp;formeworldroadnative.cpp",
                          "formeworldpackageintegrity.cpp;formeworldroadnative.cpp"),boost,top,helper,runtime,standalone,city_standalone))
expect_fail(lambda:wiring(common,viewer.replace("llimage;llmath;llcommon;ll::boost;ll::openssl",
                          "llmath;llcommon;ll::boost;ll::openssl"),boost,top,helper,runtime,standalone,city_standalone))
scope="explicit source subset (not whole-checkout)" if args.explicit_source_export else "checkout/archive source tree"
print(f"Boost.JSON source ownership/link wiring PASS: {scope}, {count} scanned source files, {len(consumers)} textual consumer files, pinned {version}, 7 negative controls.")
print(f"Production owner: {OWNER}; standalone isolated owners: {sorted(STANDALONE_OWNERS)}. Native link/build NOT tested.")
