/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldcoastalmaterials.h"
namespace ForMeWorldCoastalTextureDecode
{
namespace Source=ForMeWorldCoastalMaterials;
namespace Mips=ForMeWorldAsphaltMips;
using Source::Snapshot;
// Exact independent top-down RGB/RGB/L bytes decoded from the six known PNGs.
constexpr std::array<std::string_view,6> RAW_SHA{
    "321e32472a263a5130a6be703e34f0e0d66f60c0b8c03d73bdf207f9b8d58ebe",
    "d6f0a1d22a83e208dc2448383e63e145f5dbf478b4eb5d7f0be73a8f3112af25",
    "c23056bebb8579878de992eaae96406debe782e13b8699148ee346cc6231417c",
    "7ade75bb00a0936b4bcf977eb8710111a7bafb023515d19d1d526226109d2892",
    "23f617440c3fcfd7130ffdbb157261c36b1f63489aed87e96da882406cdb3491",
    "89b5cc36e879e600b6c6bc500cc6db349e324b4222acbf5ad07abf3d70a20a12"};
constexpr std::size_t RAW_BYTES=14u*Mips::PIXELS;
struct Chains
{
    Mips::Chain asphalt,gravel;
    static constexpr bool runtimeReady(){return false;}
};
// Opt-in pure memory codec using the existing viewer libpng dependency.
// Does not use legacy LLImagePNG bottom-up RGB expansion, does not mutate or
// consume encoded source on success/failure, and never invokes GL or IO.
class Owner final
{
public:
    Owner(const Owner&)=delete;Owner& operator=(const Owner&)=delete;
    Owner(Owner&&) noexcept=default;Owner& operator=(Owner&&)=delete;
    static std::optional<Owner> decode(const Source::Owner& source);
    bool decoded() const;
    // Material 0 asphalt,1 gravel; borrowed top-down RGB/RGB/L views.
    std::optional<Mips::Input> input(std::size_t material) const &;
    std::optional<Mips::Input> input(std::size_t) const &&=delete;
    // Reuse the established linear-light, normalized-vector and scalar mip core.
    // Both chains or neither; source bytes and decoded rows remain available.
    std::optional<Chains> buildMips(const Source::Packet& packet,const Snapshot& frame) const;
    // One PBR pair for all intervals, not a pair per tile. A valid
    // empty selection has no images; callers skip this function for it.
    std::optional<Chains> buildSelectedMips(const Source::SelectedPacket& packet,const Snapshot& frame) const;
    static constexpr bool runtimeReady(){return false;}
private:
    Owner()=default;
    std::array<std::vector<std::uint8_t>,6> mRows;
};
}
