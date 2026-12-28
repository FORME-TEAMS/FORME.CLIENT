/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldlicensedfacadesource.h"
#include <bit>
#include <limits>
#include <new>
#include <utility>
#include <cmath>
#include <algorithm>

namespace ForMeWorldLicensedFacadeSource
{
namespace
{
static_assert(sizeof(float)==4 && std::numeric_limits<float>::is_iec559 && sizeof(std::uint16_t)==2);
constexpr std::size_t sumFiles()
{
    std::size_t sum=0;for (const auto& f:FILES) sum+=f.size;return sum;
}
static_assert(sumFiles()==MAX_SOURCE_BYTES && MAX_SOURCE_BYTES<Integrity::MAX_TOTAL_BYTES);
// Byte offsets from the *exact verified* glTF 24a8d680... accessor/bufferView
// records, ordered POSITION, NORMAL, TEXCOORD_0, U16 indices per primitive.
// This fixed-layout decoder never interprets arbitrary glTF JSON or paths.
constexpr std::array<std::array<std::size_t,4>,Fac::PRIMITIVES> OFFSETS{{
    {0,24432,48864,65152},
    {87808,102352,116896,126592},
    {131592,131928,132264,132488},
    {132572,152684,172796,186204},
    {203868,232956,262044,281436},
    {291432,292104,292776,293224}}};
constexpr bool exactLayout()
{
    std::size_t end=0;
    for (std::size_t i=0;i<OFFSETS.size();++i)
    {
        const std::array<std::size_t,4> lengths{12*Fac::VCOUNTS[i],12*Fac::VCOUNTS[i],8*Fac::VCOUNTS[i],6*Fac::TCOUNTS[i]};
        for (std::size_t j=0;j<4;++j)
        {
            // Every view starts at 4-byte alignment; only 0..3 padding bytes.
            if (OFFSETS[i][j]!=((end+3u)&~std::size_t(3))) return false;
            end=OFFSETS[i][j]+lengths[j];
        }
    }
    return end==FILES[2].size;
}
static_assert(exactLayout());
std::uint32_t le32(std::span<const std::byte> bytes,std::size_t offset)
{
    std::uint32_t out=0;
    for (std::size_t i=0;i<4;++i) out|=std::uint32_t(std::to_integer<std::uint8_t>(bytes[offset+i]))<<(8*i);
    return out;
}
std::uint16_t le16(std::span<const std::byte> bytes,std::size_t offset)
{
    return static_cast<std::uint16_t>(std::to_integer<std::uint8_t>(bytes[offset]) |
        (std::uint16_t(std::to_integer<std::uint8_t>(bytes[offset+1]))<<8));
}
template<std::size_t N> bool floats(std::span<const std::byte> bytes,std::size_t offset,std::size_t count,
    std::vector<std::array<float,N>>& out)
{
    if (offset>bytes.size() || count>(bytes.size()-offset)/(4*N)) return false;
    out.resize(count);
    for (auto& v:out) for (auto& component:v)
    {
        component=std::bit_cast<float>(le32(bytes,offset));offset+=4;
        if (!std::isfinite(component)) return false;
    }
    return true;
}
bool indices(std::span<const std::byte> bytes,std::size_t offset,std::size_t count,std::size_t vertices,
    std::vector<std::uint16_t>& out)
{
    if (offset>bytes.size() || count>(bytes.size()-offset)/2) return false;
    out.resize(count);
    for (auto& index:out) {index=le16(bytes,offset);offset+=2;if (index>=vertices) return false;}
    return true;
}
}
std::optional<Bundle> Bundle::decode(std::span<const Integrity::SuppliedFile> files)
{
    if (files.size()!=FILES.size()) return std::nullopt;
    std::array<const Integrity::SuppliedFile*,FILES.size()> ordered{};
    for (const auto& f:files)
    {
        const auto it=std::find_if(FILES.begin(),FILES.end(),[&](const auto& spec){return f.name==spec.path;});
        if (it==FILES.end() || f.bytes.size()!=it->size) return std::nullopt;
        const auto i=static_cast<std::size_t>(it-FILES.begin());
        if (ordered[i]) return std::nullopt;
        ordered[i]=&f;
    }
    try
    {
        // Validate names and sizes above before allocating. Hash the owned
        // bytes, not a caller object that could later be modified/replaced.
        std::array<std::vector<std::byte>,FILES.size()> owned;
        std::array<Integrity::DeclaredFile,FILES.size()> expected{};
        std::array<Integrity::SuppliedFile,FILES.size()> supplied{};
        for (std::size_t i=0;i<FILES.size();++i)
        {
            if (!ordered[i]) return std::nullopt;
            owned[i].assign(ordered[i]->bytes.begin(),ordered[i]->bytes.end());
            expected[i]={FILES[i].path,FILES[i].sha256};supplied[i]={FILES[i].path,owned[i]};
        }
        if (!Integrity::contentsMatch(expected,supplied)) return std::nullopt;
        Bundle result;auto& storage=*result.mStorage;
        const std::span<const std::byte> binary(owned[2]);
        for (std::size_t i=0;i<Fac::PRIMITIVES;++i)
        {
            const auto v=Fac::VCOUNTS[i],n=3*Fac::TCOUNTS[i];const auto& off=OFFSETS[i];
            if (!floats(binary,off[0],v,storage.positions[i]) || !floats(binary,off[1],v,storage.normals[i]) ||
                !floats(binary,off[2],v,storage.uv[i]) || !indices(binary,off[3],n,v,storage.indices[i])) return std::nullopt;
            const auto material=Fac::MATERIAL_ORDER[i%3];
            storage.primitives[i]={material,material==1?Fac::AlphaMode::Blend:Fac::AlphaMode::Opaque,true,
                storage.positions[i],storage.normals[i],storage.uv[i],storage.indices[i]};
        }
        // Reuse the pre-existing typed geometry validator after byte proof.
        // It checks declared exact bounds, finite normals/UV and triangles.
        if (!Fac::Detail::meshes(result.geometry(),Fac::MANIFEST_SHA)) return std::nullopt;
        storage.binding=std::move(owned[3]);
        for (std::size_t i=0;i<storage.textures.size();++i) storage.textures[i]=std::move(owned[4+i]);
        return std::optional<Bundle>{std::move(result)};
    }
    catch(const std::bad_alloc&) {return std::nullopt;}
}
}
