#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Synthetic supplied byte inventory SHA-256 and install metadata checks."""
from pathlib import Path
import subprocess
import tempfile

ROOT=Path(__file__).resolve().parents[2]
VIEW=ROOT/"indra/newview"
fixture=r'''
#include "formeworldpackageintegrity.h"
#include <cassert>
#include <iostream>
#include <string>
#include <vector>
using namespace ForMeWorldPackageIntegrity;
int main()
{
    constexpr std::string_view abc_hash="ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
    constexpr std::string_view empty_hash="e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855";
    constexpr std::string_view binary_hash="dc1114cd074914bd872cc1f9a23ec910ea2203bc79779ab2e17da25782a624fc";
    constexpr std::string_view zeros_hash="83ee47245398adee79bd9c0a8bc57b821e92aba10f5f9ade8a5d1fae4d8c4302";
    const std::string abc="abc", bad="abd", binary("abc\0",4);
    auto bytes=[](const std::string& value){return std::as_bytes(std::span{value.data(),value.size()});};
    const std::array<DeclaredFile,3> declared{{{"a",abc_hash},{"b/empty",empty_hash},{"c.bin",binary_hash}}};
    const std::array<SuppliedFile,3> supplied{{{"c.bin",bytes(binary)},{"a",bytes(abc)},{"b/empty",{}}}};
    assert(contentsMatch(declared,supplied));
    assert(!contentsMatch({},{}));
    assert(!contentsMatch(declared,std::span{supplied}.first(2)));
    auto d=declared; auto f=supplied;
    f[1].bytes=bytes(bad); assert(!contentsMatch(d,f)); f=supplied;
    f[1].name="unknown"; assert(!contentsMatch(d,f)); f=supplied;
    f[1]=f[0]; assert(!contentsMatch(d,f)); f=supplied;
    d[1]=d[0]; assert(!contentsMatch(d,f)); d=declared;
    d[0].sha256=empty_hash; assert(!contentsMatch(d,f)); d=declared;
    d[0].sha256="short"; assert(!contentsMatch(d,f)); d=declared;
    const std::string upper(64,'A'); d[0].sha256=upper; assert(!contentsMatch(d,f)); d=declared;
    for (std::string_view invalid:{"../bad","/absolute","a//b","a/./b","a/../b","a\\b","C:bad","world/world.manifest.json"})
    {
        d[0].name=invalid; f[1].name=invalid; assert(!contentsMatch(d,f));
    }
    d=declared; f=supplied;
    const std::string long_name(513,'a'); d[0].name=long_name; f[1].name=long_name;
    assert(!contentsMatch(d,f));
    const std::vector<DeclaredFile> too_many(ForMeWorldPackageIndex::MAX_FILES+1);
    const std::vector<SuppliedFile> too_many_files(too_many.size());
    assert(!contentsMatch(too_many,too_many_files));

    const std::vector<std::byte> zero_data(MAX_FILE_BYTES+1);
    const std::span<const std::byte> at_limit(zero_data.data(),MAX_FILE_BYTES);
    const std::array<DeclaredFile,1> one{{{"large",zeros_hash}}};
    std::array<SuppliedFile,1> chunk{{{"large",at_limit}}};
    assert(contentsMatch(one,chunk));
    chunk[0].bytes=zero_data; assert(!contentsMatch(one,chunk));
    std::vector<std::string> names;
    for (int i=0;i<9;++i) names.push_back("synthetic/file"+std::to_string(i));
    std::vector<DeclaredFile> many;
    std::vector<SuppliedFile> many_files;
    for (const auto& name:names)
    {
        many.push_back({name,zeros_hash}); many_files.push_back({name,at_limit});
    }
    assert(contentsMatch(std::span{many}.first(8),std::span{many_files}.first(8)));
    assert(!contentsMatch(many,many_files));

    const PackageIdentity identity{"forme.world.base","0.1.0","source-bootstrap",abc_hash};
    const InstallPointer pointer{"forme.world.base","0.1.0","source-bootstrap",abc_hash,"packages/forme.world.base/0.1.0"};
    assert(pointerMetadataMatches(identity,pointer));
    auto p=pointer; auto i=identity;
    p.version="0.2.0"; assert(!pointerMetadataMatches(i,p)); p=pointer;
    p.package_id="forme.world.other"; assert(!pointerMetadataMatches(i,p)); p=pointer;
    p.claimed_manifest_hash=empty_hash; assert(!pointerMetadataMatches(i,p)); p=pointer;
    p.scope="runtime-world"; assert(!pointerMetadataMatches(i,p)); p=pointer;
    for (std::string_view path:{"../bad","/packages/forme.world.base/0.1.0","packages/forme.world.base/0.1.0/","packages/forme.world.base/0.1.1","packages\\forme.world.base\\0.1.0"})
    {
        p.install_path=path; assert(!pointerMetadataMatches(i,p));
    }
    p=pointer; i.scope="runtime-world"; p.scope=i.scope; assert(!pointerMetadataMatches(i,p));
    i=identity; p=pointer; i.claimed_manifest_hash=""; p.claimed_manifest_hash=""; assert(!pointerMetadataMatches(i,p));
    i=identity; p=pointer; i.package_id="../bad"; p.package_id=i.package_id; assert(!pointerMetadataMatches(i,p));
    std::cout << "Supplied SHA-256 inventory, byte bounds and install pointer metadata PASS\n";
}
'''
with tempfile.TemporaryDirectory() as d:
    cpp=Path(d)/"package_integrity.cpp"; binary=Path(d)/"package_integrity"
    cpp.write_text(fixture)
    subprocess.run(["c++","-std=c++20","-Wall","-Wextra","-Werror","-I",str(VIEW),str(cpp),
                    str(VIEW/"formeworldpackageintegrity.cpp"),"-lcrypto","-o",str(binary)],check=True)
    subprocess.run([str(binary)],check=True)
