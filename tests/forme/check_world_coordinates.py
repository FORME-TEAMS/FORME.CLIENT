#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Pure render-coordinate contract; no viewer, scene, GPU or server."""
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
VIEW = ROOT / "indra/newview"
assert "formeworldcoordinates.h" in (VIEW / "CMakeLists.txt").read_text()
fixture = r"""
#include "formeworldcoordinates.h"
#include <cassert>
#include <iostream>
using namespace ForMeWorldCoordinates;
int main()
{
    const GlobalPosition zero{0,0,0};
    const double inf = std::numeric_limits<double>::infinity();
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double max = std::numeric_limits<double>::max();
    const double fmax = std::numeric_limits<float>::max();
    assert((toRenderLocal({6272.25,3136.5,50},{6144,3072,0}) == RenderPosition{128.25f,64.5f,50}));
    assert((toRenderLocal({-10,20,-30},{5,-10,20}) == RenderPosition{-15,30,-50}));
    assert((toRenderLocal(zero,zero) == RenderPosition{0,0,0}));
    assert((toRenderLocal({1073741824.125,-1073741824.25,0},{1073741824,-1073741824,0}) == RenderPosition{.125f,-.25f,0}));
    assert((toRenderLocal({max,0,0},{max,0,0}) == RenderPosition{0,0,0}));
    assert((toRenderLocal({fmax,-fmax,0},zero) == RenderPosition{static_cast<float>(fmax),static_cast<float>(-fmax),0}));
    assert(!toRenderLocal({std::nextafter(fmax,inf),0,0},zero));
    assert(!toRenderLocal({max,0,0},{-max,0,0}));
    for (double invalid : {nan,inf,-inf})
        for (std::size_t axis = 0; axis < 3; ++axis)
        {
            GlobalPosition bad = zero;
            bad[axis] = invalid;
            assert(!toRenderLocal(bad,zero) && !toRenderLocal(zero,bad));
            assert(!needsRebase(bad,zero) && !needsRebase(zero,bad));
        }
    assert(!needsRebase({max,0,0},{-max,0,0}));
    assert(needsRebase(zero,zero) == false);
    assert(needsRebase({10000,0,0},zero) == false);
    assert(needsRebase({-10000,0,0},zero) == false);
    assert(needsRebase({std::nextafter(10000.0,0.0),0,0},zero) == false);
    assert(needsRebase({std::nextafter(10000.0,inf),0,0},zero) == true);
    assert(needsRebase({6000,8000,0},zero) == false);
    assert(needsRebase({6000,-8000,1},zero) == true);
    assert(needsRebase({0,0,10001},zero) == true);
    assert(needsRebase({max,max,max},zero) == true);
    const GlobalPosition origin_a{6144,3072,0}, origin_b{7168,4096,128};
    std::size_t cases = 0;
    for (int x = -64; x <= 64; ++x)
        for (int y = -64; y <= 64; ++y)
        {
            const GlobalPosition global{7168+x*.125,4096+y*.125,128+x*.25};
            const auto a = toRenderLocal(global,origin_a), b = toRenderLocal(global,origin_b);
            assert(a && b);
            for (std::size_t axis = 0; axis < 3; ++axis)
            {
                assert(origin_a[axis]+(*a)[axis] == global[axis]);
                assert(origin_b[axis]+(*b)[axis] == global[axis]);
                assert(static_cast<double>((*a)[axis])-(*b)[axis] == origin_b[axis]-origin_a[axis]);
            }
            ++cases;
        }
    std::cout << "Render coordinate golden vectors and " << cases << " two-origin cases PASS\n";
}
"""
with tempfile.TemporaryDirectory() as d:
    cpp=Path(d)/"coordinates.cpp"; binary=Path(d)/"coordinates"
    cpp.write_text(fixture)
    subprocess.run(["c++","-std=c++20","-Wall","-Wextra","-Werror","-I",str(VIEW),str(cpp),"-o",str(binary)],check=True)
    subprocess.run([str(binary)],check=True)
