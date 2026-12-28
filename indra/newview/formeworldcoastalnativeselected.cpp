/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldcoastalnativeselected.h"
#include "formeworldpbrnativeimage.h"

namespace ForMeWorldCoastalNative
{
using ForMeWorldPbrNativeImage::copyImage;
using ForMeWorldPbrNativeImage::imageShape;
SelectedStage::SelectedStage(SelectedStage&& other) noexcept :
    mRoad(std::move(other.mRoad)),mUv(std::move(other.mUv)),mImages(std::move(other.mImages))
{
    other.mUv.clear();for(auto& material:other.mImages)material.clear();
}
std::span<const LLVector2> SelectedStage::textureUv(std::size_t interval,std::size_t surface) const &
{
    return interval<mUv.size()&&surface<3?std::span<const LLVector2>(mUv[interval][surface]):std::span<const LLVector2>{};
}
const LLImageRaw* SelectedStage::image(std::size_t material,std::size_t map,std::size_t level) const &
{
    return material<2 && map<3 && level<mImages[material].size()?mImages[material][level].map[map].get():nullptr;
}
bool SelectedStage::matchesFrame(const Snapshot& frame) const
{
    const auto& intervals=mRoad.intervals();
    if (!mRoad.matchesFrame(frame) || mUv.size()!=intervals.size()) return false;
    if (intervals.empty()) return mImages[0].empty()&&mImages[1].empty();
    for(std::size_t n=0;n<intervals.size();++n)
    {
        const auto& surfaces=intervals[n].surfaces();
        if (surfaces.size()!=3) return false;
        for(std::size_t s=0;s<3;++s) if (mUv[n][s].size()!=surfaces[s].positions().size()) return false;
    }
    for(std::size_t m=0;m<2;++m)
    {
        if (mImages[m].size()!=Mips::LEVEL_COUNT) return false;
        for(std::size_t l=0;l<Mips::LEVEL_COUNT;++l)for(std::size_t k=0;k<3;++k)
            if (!imageShape(image(m,k,l),Mips::SIDE>>l,k==2?1:3)) return false;
    }
    return true;
}
std::optional<SelectedStage> SelectedStage::build(const Source::Coast::Owner& road,const Source::Owner& materials,
    const Decode::Owner& decoded,const ForMeWorldFrame::Controller& controller,const ForMeWorldFrame::Attachment& attachment,
    std::uint64_t sequence,std::size_t section_budget,std::size_t interval_budget,std::size_t width,std::size_t height)
{
    if (!decoded.decoded()) return std::nullopt;
    try
    {
        const auto frame=controller.snapshot();
        if (!frame || frame->origin.attachment!=attachment || frame->origin.frame_sequence!=sequence) return std::nullopt;
        auto p=materials.projectSelected(road,controller,attachment,sequence,section_budget,interval_budget,width,height);
        if (!p || !p->matchesFrame(*frame)) return std::nullopt;
        auto native=Native::SelectedStage::build(road,controller,attachment,sequence,section_budget,interval_budget,width,height);
        if (!native || !native->matchesFrame(*frame) || native->intervals().size()!=p->intervals().size()) return std::nullopt;
        const auto& nativePaint=native->paintImages();
        if (p->intervals().empty())
        {
            if (nativePaint || !p->markings().levels.empty()) return std::nullopt;
            SelectedStage empty(std::move(*native));
            if (!empty.matchesFrame(*frame)) return std::nullopt;
            return std::optional<SelectedStage>{std::move(empty)};
        }
        if (!nativePaint || !Detail::samePaint(*nativePaint,p->markings())) return std::nullopt;
        for(std::size_t i=0;i<p->intervals().size();++i)
        {
            const auto& part=p->intervals()[i];const auto& surfaces=native->intervals()[i].surfaces();
            const std::array<const Source::Road::Packet*,3> original{&part.asphalt.ribbon,&part.shoulders.left,&part.shoulders.right};
            if (surfaces.size()!=3) return std::nullopt;
            for(std::size_t s=0;s<3;++s) if (!Detail::sameSurface(surfaces[s],*original[s])) return std::nullopt;
        }
        auto chains=decoded.buildSelectedMips(*p,*frame);if(!chains) return std::nullopt;
        SelectedStage result(std::move(*native));
        result.mUv.resize(p->intervals().size());
        for(std::size_t n=0;n<p->intervals().size();++n)
        {
            const auto& part=p->intervals()[n];
            const std::array<const std::vector<std::array<float,2>>*,3> uv{&part.asphalt.texture_uv,&part.gravel_uv[0],&part.gravel_uv[1]};
            for(std::size_t s=0;s<3;++s)
            {
                result.mUv[n][s].reserve(uv[s]->size());
                for(const auto& v:*uv[s])result.mUv[n][s].emplace_back(v[0],v[1]);
            }
        }
        p.reset(); // release the compared portable geometry and UVs before native image copies
        const std::array<Mips::Chain*,2> all{&chains->asphalt,&chains->gravel};
        for(std::size_t m=0;m<2;++m)
        {
            result.mImages[m].reserve(Mips::LEVEL_COUNT);
            for(auto& level:all[m]->levels)
            {
                Images images;images.map[0]=copyImage(level.base_srgb,level.width,3);if(!images.map[0])return std::nullopt;
                images.map[1]=copyImage(level.normal_gl,level.width,3);if(!images.map[1])return std::nullopt;
                images.map[2]=copyImage(level.roughness_linear,level.width,1);if(!images.map[2])return std::nullopt;
                result.mImages[m].push_back(std::move(images));
            }
        }
        if (!result.matchesFrame(*frame)) return std::nullopt;
        return std::optional<SelectedStage>{std::move(result)};
    }
    catch(const std::bad_alloc&) {return std::nullopt;}
}
}
