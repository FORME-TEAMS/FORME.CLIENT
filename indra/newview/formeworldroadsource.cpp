/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldroadnative.h"
#include "formeworldroadjson.h"

namespace ForMeWorldRoadNative
{
namespace
{
bool sourceInput(const SuppliedSource& input,std::size_t max_bytes)
{
    return !input.bytes.empty() && input.bytes.size()<=max_bytes &&
        ForMeWorldRoadProjection::Detail::validDigest(input.sha256);
}
}
std::optional<Stage> Stage::buildSourcePaintMipCorridor(const SuppliedSource& ribbon_input,
    const SuppliedSource& shoulder_input,const SuppliedSource& paint_input,const Snapshot& frame,
    std::size_t first_section,std::size_t section_count,std::size_t width,std::size_t height)
{
    using namespace ForMeWorldRoadJson;
    // Enforce each limit before adding lengths; no sum overflow, no parsing
    // or image allocation for a rejected byte budget or impossible interval.
    if (!sourceInput(ribbon_input,MAX_RIBBON_BYTES) ||
        !sourceInput(shoulder_input,MAX_SHOULDER_BYTES) ||
        !sourceInput(paint_input,MAX_MARKING_BYTES) ||
        ribbon_input.bytes.size()+shoulder_input.bytes.size()+paint_input.bytes.size()>MAX_SOURCE_BYTES ||
        !ForMeWorldRoadPaint::Detail::validDimension(width) ||
        !ForMeWorldRoadPaint::Detail::validDimension(height) ||
        first_section>=ForMeWorldRoadPaint::MAX_STATIONS-1 || section_count==0 ||
        section_count>ForMeWorldRoadPaint::MAX_STATIONS-1-first_section) return std::nullopt;

    // Each admitted owner binds to this same exact road byte digest. All are
    // scoped locals; no decoded spans or input string_views escape into Stage.
    const auto ribbon=decode(ribbon_input.bytes,ribbon_input.sha256);
    if (!ribbon || ribbon->verifiedSourceSha256()!=ribbon_input.sha256) return std::nullopt;
    const auto strip=ribbon->view();
    const auto total=strip.vertices.size()/2-1;
    if (first_section>=total || section_count>total-first_section) return std::nullopt;
    const auto shoulders=decodeShoulders(shoulder_input.bytes,*ribbon,shoulder_input.sha256);
    if (!shoulders || shoulders->verifiedSourceSha256()!=shoulder_input.sha256) return std::nullopt;
    const auto paint=decodePaint(paint_input.bytes,*ribbon,paint_input.sha256);
    if (!paint || paint->verifiedSourceSha256()!=paint_input.sha256) return std::nullopt;

    auto stage=buildPaintMipCorridor(strip,shoulders->view(),paint->view(),
        *ribbon->verifiedSourceSha256(),frame,first_section,section_count,width,height);
    if (!stage || stage->surfaces().size()!=3 || !stage->paintImages() ||
        stage->paintMask() || stage->paintImages()->levels()==0 || !stage->matchesFrame(frame)) return std::nullopt;
    // Record only owned digests, no original bytes, source geometry or trust
    // token. This is the one opt-in builder that returns this provenance.
    stage->mSourcePins.emplace(SourcePins{*ribbon->verifiedSourceSha256(),
        std::string(*shoulders->verifiedSourceSha256()),std::string(paint->verifiedSourceSha256())});
    return stage;
}
}
