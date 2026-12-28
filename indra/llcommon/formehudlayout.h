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
#include <array>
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
struct WorkspaceViewport
{
    int left, bottom, right, top;
};
inline WorkspaceViewport workspaceViewport(int width, int height)
{
    const int w = std::max(0, width), h = std::max(0, height);
    const int left = std::min(w, w < 560 ? 88 : 100);
    const int bottom = std::min(h, 12);
    return {left, bottom, std::max(left, w - 12), std::max(bottom, h - 100)};
}

// Workspace chrome uses the same logical dimensions as MainPanel::reshape.
// Keep the selected route in the native parent; the empty rectangles and
// hidden children are only a temporary unsupported-size presentation.
struct WorkspaceChromeRect
{
    int left = 0, bottom = 0, right = 0, top = 0;
    bool visible = false;
};

struct WorkspaceChromeLayout
{
    bool supported = false, compactGrid = false;
    WorkspaceChromeRect topbar, topBrand, worldButton, rail, railBrand, divider, bottomDivider, settings;
    std::array<WorkspaceChromeRect, 6> routes, labels;
};

inline WorkspaceChromeLayout workspaceChrome(int width, int height)
{
    WorkspaceChromeLayout result{};
    const int w = std::max(0, width), h = std::max(0, height);
    if (w < 320 || h < 300)
        return result;

    result.supported = true;
    // Existing main_view.xml topbar anchors (top 38, height 54).
    result.topbar = {0, h - 92, w, h - 38, true};
    const bool compactNav = w < 600;
    if (!compactNav) result.topBrand = {24, 13, 244, 41, true};
    const int navWidth = compactNav ? std::min(116, std::max(64, (w - 48) / 2)) : 116;
    const int worldLeft = compactNav ? 16 : 260;
    result.worldButton = {worldLeft, 7, worldLeft + navWidth, 47, true};

    const int railHeight = h - 112;
    result.rail = {12, 12, 88, h - 100, true};
    const auto at = [railHeight](int x, int top, int width, int height)
    {
        return WorkspaceChromeRect{x, railHeight - top - height, x + width, railHeight - top, true};
    };
    const bool branded = railHeight >= 520;
    const int start = branded ? 60 : 4;
    const int step = std::min(70, (railHeight - start - 4) / 8);
    const bool labels = w >= 720 && step >= 56;
    const int buttonHeight = std::min(44, step - (labels ? 18 : 4));

    if (buttonHeight < 32)
    {
        // Short supported windows fit all six native actions in two columns.
        // Keep Settings separately at the bottom, and retain each tooltip.
        result.compactGrid = true;
        for (int i = 0; i < 6; ++i)
            result.routes[i] = at(4 + 36 * (i % 2), 4 + 40 * (i / 2), 32, 36);
        const int settingsTop = railHeight - 40;
        result.bottomDivider = at(18, settingsTop - 2, 40, 1);
        result.settings = at(10, settingsTop, 56, 36);
        return result;
    }

    // The existing one-column layout is unchanged when its hit areas fit.
    if (branded)
    {
        result.railBrand = at(0, 12, 76, 26);
        result.divider = at(18, 48, 40, 1);
    }
    for (int i = 0; i < 6; ++i)
    {
        const int top = start + i * step;
        result.routes[i] = at(10, top, 56, buttonHeight);
        if (labels) result.labels[i] = at(0, top + buttonHeight, 76, 16);
    }
    const int settingsTop = railHeight - step;
    result.bottomDivider = at(18, settingsTop - 2, 40, 1);
    result.settings = at(10, settingsTop, 56, std::min(44, step - 4));
    return result;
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

// Geometry of the real native Nearby Chat floater, not the HUD placeholder.
// Keep channel/type selectors visible with the composer whenever configured.
struct NearbyChatChrome
{
    int width = 0, height = 0, left = 0, bottom = 0;
    bool supported = false, compactHeader = false;
    WorkspaceChromeRect icon, title, dialogs, options, toggle, divider, unread;
    WorkspaceChromeRect inputStack, input, send, tools, type, channel, history;
};

inline NearbyChatChrome nearbyChatChrome(int parentWidth, int parentHeight, bool collapsed,
    int inputHeight, bool chatbar, bool showChannel, bool showType, bool hasUnread, int dockLeft, int dockTop)
{
    NearbyChatChrome out{};
    const int w = std::max(0, parentWidth), h = std::max(0, parentHeight);
    const int requested = std::clamp(inputHeight, 30, 110) - 30;
    const bool configuredTools = showChannel || showType;
    const int toolsExtra = configuredTools ? 32 : 0;
    const auto base = layout(w, h, collapsed, requested + toolsExtra, dockLeft,
                             std::min(dockTop, std::max(0, h - 12)));
    out.width = base.chatWidth;
    out.bottom = std::min(h, std::max(0, base.chatBottom));
    out.height = std::min(base.chatHeight, h - out.bottom);
    out.left = std::min(w, 12);
    if (out.width < 240 || out.height < 112)
        return out;

    out.supported = true;
    const int cw = out.width, ch = out.height;
    const bool shortTools = configuredTools && ch < 144;
    const int extra = std::min(requested, ch - (shortTools ? 112 : 112 + toolsExtra));
    const auto rect = [](int l, int b, int r, int t)
    {
        return WorkspaceChromeRect{l, b, r, t, true};
    };

    // Preserve the usual header. A short width uses the existing Full Chat
    // icon/tooltip in a small button, without changing its action.
    out.compactHeader = cw < 340;
    const int headShift = shortTools ? 6 : 0;
    const int buttonBottom = ch - 38 + headShift;
    out.toggle = rect(cw - 42, buttonBottom, cw - 14, buttonBottom + 28);
    out.options = rect(cw - 74, buttonBottom, cw - 46, buttonBottom + 28);
    if (out.compactHeader)
    {
        out.dialogs = rect(cw - 106, buttonBottom, cw - 78, buttonBottom + 28);
        const int right = collapsed && hasUnread ? cw - 154 : cw - 114;
        out.title = rect(16, ch - 38 + headShift, right, ch - 14 + headShift);
        if (collapsed && hasUnread)
            out.unread = rect(cw - 150, ch - 36 + headShift, cw - 110, ch - 16 + headShift);
    }
    else
    {
        out.icon = rect(16, ch - 35 + headShift, 38, ch - 13 + headShift);
        out.dialogs = rect(cw - 190, buttonBottom, cw - 78, buttonBottom + 28);
        out.title = rect(48, ch - 38 + headShift, cw - (collapsed ? 238 : 198), ch - 14 + headShift);
        if (collapsed && hasUnread)
            out.unread = rect(cw - 232, ch - 36 + headShift, cw - 192, ch - 16 + headShift);
    }
    const int dividerBottom = ch - (shortTools ? 36 : 48);
    out.divider = rect(16, dividerBottom, cw - 16, dividerBottom + 1);

    const int inputBottom = shortTools ? 2 : 12;
    const int toolsBottom = shortTools ? 48 + extra : 66 + extra;
    if (chatbar)
    {
        out.inputStack = rect(14, inputBottom, cw - 14, inputBottom + 44 + extra);
        out.input = rect(44, 6, cw - 70, 36 + extra);
        out.send = rect(cw - 64, 8, cw - 36, 36);
        if (configuredTools)
        {
            out.tools = rect(16, toolsBottom, cw - 16, toolsBottom + 28);
            const int half = (cw - 40) / 2;
            if (showType) out.type = rect(0, 2, showChannel ? half : cw - 32, 26);
            if (showChannel) out.channel = rect(showType ? half + 8 : 0, 2, cw - 32, 26);
        }
    }

    const int historyBottom = shortTools ? toolsBottom + 32 : 66 + extra + toolsExtra;
    const int historyTop = ch - (shortTools ? 42 : 58);
    if (!collapsed && historyBottom < historyTop)
        out.history = rect(16, historyBottom, cw - 16, historyTop);
    return out;
}
}
#endif
