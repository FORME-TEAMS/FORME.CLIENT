#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Check guarded native JPEG TLS target and standalone compiler/thread isolation."""
from pathlib import Path
import subprocess
import tempfile
ROOT=Path(__file__).resolve().parents[2]
image=ROOT/'indra/llimage'
header=(image/'llimagejpeg.h').read_text();source=(image/'llimagejpeg.cpp').read_text()
assert '#if !LL_ARM64\n    static thread_local jmp_buf sSetjmpBuffer;' in header
assert '#if !LL_ARM64\nthread_local jmp_buf LLImageJPEG::sSetjmpBuffer;' in source
assert 'longjmp(sSetjmpBuffer, 1)' in source
assert source.count('setjmp(sSetjmpBuffer)')==3
fixture=r'''
#include <atomic>
#include <csetjmp>
#include <cassert>
#include <cstdint>
#include <thread>
#include <array>
#include <iostream>
thread_local std::jmp_buf target;
std::atomic<int> waiting{0},done{0};
std::array<std::uintptr_t,2> addresses{};
void worker(unsigned id)
{
    addresses[id]=reinterpret_cast<std::uintptr_t>(&target);
    if (setjmp(target)==0)
    {
        waiting.fetch_add(1);
        while(waiting.load()!=2) std::this_thread::yield();
        std::longjmp(target,1);
    }
    done.fetch_add(1);
}
int main()
{
    std::thread a(worker,0),b(worker,1);a.join();b.join();
    assert(done.load()==2 && addresses[0]!=addresses[1]);
    std::cout << "PASS JPEG guarded thread-local abort target syntax/isolation, standalone only; native libjpeg and ARM64 error path not exercised\n";
}
'''
with tempfile.TemporaryDirectory() as work:
    work=Path(work);cpp=work/'jpeg_tls.cpp';binary=work/'jpeg_tls';cpp.write_text(fixture,encoding='utf-8')
    subprocess.run(['c++','-std=c++20','-Wall','-Wextra','-Werror','-pthread',str(cpp),'-o',str(binary)],check=True)
    subprocess.run([str(binary)],check=True)
