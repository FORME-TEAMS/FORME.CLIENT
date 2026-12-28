#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Atomic lifecycle metadata + exact native hook placement; no GL context claim."""
from pathlib import Path
import subprocess
import tempfile

ROOT=Path(__file__).resolve().parents[2]
RENDER=ROOT/'indra/llrender'
VIEW=ROOT/'indra/newview'
source=(RENDER/'llgl.cpp').read_text()
header=(RENDER/'llgl.h').read_text()
window=(VIEW/'llviewerwindow.cpp').read_text()
init=source.split('bool LLGLManager::initGL()',1)[1].split('void LLGLManager::',1)[0]
assert 'if (mInited)' in init and init.index('if (mInited)')<init.index('ForMeGLContextGeneration::Initialization generation(')<init.index('initGLStates();')<init.index('generation.publish();')<init.index('return true;')
shutdown=source.split('void LLGLManager::shutdownGL()',1)[1]
assert shutdown.lstrip().startswith('{\n    retireRenderContextGeneration();\n    if (mInited)')
assert 'std::uint64_t renderContextGeneration() const noexcept;' in header and 'void retireRenderContextGeneration() noexcept;' in header
for name in ('shutdownGL','stopGL'):
    body=window.split(f'void LLViewerWindow::{name}()',1)[1]
    assert body.lstrip().startswith('{\n    gGLManager.retireRenderContextGeneration();')
restore=window.split('void LLViewerWindow::restoreGL(',1)[1].split('void LLViewerWindow::initFonts(',1)[0]
assert 'llassert(false);' in restore and 'generation.publish' not in restore and 'beginInitialization' not in restore
mac=(ROOT/'indra/llwindow/llwindowmacosx.cpp').read_text().split('void LLWindowMacOSX::destroyContext()',1)[1].split('LLWindowMacOSX::~LLWindowMacOSX()',1)[0]
assert mac.index('CGLSetCurrentContext(NULL)')<mac.index('gGLManager.shutdownGL()')<mac.index('CGLDestroyContext(mContext)')
win=(ROOT/'indra/llwindow/llwindowwin32.cpp').read_text().split('bool LLWindowWin32::switchContext(',1)[1]
assert win.index('gGLManager.shutdownGL()')<win.index('wglMakeCurrent(NULL, NULL)')
for name in ('llwindowsdl.cpp','llwindowsdl2.cpp'):
    s=(ROOT/'indra/llwindow'/name).read_text().split('void LLWindowSDL::destroyContext()',1)[1].split('LLWindowSDL::~LLWindowSDL()',1)[0]
    assert s.index('gGLManager.shutdownGL()')<s.index('SDL_QuitSubSystem(SDL_INIT_VIDEO)')
assert 'formeworldglcontextgeneration.h' in (RENDER/'CMakeLists.txt').read_text()
fixture=r'''
#include "formeworldglcontextgeneration.h"
#include <cassert>
#include <thread>
#include <optional>
#include <atomic>
#include <iostream>
using namespace ForMeGLContextGeneration;
int main()
{
    Generation g;assert(!g.active() && !g.current(0) && !g.publish(0) && !g.cancel(0));
    const auto a=g.beginInitialization();assert(a==1 && !g.active() && !g.beginInitialization());
    g.retire();g.retire();assert(!g.publish(a) && !g.cancel(a) && !g.active());
    const auto b=g.beginInitialization();assert(b==2 && !g.cancel(a) && !g.publish(a));
    assert(g.publish(b) && g.current(b) && !g.publish(b) && !g.cancel(b) && !g.beginInitialization());
    g.retire();assert(!g.current(b) && !g.active());
    {Initialization guard(&g);assert(!g.active());} // failed init scope
    const auto d=g.beginInitialization();assert(d==4 && g.publish(d));g.retire();
    std::optional<Initialization<Generation>> older;older.emplace(&g);g.retire();
    const auto fresh=g.beginInitialization();assert(fresh==6);older.reset();assert(g.publish(fresh) && g.current(fresh));g.retire();
    {Initialization guard(&g);assert(guard.publish() && g.active()==7 && !guard.publish());}assert(g.active()==7);g.retire();
    BasicGeneration<2> exhausted;auto x=exhausted.beginInitialization();assert(x==1 && exhausted.publish(x));exhausted.retire();
    x=exhausted.beginInitialization();assert(x==2 && exhausted.cancel(x));assert(!exhausted.beginInitialization());exhausted.retire();assert(!exhausted.beginInitialization() && !exhausted.publish(2));
    std::atomic<int> phase{0};Ticket old=0;
    std::thread worker([&]{old=g.beginInitialization();phase.store(1);while(phase.load()!=2) std::this_thread::yield();assert(!g.publish(old) && !g.cancel(old));});
    while(phase.load()!=1) std::this_thread::yield();
    assert(old==8);
    g.retire();const auto newer=g.beginInitialization();assert(newer==9 && g.publish(newer));phase.store(2);worker.join();assert(g.current(newer));g.retire();
    for (Ticket i=10;i<10010;++i) {const auto t=g.beginInitialization();assert(t==i && !g.active() && g.publish(t) && g.current(t));g.retire();assert(!g.current(t));}
    std::cout << "PASS atomic context generation: exact-ticket cancellation, stale/concurrent rejection, overflow fail-closed, 10000 ordered lifecycles; native hooks source-checked, no GL context executed\n";
}
'''
with tempfile.TemporaryDirectory() as work:
    work=Path(work);cpp=work/'epoch.cpp';binary=work/'epoch';cpp.write_text(fixture,encoding='utf-8')
    subprocess.run(['c++','-std=c++20','-Wall','-Wextra','-Werror','-pthread','-I',str(RENDER),str(cpp),'-o',str(binary)],check=True)
    subprocess.run([str(binary)],check=True)
