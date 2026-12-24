// Copyright (C) 2026, ForMe.World contributors.
// SPDX-License-Identifier: LGPL-2.1-only
#ifndef FORME_STREAM_URL_H
#define FORME_STREAM_URL_H
#include "formegridpolicy.h"

namespace ForMeStream
{
inline bool allowedURL(const std::string& url)
{
    return url.size() <= 8192 && ForMeGrid::allowedServiceURI(url);
}
}
#endif
