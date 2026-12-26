/**
 * @file
 * @brief
 *
 * $LicenseInfo:firstyear=2026&license=viewerlgpl$
 * Phoenix Firestorm Viewer Source Code
 * Copyright (C) 2026, ForMe.World contributors.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation;
 * version 2.1 of the License only.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
 *
 * The Phoenix Firestorm Project, Inc., 1831 Oakwood Drive, Fairmont, Minnesota 56031-3225 USA
 * http://www.firestormviewer.org
 * $/LicenseInfo$
 */

#ifndef LL_FORMEHUDLAYOUT_H
#define LL_FORMEHUDLAYOUT_H
#include <algorithm>
#include <string>
#include <string_view>
#include <vector>
namespace ForMeHUD
{
struct WorldLayout
{
    int dockLeft, dockWidth, chatWidth, chatHeight, chatBottom, stripWidth;
    bool showChat;
};
inline WorldLayout world(int width, int height, bool drawerOpen)
{
    const int dock = std::clamp(width - 24, 0, 560);
    const int chat = std::clamp(width - 24, 0, 380);
    const bool sideBySide = width >= chat + dock + 36;
    const int left = sideBySide ? std::max((width - dock) / 2, chat + 24) : (width - dock) / 2;
    const int bottom = sideBySide ? 12 : (drawerOpen ? 260 : 94);
    const int available = std::max(0, height - bottom - 82);
    return {left, dock, chat, std::min(218, available), bottom,
            std::clamp(width - 260, 0, 420), available >= 126};
}

// Wider desktop windows use the approved bottom navigation and right action rail.
struct ApprovedWorldDock
{
    bool wide;
    int navLeft, navWidth, railLeft, railWidth, railTop, railHeight, mapLeft, mapWidth;
};
inline ApprovedWorldDock approvedWorldDock(int width, int height)
{
    if (width < 1100 || height < 610)
        return {false, 0, 0, 0, 0, 0, 0, 0, 0};
    const int railWidth = 184, railLeft = width - railWidth - 12;
    const int mapWidth = 184;
    const int navLeft = std::max(404, (width - 600) / 2);
    const int navWidth = std::min(600, railLeft - navLeft - 12);
    if (navWidth < 480)
        return {false, 0, 0, 0, 0, 0, 0, 0, 0};
    return {true, navLeft, navWidth, railLeft, railWidth, height - 70, 252,
            width - mapWidth - 12, mapWidth};
}

// The embedded page host may become empty during a window resize. Keep its
// local rectangle inside the window without changing the normal anchors.
struct HomeViewport
{
    int left, bottom, right, top;
};
inline HomeViewport homeViewport(int width, int height)
{
    const int w = std::max(0, width), h = std::max(0, height);
    const int left = std::min(w, w < 560 ? 88 : 100);
    const int bottom = std::min(h, 12);
    return {left, bottom, std::max(left, w - 12), std::max(bottom, h - 100)};
}

// Keep the established normal sizes, but omit a duplicate Home section when
// its entire geometry does not fit. Native routes remain in the navigation.
struct HomeSections
{
    int usableWidth, heroHeight, statusTop, statusHeight, columns, rows, cardGap,
        cardWidth, featureTop, cardHeight, lowerTop, availableLowerHeight, desiredLowerHeight;
    bool compact, veryNarrow, wide, heroVisible, statusVisible, featuresVisible;
};
inline HomeSections homeSections(int pageWidth, int pageHeight)
{
    constexpr int margin = 16, gap = 12;
    const int usable = std::max(0, pageWidth) > 2 * margin ? pageWidth - 2 * margin : 0;
    const int height = std::max(0, pageHeight);
    const bool compact = usable < 520, veryNarrow = usable < 360, wide = usable >= 850;
    const int heroHeight = veryNarrow ? 190 : (compact ? 142 : (wide ? 174 : 160));
    const int statusHeight = compact ? 38 : 44;
    const int baseCardHeight = compact ? 92 : (wide ? 126 : 108);
    const int desiredLowerHeight = compact ? 116 : (wide ? 184 : 148);
    const int statusTop = margin + heroHeight + gap;
    const bool heroVisible = usable >= 160 && height >= heroHeight + 2 * margin;
    const bool statusVisible = heroVisible && height >= statusTop + statusHeight + margin;
    const int columns = wide ? 5 : (veryNarrow ? 1 : (compact ? 2 : 3));
    const int rows = (5 + columns - 1) / columns;
    const int cardGap = compact ? 8 : 12;
    const int cardWidth = std::max(0, usable - cardGap * (columns - 1)) / columns;
    const int featureTop = statusTop + statusHeight + gap;
    const int featureGaps = (rows - 1) * cardGap;
    const int featureAvailable = height - featureTop - margin - featureGaps;
    const int cardHeight = std::min(baseCardHeight, featureAvailable > 0 ? featureAvailable / rows : 0);
    const bool featuresVisible = statusVisible && cardWidth >= 88 && cardHeight >= 64;
    const int lowerTop = featureTop + rows * cardHeight + featureGaps + gap;
    return {usable, heroHeight, statusTop, statusHeight, columns, rows, cardGap, cardWidth,
        featureTop, cardHeight, lowerTop, height - lowerTop - margin, desiredLowerHeight,
        compact, veryNarrow, wide, heroVisible, statusVisible, featuresVisible};
}

// Home lower panels must keep two shortcut buttons within the right card.
// The height is a minimum, not a cap: the row fills the remaining viewport.
struct HomeLowerRow
{
    int leftWidth, rightWidth, height, shortcutWidth;
    bool visible;
};
inline HomeLowerRow homeLowerRow(int usableWidth, int availableHeight,
                                 int desiredHeight, bool featuresVisible)
{
    constexpr int gap = 12;
    constexpr int minCardWidth = 2 * 80 + 36 + 8;
    // The compact first action row ends at y=80; the second starts at h-38.
    constexpr int minHeight = 124;
    if (!featuresVisible || usableWidth < 2 * minCardWidth + gap ||
        availableHeight < std::max(minHeight, desiredHeight))
    {
        return {0, 0, 0, 0, false};
    }
    const int left = (usableWidth - gap) / 2;
    const int right = usableWidth - left - gap;
    return {left, right, availableHeight, (right - 36 - 8) / 2, true};
}

// Login art is decorative: reserve a separate lane to the left of the
// native form and never enable it in the launcher stage.
struct LoginArtwork
{
    bool backdropVisible;
    int portraitWidth, portraitHeight;
};
inline LoginArtwork loginArtwork(int width, int height, int cardLeft,
                                 bool loginVisible, bool launcherHidden)
{
    if (!loginVisible || !launcherHidden || width <= 0 || height <= 0)
        return {false, 0, 0};
    if (width < 900 || cardLeft <= 16)
        return {true, 0, 0};

    const int lane = std::min(width / 2, cardLeft - 16);
    const int portraitWidth = static_cast<int>(std::min<long long>(
        lane, static_cast<long long>(height) * 900 / 941));
    const int portraitHeight = static_cast<int>(static_cast<long long>(portraitWidth) * 941 / 900);
    return {true, portraitWidth, portraitHeight};
}

// Lookbook slots are presentation indices, not append positions in the LLSD
// history. Keep short/empty pages read-only in either display order.
inline int lookbookPageCount(int count, int slots)
{
    if (count <= 0 || slots <= 0) return 1;
    return count / slots + (count % slots != 0);
}
inline int lookbookThumbnailIndex(int count, int slots, int page, int slot,
                                  bool oldestFirst)
{
    if (count <= 0 || slots <= 0 || page < 0 || slot < 0 || slot >= slots)
        return -1;
    const long long offset = static_cast<long long>(page) * slots + slot;
    if (offset >= count) return -1;
    const int index = static_cast<int>(offset);
    return oldestFirst ? index : count - 1 - index;
}

// The existing LLDate::asString capture timestamp is UTC. Never guess a
// timezone or drop an image whose legacy timestamp is missing or malformed.
inline std::string lookbookUtcDay(std::string_view stamp)
{
    if (stamp.size() < 20 || stamp.size() > 30 || stamp[4] != '-' ||
        stamp[7] != '-' || stamp[10] != 'T' || stamp[13] != ':' ||
        stamp[16] != ':' || stamp.back() != 'Z')
        return "unknown";
    auto digits = [stamp](std::size_t offset, std::size_t length) {
        int value = 0;
        for (std::size_t i = offset; i < offset + length; ++i)
        {
            if (stamp[i] < '0' || stamp[i] > '9') return -1;
            value = value * 10 + stamp[i] - '0';
        }
        return value;
    };
    if (stamp.size() != 20)
    {
        if (stamp.size() < 22 || stamp[19] != '.') return "unknown";
        for (std::size_t i = 20; i + 1 < stamp.size(); ++i)
            if (stamp[i] < '0' || stamp[i] > '9') return "unknown";
    }
    const int year = digits(0, 4), month = digits(5, 2), day = digits(8, 2);
    const int hour = digits(11, 2), minute = digits(14, 2), second = digits(17, 2);
    if (year < 1 || month < 1 || month > 12 || day < 1 ||
        hour < 0 || hour > 23 || minute < 0 || minute > 59 ||
        second < 0 || second > 59)
        return "unknown";
    constexpr int daysPerMonth[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    const bool leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
    if (day > daysPerMonth[month - 1] + (month == 2 && leap ? 1 : 0))
        return "unknown";
    return std::string(stamp.substr(0, 10));
}

struct LookbookDaySelection
{
    std::vector<std::string> days;
    std::string selected;
    std::vector<std::size_t> indices;
};
inline LookbookDaySelection lookbookDaySelection(const std::vector<std::string>& timestamps,
                                                 const std::string& requested, bool oldestFirst)
{
    LookbookDaySelection result;
    std::vector<std::string> keys;
    bool unknown = false;
    for (const auto& timestamp : timestamps)
    {
        keys.push_back(lookbookUtcDay(timestamp));
        if (keys.back() == "unknown") unknown = true;
        else result.days.push_back(keys.back());
    }
    std::sort(result.days.begin(), result.days.end());
    result.days.erase(std::unique(result.days.begin(), result.days.end()), result.days.end());
    if (!oldestFirst) std::reverse(result.days.begin(), result.days.end());
    if (unknown) result.days.push_back("unknown");
    result.selected = std::find(result.days.begin(), result.days.end(), requested) != result.days.end()
        ? requested : "all";
    for (std::size_t i = 0; i < keys.size(); ++i)
        if (result.selected == "all" || keys[i] == result.selected)
            result.indices.push_back(i);
    return result;
}

// The comparison canvas is a pair of disjoint local rectangles. Fit the
// complete source into each rectangle, preserving its aspect to integer pixels.
struct LookbookAspectFit
{
    int x, y, width, height;
};
inline LookbookAspectFit lookbookAspectFit(int areaWidth, int areaHeight,
                                           int sourceWidth, int sourceHeight)
{
    if (areaWidth <= 0 || areaHeight <= 0) return {0, 0, 0, 0};
    // Legacy captures without usable dimensions use the native capture size.
    if (sourceWidth <= 0 || sourceHeight <= 0)
    {
        sourceWidth = 512;
        sourceHeight = 307;
    }
    int width = areaWidth, height = areaHeight;
    if (static_cast<long long>(areaWidth) * sourceHeight <=
        static_cast<long long>(areaHeight) * sourceWidth)
        height = static_cast<int>(static_cast<long long>(areaWidth) * sourceHeight / sourceWidth);
    else
        width = static_cast<int>(static_cast<long long>(areaHeight) * sourceWidth / sourceHeight);
    // Extremely narrow source/target combinations may have no whole-pixel fit.
    if (width <= 0 || height <= 0) return {0, 0, 0, 0};
    return {(areaWidth - width) / 2, (areaHeight - height) / 2, width, height};
}

// The preview and thumbnails reserve their original edge inset before fitting
// the image. Offsets are relative to the original local rectangle.
inline LookbookAspectFit lookbookInsetAspectFit(int areaWidth, int areaHeight, int inset,
                                                int sourceWidth, int sourceHeight)
{
    if (inset < 0 || 2LL * inset >= areaWidth || 2LL * inset >= areaHeight)
        return {0, 0, 0, 0};
    auto fit = lookbookAspectFit(areaWidth - 2 * inset, areaHeight - 2 * inset,
                                sourceWidth, sourceHeight);
    if (fit.width > 0 && fit.height > 0)
    {
        fit.x += inset;
        fit.y += inset;
    }
    return fit;
}

struct LookbookFullscreenArrows
{
    int leftX, rightX, centerY;
    bool visible;
};
inline LookbookFullscreenArrows lookbookFullscreenArrows(int width, int height)
{
    // handleMouseDown uses strict outer fifths for the clickable zones. The
    // existing triangles extend to x=50/w-50 and y=center±22.
    if (width / 5 <= 50 || height < 44) return {0, 0, 0, false};
    return {42, width - 42, height / 2, true};
}

// The live fitting-room texture is useful only while the floater can be
// shown and its live avatar is selected, or a render was explicitly requested
// for capture. A paused capture is not discarded by this predicate.
inline bool avatarPreviewShouldRender(bool active, bool ownerVisible, bool minimized,
                                      bool photoMode, bool compareMode, bool fullscreenMode,
                                      bool captureRequested)
{
    return active && ownerVisible && !minimized &&
        ((!photoMode && !compareMode && !fullscreenMode) || captureRequested);
}

struct HeaderLayout
{
    int balanceLeft, balanceWidth, locationLeft, locationWidth, connectionLeft;
    bool showBrand, showLocation, showConnection;
};
inline HeaderLayout header(int width, int balanceTextWidth)
{
    const int balanceWidth = std::clamp(balanceTextWidth + 38, 96, std::min(180, std::max(96, width / 3)));
    const int balanceLeft = std::max(0, width - 148 - balanceWidth);
    const bool location = width >= 620;
    const bool connection = width >= 940;
    const int locationWidth = location ? std::min(200, std::max(0, balanceLeft - 200 - (connection ? 160 : 0))) : 0;
    return {balanceLeft, balanceWidth, 184, locationWidth, 196 + locationWidth,
        balanceLeft >= 180, location, connection};
}
struct Layout
{
    int chatWidth, chatHeight, chatBottom;
};
inline Layout layout(int width, int height, bool collapsed, int extraHeight, int dockLeft, int dockTop)
{
    const int chatWidth = std::min(380, std::max(0, width - 24));
    const int bottom = dockTop <= 0 || dockLeft >= 12 + chatWidth + 16 ? 24 : dockTop + 12;
    return {chatWidth,
        std::min((collapsed ? 112 : 204) + std::clamp(extraHeight, 0, 112), std::max(0, height - bottom - 12)), bottom};
}
}
#endif
