#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""POSIX supplied directory FD reader, synthetic temporary fixtures only."""
from pathlib import Path
import hashlib
import os
import subprocess
import tempfile

ROOT=Path(__file__).resolve().parents[2]
VIEW=ROOT/"indra/newview"
fixture=r'''
#include "formeworldpackagedirectory.h"
#include <cassert>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string_view>
using namespace ForMeWorldPackageIntegrity;
using namespace ForMeWorldPackageDirectory;
int main(int argc,char** argv)
{
    assert(argc==3);
    const std::string_view mode=argv[2];
    const int fd=::open(argv[1],O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);
    assert(fd>=0);
    constexpr std::string_view abc="ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
    constexpr std::string_view empty="e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855";
    const std::array<DeclaredFile,2> expected{{{"a",abc},{"nested/b",empty}}};
    const auto offset=::lseek(fd,0,SEEK_CUR);
    const bool match=contentsMatchDirectory(fd,expected);
    assert(match==(mode=="accept"));
    struct stat still_open{};
    assert(::fstat(fd,&still_open)==0 && S_ISDIR(still_open.st_mode));
    if (offset>=0) assert(::lseek(fd,0,SEEK_CUR)==offset);
    assert(!contentsMatchDirectory(-1,expected));
    assert(!contentsMatchDirectory(fd,{}));
    auto duplicate=expected; duplicate[1]=duplicate[0];
    assert(!contentsMatchDirectory(fd,duplicate));
    auto wrong=expected; wrong[0].sha256=empty;
    assert(!contentsMatchDirectory(fd,wrong));
    auto unsafe=expected; unsafe[0].name="../outside";
    assert(!contentsMatchDirectory(fd,unsafe));
    assert(::close(fd)==0);
}
'''
if os.name!="posix":
    raise SystemExit("POSIX fixture requires POSIX; Windows reader is unsupported")
with tempfile.TemporaryDirectory() as d:
    temp=Path(d)
    cpp=temp/"directory.cpp"; binary=temp/"directory"
    cpp.write_text(fixture)
    subprocess.run(["c++","-std=c++20","-Wall","-Wextra","-Werror","-I",str(VIEW),str(cpp),
                    str(VIEW/"formeworldpackagedirectory.cpp"),str(VIEW/"formeworldpackageintegrity.cpp"),
                    "-lcrypto","-o",str(binary)],check=True)
    cases=0
    def baseline(label):
        root=temp/label
        root.mkdir(mode=0o700)
        (root/"nested").mkdir(mode=0o700)
        (root/"world").mkdir(mode=0o700)
        (root/"a").write_bytes(b"abc")
        (root/"nested/b").write_bytes(b"")
        # Even malformed text is not read/treated as a verified manifest here.
        (root/"world/world.manifest.json").write_bytes(b"not a manifest")
        for path in (root/"a",root/"nested/b",root/"world/world.manifest.json"):
            path.chmod(0o600)
        return root
    def run(root, accept=False):
        global cases
        subprocess.run([str(binary),str(root),"accept" if accept else "reject"],check=True,timeout=10)
        cases+=1
    run(baseline("normal"),True)
    root=baseline("empty-dir"); (root/"unused").mkdir(mode=0o700); run(root,True)
    root=baseline("wrong-bytes"); (root/"a").write_bytes(b"abd"); run(root)
    root=baseline("missing-file"); (root/"a").unlink(); run(root)
    root=baseline("missing-manifest"); (root/"world/world.manifest.json").unlink(); run(root)
    root=baseline("extra"); (root/"unknown").write_bytes(b"extra"); run(root)
    root=baseline("leaf-link"); (root/"a").unlink(); (root/"a").symlink_to(root/"nested/b"); run(root)
    root=baseline("ancestor-link"); (root/"nested/b").unlink(); (root/"nested").rmdir(); outside=temp/"outside"; outside.mkdir(mode=0o700); (outside/"b").write_bytes(b""); (root/"nested").symlink_to(outside,target_is_directory=True); run(root)
    root=baseline("manifest-link"); (root/"world/world.manifest.json").unlink(); (root/"world/world.manifest.json").symlink_to(root/"a"); run(root)
    root=baseline("hardlink"); os.link(root/"a",temp/"other-link"); run(root)
    root=baseline("fifo"); (root/"a").unlink(); os.mkfifo(root/"a",0o600); run(root)
    root=baseline("root-perm"); root.chmod(0o770); run(root); root.chmod(0o700)
    root=baseline("file-perm"); (root/"a").chmod(0o660); run(root)
    root=baseline("dir-perm"); (root/"nested").chmod(0o770); run(root)
    root=baseline("too-big");
    with (root/"a").open("wb") as stream:
        stream.truncate(32*1024*1024+1)
    run(root)
    root=baseline("deep"); p=root
    for _ in range(17):
        p=p/"d"; p.mkdir(mode=0o700)
    run(root)
    print(f"Supplied directory FD: {cases} synthetic acceptance/rejection cases PASS")
