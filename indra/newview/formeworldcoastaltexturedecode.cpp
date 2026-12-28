/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldcoastaltexturedecode.h"
#include <png.h>
namespace ForMeWorldCoastalTextureDecode
{
namespace
{
struct Image
{
    png_image value{};
    Image(){value.version=PNG_IMAGE_VERSION;}
    ~Image(){png_image_free(&value);}
    Image(const Image&)=delete;Image& operator=(const Image&)=delete;
};
// Only approved exact untagged 1024x1024 RGB8/gray8 bytes; no gamma,
// palette, alpha or orientation inference. Simplified libpng API reads into
// a positive stride (top-down) in the original color/gray format. Exact
// independent decoded SHA must match, even if a platform codec differs.
bool decodeMap(const Source::Coast::Integrity::SuppliedFile& file,std::size_t material,std::size_t map,std::vector<std::uint8_t>& rows)
{
    namespace Integrity=Source::Coast::Integrity;
    const auto& spec=Source::FILES[3+4*material+map];
    if (file.name!=spec.path || file.bytes.size()!=spec.size) return false;
    const std::array<Integrity::DeclaredFile,1> expected{{{spec.path,spec.sha}}};
    const std::array<Integrity::SuppliedFile,1> supplied{{file}};
    if (!Integrity::contentsMatch(expected,supplied)) return false;
    Image png;
    const auto format=map==2?PNG_FORMAT_GRAY:PNG_FORMAT_RGB;
    if (!png_image_begin_read_from_memory(&png.value,file.bytes.data(),file.bytes.size()) || png.value.width!=Mips::SIDE || png.value.height!=Mips::SIDE || png.value.format!=format || png.value.warning_or_error) return false;
    png.value.format=format;const std::size_t stride=(map==2?1u:3u)*Mips::SIDE;
    rows.resize(stride*Mips::SIDE);
    if (!png_image_finish_read(&png.value,nullptr,rows.data(),static_cast<png_int_32>(stride),nullptr) || png.value.warning_or_error) return false;
    const std::array<Integrity::DeclaredFile,1> raw{{{spec.path,RAW_SHA[3*material+map]}}};
    const std::array<Integrity::SuppliedFile,1> decoded{{{spec.path,std::as_bytes(std::span<const std::uint8_t>(rows))}}};
    return Integrity::contentsMatch(raw,decoded);
}
bool gravelShape(const Mips::Chain& c)
{return c.material_id==Source::GRAVEL_ID && c.manifest_sha256==Source::GRAVEL_SHA && c.base_png_sha256==Source::GRAVEL_PNG[0] && c.normal_png_sha256==Source::GRAVEL_PNG[1] && c.roughness_png_sha256==Source::GRAVEL_PNG[2] && Mips::Detail::chainShape(c);}
}
std::optional<Owner> Owner::decode(const Source::Owner& source)
{
    try
    {
        Owner out;
        for (std::size_t m=0;m<2;++m) for (std::size_t k=0;k<3;++k)
        {
            const auto encoded=source.encodedMap(m,k);
            if (!encoded || !decodeMap(*encoded,m,k,out.mRows[3*m+k])) return std::nullopt;
        }
        if (!out.decoded()) return std::nullopt;
        return std::optional<Owner>{std::move(out)};
    }
    catch (const std::bad_alloc&) {return std::nullopt;}
}
bool Owner::decoded() const
{
    for (std::size_t i=0;i<6;++i) if (mRows[i].size()!=(i%3==2?1u:3u)*Mips::PIXELS) return false;
    return true;
}
std::optional<Mips::Input> Owner::input(std::size_t m) const &
{
    if (m>1 || !decoded()) return std::nullopt;
    const auto first=3*m;const auto file=3+4*m;
    return Mips::Input{m==0?Source::Asphalt::MATERIAL_ID:Source::GRAVEL_ID,m==0?Source::Asphalt::MANIFEST_SHA:Source::GRAVEL_SHA,
        Source::FILES[file].sha,Source::FILES[file+1].sha,Source::FILES[file+2].sha,Mips::SIDE,Mips::SIDE,mRows[first],mRows[first+1],mRows[first+2]};
}
std::optional<Chains> Owner::buildMips(const Source::Packet& packet,const Snapshot& frame) const
{
    if (!decoded() || !packet.matchesFrame(frame) || packet.asphalt.source_road_sha256!=Source::Coast::RIBBON_SHA || frame.identity.version!="0.1.1" || frame.identity.package_id!="forme.world.coastal-source") return std::nullopt;
    try
    {
        const auto asphalt=input(0),gravel=input(1);if (!asphalt || !gravel) return std::nullopt;
        auto a=Mips::build(*asphalt,Source::Asphalt::MANIFEST_SHA);if (!a || !Mips::matchesMaterial(*a,packet.asphalt)) return std::nullopt;
        // Both material IDs, manifest and map digests came only from this
        // byte-matched owner; no arbitrary caller labels admitted here.
        auto g=Mips::Detail::buildPixels(*gravel);if (!g || !gravelShape(*g)) return std::nullopt;
        return Chains{std::move(*a),std::move(*g)};
    }
    catch (const std::bad_alloc&) {return std::nullopt;}
}
std::optional<Chains> Owner::buildSelectedMips(const Source::SelectedPacket& packet,const Snapshot& frame) const
{
    if (!packet.matchesFrame(frame) || packet.intervals().empty()) return std::nullopt;
    // All intervals are exact bindings of the same two immutable material
    // sources. The existing per-road mip core depends on the material pins,
    // not on the original chainage interval or its analytic marking images.
    return buildMips(packet.intervals().front(),frame);
}
}
