/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "linden_common.h"
#include "llimage.h"
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <vector>

namespace ForMeWorldPbrNativeImage
{
static_assert(std::is_same_v<U8,std::uint8_t>);
inline bool validShape(std::size_t side,S8 components)
{
    return side>0 && side<=1024 && !(side&(side-1)) && (components==1 || components==3);
}
inline bool imageShape(const LLImageRaw* image,std::size_t side,S8 components)
{
    return validShape(side,components) && image && !image->isBufferInvalid() && image->getWidth()==side && image->getHeight()==side &&
        image->getComponents()==components && image->getDataSize()==static_cast<S32>(side*side*components);
}
inline LLPointer<LLImageRaw> copyImage(std::vector<std::uint8_t>& bytes,std::size_t side,S8 components)
{
    if (!validShape(side,components) || bytes.size()!=side*side*components) return {};
    LLPointer<LLImageRaw> image=new LLImageRaw(static_cast<U16>(side),static_cast<U16>(side),components);
    if (!image) return {};
    {
        LLImageDataLock lock(image.get());
        if (!imageShape(image.get(),side,components) || !image->getData()) return {};
        std::memcpy(image->getData(),bytes.data(),bytes.size());
    }
    std::vector<std::uint8_t>().swap(bytes);
    return image;
}
}
