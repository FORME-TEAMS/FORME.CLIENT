/** Copyright (c) 2026 ForMe.World contributors. LGPL-2.1-or-later. */
#include "formefurniturepreview.h"

#include <cassert>
#include <limits>

int main()
{
    using ForMeFurniturePreview::compression;
    const auto near = [](float a, float b) { return std::abs(a - b) < 1e-6f; };
    const auto preview = compression(-0.2f, 0.6f, 2.f, 0.4);
    assert(preview.active() && near(preview.factor, 0.75f));
    assert(near(-0.2f * preview.factor + preview.offset, -0.2f));
    assert(near(0.6f * preview.factor + preview.offset, 0.4f));
    assert(std::abs(preview.appliedMeters - 0.4) < 1e-6);

    const auto limit = compression(0.2f, 0.5f, 1.f, 5.);
    assert(near(limit.factor, 0.05f));
    assert(std::abs(limit.appliedMeters - 0.285) < 1e-6);
    assert(near(0.2f * limit.factor + limit.offset, 0.2f));
    assert(0.5f * limit.factor + limit.offset <= 0.5f);

    assert(!compression(0.f, 1.f, 2.f, 0).active());
    assert(!compression(0.f, 1.f, -2.f, 0.1).active());
    assert(!compression(1.f, 1.f, 2.f, 0.1).active());
    assert(!compression(0.f, 1.f, 2.f, std::numeric_limits<double>::quiet_NaN()).active());
    assert(!compression(0.f, std::numeric_limits<float>::infinity(), 2.f, 0.1).active());

    using ForMeFurniturePreview::surface;
    using ForMeFurniturePreview::uniform;
    const auto uniform_surface = surface(-0.2f, 0.6f, 2.f, uniform(0.4));
    assert(!uniform_surface.localized());
    assert(uniform_surface.compressionAt(0.f, 0.f).factor == preview.factor);
    assert(uniform_surface.compressionAt(0.5f, -0.5f).offset == preview.offset);

    const auto zoned = surface(-0.5f, 0.5f, 2.f, {{0.8, 0.0, 0.0, 0.4}, std::nullopt});
    assert(zoned.localized());
    assert(std::abs(zoned.compressionAt(-0.5f, -0.5f).appliedMeters - 0.8) < 1e-6);
    assert(zoned.compressionAt(0.5f, -0.5f).appliedMeters == 0.);
    assert(zoned.compressionAt(-0.5f, 0.5f).appliedMeters == 0.);
    assert(std::abs(zoned.compressionAt(0.5f, 0.5f).appliedMeters - 0.4) < 1e-6);
    assert(std::abs(zoned.compressionAt(0.f, 0.f).appliedMeters - 0.3) < 1e-6);
    const auto bottom = zoned.transform(0.f, -0.25f, -0.5f);
    assert(std::abs(-0.5f * bottom.factor + bottom.offset + 0.5f) < 1e-6);
    assert(bottom.gradientX == 0.f && bottom.gradientY == 0.f);

    const auto top = zoned.transform(0.f, -0.25f, 0.5f);
    assert(std::abs(top.gradientX - 0.25f) < 1e-6);
    assert(std::abs(top.gradientY - 0.1f) < 1e-6);
    assert(zoned.transform(-1.f, -0.25f, 0.5f).gradientX == 0.f);
    assert(!surface(-0.5f, 0.5f, 1.f, {{0.2, -0.1, 0.0, 0.4}, std::nullopt}).localized());
    const auto bounded = surface(-0.5f, 0.5f, 1.f, {{25.0, 0.0, 0.0, 0.0}, std::nullopt});
    assert(std::abs(bounded.compressionAt(-0.5f, -0.5f).factor - 0.05f) < 1e-6);
    using ForMeFurniturePreview::MiddleDepths;
    using ForMeFurniturePreview::SurfaceDepths;
    const SurfaceDepths mattress{{0., 0., 0., 0.}, MiddleDepths{0.4, 0.2}};
    const auto threeRows = surface(-0.5f, 0.5f, 2.f, mattress);
    assert(threeRows.localized() && ForMeFurniturePreview::active(mattress));
    assert(near(threeRows.compressionAt(-0.5f, 0.f).appliedMeters, 0.4f));
    assert(near(threeRows.compressionAt(0.5f, 0.f).appliedMeters, 0.2f));
    assert(near(threeRows.compressionAt(0.f, -0.25f).appliedMeters, 0.15f));
    assert(near(threeRows.compressionAt(0.f, 0.25f).appliedMeters, 0.15f));
    assert(threeRows.compressionAt(0.f, 0.5f).appliedMeters == 0.);
    assert(threeRows.compressionAt(0.f, -0.5f).appliedMeters == 0.);
    assert(near(threeRows.transform(0.f, -0.25f, 0.5f).gradientY, -0.3f));
    assert(near(threeRows.transform(0.f, 0.25f, 0.5f).gradientY, 0.3f));
    assert(threeRows.transform(0.f, 0.f, 0.5f).gradientY == 0.f);
    const auto blend = surface(-0.5f, 0.5f, 2.f, {mattress.corners, mattress.middle, 0.5f});
    assert(near(blend.compressionAt(0.f, 0.f).appliedMeters, 0.15f));
    using ForMeFurniturePreview::clearanceLift;
    assert(near(threeRows.deformedHeight(-0.5f, 0.f, 0.5f), 0.3f));
    assert(near(threeRows.deformedHeight(-0.5f, 0.f, -0.5f), -0.5f));
    assert(near(clearanceLift(0.08, 0.12, 0.12), 0.04f));
    assert(near(clearanceLift(-0.2, 0.12, 0.03), 0.03f));
    assert(clearanceLift(0.2, 0.12, 0.12) == 0.);
    assert(clearanceLift(std::numeric_limits<double>::quiet_NaN(), 0.12, 0.12) == 0.);
    assert(clearanceLift(0.08, 0., 0.12) == 0.);
    using ForMeFurniturePreview::SurfaceVertex;
    const auto sparse = threeRows.triangleHeight(0.f, 0.f,
        SurfaceVertex{-0.5f, -0.5f, 0.5f}, SurfaceVertex{0.5f, -0.5f, 0.5f}, SurfaceVertex{0.f, 0.5f, 0.5f});
    assert(sparse && near(*sparse, 0.5f));
    assert(near(threeRows.deformedHeight(0.f, 0.f, 0.5f), 0.35f));
    const auto triangle = threeRows.triangleHeight(0.f, 0.25f,
        SurfaceVertex{-0.5f, 0.f, 0.5f}, SurfaceVertex{0.5f, 0.f, 0.5f}, SurfaceVertex{0.f, 0.5f, 0.5f});
    assert(triangle && near(*triangle, 0.425f));
    const auto underside = threeRows.triangleHeight(0.f, 0.25f,
        SurfaceVertex{-0.5f, -0.5f, 0.45f}, SurfaceVertex{0.5f, -0.5f, 0.45f}, SurfaceVertex{0.f, 0.5f, 0.45f});
    assert(underside && *underside > *triangle);
    assert(!threeRows.triangleHeight(0.5f, 0.5f,
        SurfaceVertex{-0.5f, 0.f, 0.5f}, SurfaceVertex{0.5f, 0.f, 0.5f}, SurfaceVertex{0.f, 0.5f, 0.5f}));
    assert(!threeRows.triangleHeight(0.f, 0.f,
        SurfaceVertex{0.f, 0.f, 0.f}, SurfaceVertex{0.f, 0.f, 1.f}, SurfaceVertex{0.f, 1.f, 1.f}));
    const auto invalid = surface(-0.5f, 0.5f, 1.f, {{}, MiddleDepths{0., -0.1}});
    assert(!invalid.localized() && invalid.compressionAt(0.f, 0.f).appliedMeters == 0.);
}
