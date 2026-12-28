/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldcoastalnative.h"
#include "formeworldpbrnativeimage.h"
namespace ForMeWorldCoastalNative
{
using ForMeWorldPbrNativeImage::copyImage;
using ForMeWorldPbrNativeImage::imageShape;
namespace Detail
{
bool sameSurface(const Native::Surface& n,const Source::Road::Packet& p)
{
    const auto count=p.positions.size();
    if (n.kind()!=p.surface || n.roadId()!=p.road_id || n.firstSection()!=p.first_section || n.sectionCount()!=p.section_count || n.requiredTiles()!=p.required_tiles || n.positions().size()!=count || n.uv().size()!=count || n.normals().size()!=count || n.tangents().size()!=count || p.uv.size()!=count || p.normals.size()!=count || p.tangents.size()!=count || n.indices()!=p.indices) return false;
    for (std::size_t i=0;i<count;++i)
    {
        for (S32 k=0;k<3;++k) if (n.positions()[i][k]!=p.positions[i][k] || n.normals()[i][k]!=p.normals[i][k] || n.tangents()[i][k]!=p.tangents[i][k]) return false;
        if (n.positions()[i][3]!=0 || n.normals()[i][3]!=0 || n.tangents()[i][3]!=p.tangents[i][3] || n.uv()[i].mV[0]!=p.uv[i][0] || n.uv()[i].mV[1]!=p.uv[i][1]) return false;
    }
    return true;
}
bool samePaint(const Native::PaintImages& native,const Source::Coast::Paint::MipChain& source)
{
    if (native.levels()!=source.levels.size() || native.roadId()!=Source::Asphalt::ROAD_ID || native.sourceStripSha256()!=Source::Coast::RIBBON_SHA) return false;
    for (std::size_t i=0;i<native.levels();++i)
    {
        const auto* image=native.level(i);const auto& mask=source.levels[i];
        if (!image) return false;
        LLImageDataSharedLock lock(image);
        if (image->isBufferInvalid() || image->getWidth()!=mask.width || image->getHeight()!=mask.height || image->getComponents()!=4 || image->getDataSize()!=static_cast<S32>(2*mask.rg.size()) || !image->getData()) return false;
        const auto* b=image->getData();for (std::size_t j=0;j<mask.rg.size()/2;++j) if (b[4*j]!=mask.rg[2*j] || b[4*j+1]!=mask.rg[2*j+1] || b[4*j+2]!=0 || b[4*j+3]!=255) return false;
    }
    return true;
}
}
using Detail::sameSurface;
using Detail::samePaint;
const LLImageRaw* Stage::image(std::size_t material,std::size_t map,std::size_t level) const &
{return material<2 && map<3 && level<mImages[material].size()?mImages[material][level].map[map].get():nullptr;}
bool Stage::matchesFrame(const Snapshot& frame) const
{
    const auto& surfaces=mRoad.surfaces();const auto& pins=mRoad.sourcePins();
    if (surfaces.size()!=3 || !mRoad.matchesFrame(frame) || !pins || pins->ribbon_sha256!=Source::Coast::RIBBON_SHA || pins->shoulders_sha256!=Source::Coast::SHOULDERS_SHA || pins->paint_sha256!=Source::Coast::PAINT_SHA || !mRoad.paintImages() || mRoad.paintMask()) return false;
    for (std::size_t i=0;i<3;++i) if (mUv[i].size()!=surfaces[i].positions().size()) return false;
    for (std::size_t m=0;m<2;++m)
    {
        if (mImages[m].size()!=Mips::LEVEL_COUNT) return false;
        for (std::size_t i=0;i<Mips::LEVEL_COUNT;++i)for(std::size_t k=0;k<3;++k) if (!imageShape(image(m,k,i),Mips::SIDE>>i,k==2?1:3)) return false;
    }
    return true;
}
std::optional<Stage> Stage::build(const Source::Coast::Owner& road,const Source::Owner& materials,const Decode::Owner& decoded,
    const Snapshot& frame,std::size_t first,std::size_t count,std::size_t width,std::size_t height)
{
    if (!decoded.decoded()) return std::nullopt;
    try
    {
        const auto p=materials.project(road,frame,first,count,width,height);if (!p || !p->matchesFrame(frame)) return std::nullopt;
        const auto sources=road.sources();if (!sources) return std::nullopt;
        auto n=Native::Stage::buildSourcePaintMipCorridor({(*sources)[0].bytes,(*sources)[0].sha256},{(*sources)[1].bytes,(*sources)[1].sha256},{(*sources)[2].bytes,(*sources)[2].sha256},frame,first,count,width,height);
        if (!n || n->surfaces().size()!=3 || !n->paintImages() || !samePaint(*n->paintImages(),p->markings)) return std::nullopt;
        const std::array<const Source::Road::Packet*,3> original{&p->asphalt.ribbon,&p->shoulders.left,&p->shoulders.right};
        for(std::size_t i=0;i<3;++i) if (!sameSurface(n->surfaces()[i],*original[i])) return std::nullopt;
        auto chains=decoded.buildMips(*p,frame);if(!chains) return std::nullopt;
        Stage result(std::move(*n));
        const std::array<const std::vector<std::array<float,2>>*,3> uv{&p->asphalt.texture_uv,&p->gravel_uv[0],&p->gravel_uv[1]};
        for(std::size_t i=0;i<3;++i){result.mUv[i].reserve(uv[i]->size());for(const auto& v:*uv[i])result.mUv[i].emplace_back(v[0],v[1]);}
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
        if (!result.matchesFrame(frame)) return std::nullopt;
        return std::optional<Stage>{std::move(result)};
    }
    catch(const std::bad_alloc&) {return std::nullopt;}
}
}
