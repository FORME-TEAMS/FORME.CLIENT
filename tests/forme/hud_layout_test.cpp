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

#include "formehudlayout.h"
#include <cassert>
#include <iostream>
#include <limits>
int main()
{
    // The lower row fills the available home viewport when visible and never
    // forces the shortcut buttons outside the right card.
    const auto wideHome = ForMeHUD::homeLowerRow(1136, 376, 184, true);
    assert(wideHome.visible && wideHome.height == 376);
    const auto minimumHome = ForMeHUD::homeLowerRow(420, 124, 116, true);
    assert(minimumHome.visible && minimumHome.leftWidth == 204 &&
           minimumHome.rightWidth == 204 && minimumHome.shortcutWidth == 80);
    assert(!ForMeHUD::homeLowerRow(419, 124, 116, true).visible);
    assert(!ForMeHUD::homeLowerRow(420, 123, 116, true).visible);
    assert(!ForMeHUD::homeLowerRow(920, 183, 184, true).visible);
    assert(ForMeHUD::homeLowerRow(920, 184, 184, true).visible);
    assert(!ForMeHUD::homeLowerRow(920, 184, 184, false).visible);
    // Recompute after a constrained resize, without carrying hidden state.
    assert(!ForMeHUD::homeLowerRow(300, 500, 116, true).visible);
    assert(ForMeHUD::homeLowerRow(920, 500, 184, true).height == 500);
    unsigned homeCases = 0;
    for (int width = 120; width <= 3840; width += 17)
        for (int available = -64; available <= 2160; available += 19)
            for (int desired : {116, 148, 184})
                for (bool features : {false, true})
                {
                    const auto row = ForMeHUD::homeLowerRow(width, available, desired, features);
                    ++homeCases;
                    assert(row.visible == (features && width >= 420 &&
                                           available >= std::max(124, desired)));
                    if (!row.visible)
                    {
                        assert(row.height == 0 && row.leftWidth == 0 && row.rightWidth == 0);
                        continue;
                    }
                    assert(row.height == available);
                    assert(row.leftWidth + 12 + row.rightWidth == width);
                    assert(row.shortcutWidth >= 80);
                    assert(18 + row.shortcutWidth + 8 + row.shortcutWidth <= row.rightWidth - 18);
                    assert(48 + 32 + 6 <= row.height - 38);
                    assert(row.height - 38 + 28 <= row.height - 10);
                    // World copy ends at y=70 compact / 88 noncompact.
                    assert((desired == 116 ? 70 : 88) <= row.height - 44);
                }
    std::cout << "Home lower row: " << homeCases << " geometry cases passed\n";
    const auto loginAt900 = ForMeHUD::loginArtwork(900, 768, 440, true, true);
    assert(loginAt900.backdropVisible && loginAt900.portraitWidth == 424);
    assert(ForMeHUD::loginArtwork(899, 768, 440, true, true).portraitWidth == 0);
    assert(ForMeHUD::loginArtwork(901, 768, 441, true, true).portraitWidth == 425);
    assert(!ForMeHUD::loginArtwork(900, 0, 440, true, true).backdropVisible);
    assert(!ForMeHUD::loginArtwork(0, 768, 440, true, true).backdropVisible);
    assert(!ForMeHUD::loginArtwork(900, 768, 440, true, false).backdropVisible);
    assert(!ForMeHUD::loginArtwork(900, 768, 440, false, true).backdropVisible);
    assert(ForMeHUD::loginArtwork(900, 768, 440, true, true).portraitWidth == 424);
    unsigned loginCases = 0;
    for (int width = -1; width <= 3840; width += 17)
        for (int height = -1; height <= 2160; height += 19)
            for (bool login : {false, true})
                for (bool launcherHidden : {false, true})
                {
                    const int cardWidth = std::min(444, std::max(300, width - 32));
                    const int cardLeft = width >= 900 ? std::max(16, width - cardWidth - 16)
                                                      : std::max(16, (width - cardWidth) / 2);
                    const auto art = ForMeHUD::loginArtwork(width, height, cardLeft, login, launcherHidden);
                    ++loginCases;
                    assert(art.backdropVisible == (login && launcherHidden && width > 0 && height > 0));
                    if (!art.backdropVisible || width < 900 || height < 2)
                        assert(art.portraitWidth == 0 && art.portraitHeight == 0);
                    if (art.portraitWidth > 0)
                    {
                        assert(art.portraitWidth + 16 <= cardLeft);
                        assert(art.portraitWidth <= width / 2);
                        assert(art.portraitHeight <= height);
                        assert(art.portraitHeight == art.portraitWidth * 941 / 900);
                    }
                }
    std::cout << "Login artwork: " << loginCases << " geometry/stage cases passed\n";
    unsigned approvedDockCases = 0;
    for (int w = 320; w <= 3840; w += 13)
        for (int h = 300; h <= 2160; h += 17)
        {
            const auto dock = ForMeHUD::approvedWorldDock(w, h);
            ++approvedDockCases;
            assert(dock.wide == (w >= 1100 && h >= 610));
            if (!dock.wide)
                continue;
            const auto legacy = ForMeHUD::world(w, h, false);
            assert(legacy.chatWidth + 24 <= dock.navLeft);
            assert(dock.navWidth >= 480 && dock.navWidth <= 600);
            assert(dock.navLeft + dock.navWidth + 12 <= dock.mapLeft);
            assert(dock.railLeft == dock.mapLeft);
            assert(dock.railLeft + dock.railWidth == w - 12);
            assert(dock.railTop <= h - 58 && dock.railTop - dock.railHeight >= 208);
            assert(dock.mapLeft + dock.mapWidth == w - 12);
            for (int i = 0; i < 6; ++i)
            {
                const int span = dock.navWidth - 12;
                const int x = 6 + span * i / 6, end = 2 + span * (i + 1) / 6;
                assert(end - x >= 74 && end <= dock.navWidth - 6);
            }
        }
    assert(!ForMeHUD::approvedWorldDock(1099, 610).wide);
    assert(!ForMeHUD::approvedWorldDock(1100, 609).wide);
    assert(ForMeHUD::approvedWorldDock(1100, 610).wide);
    std::cout << "Approved World navigation: " << approvedDockCases << " adaptive layout cases passed\n";
    // Lookbook pagination must never index an unoccupied thumbnail slot,
    // particularly the oldest-first short page that used to grow the LLSD.
    assert(ForMeHUD::lookbookThumbnailIndex(1, 4, 0, 0, true) == 0);
    assert(ForMeHUD::lookbookThumbnailIndex(1, 4, 0, 1, true) == -1);
    assert(ForMeHUD::lookbookThumbnailIndex(5, 4, 1, 0, false) == 0);
    assert(ForMeHUD::lookbookThumbnailIndex(5, 4, 1, 1, false) == -1);
    assert(ForMeHUD::lookbookPageCount(0, 4) == 1);
    assert(ForMeHUD::lookbookPageCount(4, 4) == 1);
    assert(ForMeHUD::lookbookPageCount(5, 4) == 2);
    assert(ForMeHUD::lookbookPageCount(-1, 4) == 1);
    assert(ForMeHUD::lookbookPageCount(1, 0) == 1);
    assert(ForMeHUD::lookbookThumbnailIndex(1, 0, 0, 0, true) == -1);
    constexpr int maxInt = std::numeric_limits<int>::max();
    assert(ForMeHUD::lookbookPageCount(maxInt, 4) == maxInt / 4 + 1);
    assert(ForMeHUD::lookbookThumbnailIndex(maxInt, 4, maxInt, 0, true) == -1);
    assert(ForMeHUD::lookbookThumbnailIndex(maxInt, 4, maxInt / 4, 2, true) == maxInt - 1);
    assert(ForMeHUD::lookbookThumbnailIndex(maxInt, 4, maxInt / 4, 3, true) == -1);
    unsigned lookbookCases = 0;
    for (int count = 0; count <= 128; ++count)
        for (int slots = 1; slots <= 8; ++slots)
        {
            assert(ForMeHUD::lookbookPageCount(count, slots) == std::max(1, (count + slots - 1) / slots));
            for (int page = -1; page <= ForMeHUD::lookbookPageCount(count, slots); ++page)
                for (int slot = -1; slot <= slots; ++slot)
                    for (bool oldest : {false, true})
                    {
                        const int offset = page * slots + slot;
                        const bool valid = page >= 0 && slot >= 0 && slot < slots && offset < count;
                        const int index = ForMeHUD::lookbookThumbnailIndex(count, slots, page, slot, oldest);
                        ++lookbookCases;
                        assert(index == (valid ? (oldest ? offset : count - 1 - offset) : -1));
                        if (valid) assert(index >= 0 && index < count);
                    }
        }
    std::cout << "Lookbook pagination: " << lookbookCases << " index cases passed\n";
    for (const auto& stamp : {"", "2024-02-30T12:00:00Z", "1900-02-29T00:00:00Z",
                              "2025-01-01T24:00:00Z", "2025-01-01T00:60:00Z",
                              "2025-01-01T00:00:60Z", "2025-01-01T00:00:00+03:00",
                              "2025-01-01T00:00:00.Z", "2025-01-01T00:00:00.xZ",
                              "0000-01-01T00:00:00Z", "2025-00-01T00:00:00Z"})
        assert(ForMeHUD::lookbookUtcDay(stamp) == "unknown");
    assert(ForMeHUD::lookbookUtcDay("2000-02-29T23:59:59.00Z") == "2000-02-29");
    assert(ForMeHUD::lookbookUtcDay("2024-02-29T00:00:00Z") == "2024-02-29");
    assert(ForMeHUD::lookbookUtcDay("2025-01-01T00:00:00.123Z") == "2025-01-01");
    const std::vector<std::string> captures = {"2025-12-31T23:59:59Z", "2026-01-01T00:00:00Z",
        "", "2025-12-31T12:00:00Z", "2026-01-01T23:59:59.99Z"};
    const auto allDays = ForMeHUD::lookbookDaySelection(captures, "all", false);
    assert((allDays.days == std::vector<std::string>{"2026-01-01", "2025-12-31", "unknown"}));
    assert((allDays.indices == std::vector<std::size_t>{0,1,2,3,4}));
    const auto chosenDay = ForMeHUD::lookbookDaySelection(captures, "2025-12-31", true);
    assert((chosenDay.days == std::vector<std::string>{"2025-12-31","2026-01-01","unknown"}));
    assert((chosenDay.indices == std::vector<std::size_t>{0,3} && chosenDay.selected == "2025-12-31"));
    // A selected image from January must not be in the December group;
    // a same-day selection remains present in the filtered index set.
    assert(std::find(chosenDay.indices.begin(), chosenDay.indices.end(), 1) == chosenDay.indices.end());
    assert(std::find(chosenDay.indices.begin(), chosenDay.indices.end(), 3) != chosenDay.indices.end());
    const auto unknownDay = ForMeHUD::lookbookDaySelection(captures, "unknown", false);
    assert((unknownDay.indices == std::vector<std::size_t>{2} && unknownDay.selected == "unknown"));
    const auto removedDay = ForMeHUD::lookbookDaySelection({captures[1], captures[4]}, "2025-12-31", false);
    assert((removedDay.indices == std::vector<std::size_t>{0,1} && removedDay.selected == "all"));
    const auto emptyDays = ForMeHUD::lookbookDaySelection({}, "unknown", false);
    assert(emptyDays.days.empty() && emptyDays.indices.empty() && emptyDays.selected == "all");
    std::cout << "Lookbook UTC calendar day grouping passed\n";
    const auto landscapeCompare = ForMeHUD::lookbookAspectFit(174, 208, 512, 307);
    assert(landscapeCompare.x == 0 && landscapeCompare.y == 52 &&
           landscapeCompare.width == 174 && landscapeCompare.height == 104);
    const auto portraitCompare = ForMeHUD::lookbookAspectFit(174, 208, 307, 512);
    assert(portraitCompare.x == 25 && portraitCompare.y == 0 &&
           portraitCompare.width == 124 && portraitCompare.height == 208);
    const auto matchedCompare = ForMeHUD::lookbookAspectFit(100, 50, 2, 1);
    assert(matchedCompare.x == 0 && matchedCompare.y == 0 && matchedCompare.width == 100 && matchedCompare.height == 50);
    const auto fallbackCompare = ForMeHUD::lookbookAspectFit(174, 208, 0, 55);
    assert(fallbackCompare.width == landscapeCompare.width && fallbackCompare.height == landscapeCompare.height);
    assert(ForMeHUD::lookbookAspectFit(0, 208, 512, 307).width == 0);
    assert(ForMeHUD::lookbookAspectFit(1, 1, 512, 307).width == 0);
    assert(ForMeHUD::lookbookAspectFit(1, 1, maxInt, 1).width == 0);
    const auto hugeCompare = ForMeHUD::lookbookAspectFit(maxInt, maxInt, maxInt, maxInt);
    assert(hugeCompare.width == maxInt && hugeCompare.height == maxInt);
    unsigned aspectCases = 0;
    for (int canvasWidth = 4; canvasWidth <= 512; canvasWidth += 7)
        for (int canvasHeight = 3; canvasHeight <= 512; canvasHeight += 11)
            for (int sw : {1, 307, 512, 1024, maxInt})
                for (int sh : {1, 307, 512, 1024, maxInt})
                {
                    const int middle = canvasWidth / 2;
                    const int lefts[] = {1, middle};
                    const int widths[] = {middle - 1, canvasWidth - 1 - middle};
                    for (int i = 0; i < 2; ++i)
                    {
                        const int w = widths[i], h = canvasHeight - 2;
                        const auto fit = ForMeHUD::lookbookAspectFit(w, h, sw, sh);
                        ++aspectCases;
                        if (!fit.width || !fit.height)
                        {
                            assert(static_cast<long long>(w) * sh < sw ||
                                   static_cast<long long>(h) * sw < sh);
                            continue;
                        }
                        assert(fit.x >= 0 && fit.y >= 0 && fit.width + fit.x <= w && fit.height + fit.y <= h);
                        assert(w - 2 * fit.x - fit.width >= 0 && w - 2 * fit.x - fit.width <= 1);
                        assert(h - 2 * fit.y - fit.height >= 0 && h - 2 * fit.y - fit.height <= 1);
                        assert(fit.width == w || fit.height == h);
                        const long long error = static_cast<long long>(fit.width) * sh -
                                                static_cast<long long>(fit.height) * sw;
                        assert(error < sw && error > -static_cast<long long>(sh));
                        const int left = lefts[i] + fit.x, right = left + fit.width;
                        assert((i == 0 && right <= middle) || (i == 1 && left >= middle));
                    }
                }
    std::cout << "Lookbook comparison aspect fit: " << aspectCases << " rectangle cases passed\n";
    const auto smallViewport = ForMeHUD::homeViewport(320, 360);
    assert(smallViewport.right - smallViewport.left == 220 && smallViewport.top - smallViewport.bottom == 248);
    const auto smallHome = ForMeHUD::homeSections(220, 248);
    assert(smallHome.heroVisible && !smallHome.statusVisible && !smallHome.featuresVisible);
    const auto tinyViewport = ForMeHUD::homeViewport(200, 360);
    const auto tinyHome = ForMeHUD::homeSections(tinyViewport.right - tinyViewport.left, 248);
    assert(tinyHome.usableWidth == 68 && !tinyHome.heroVisible && !tinyHome.statusVisible);
    assert(!ForMeHUD::homeSections(191, 400).heroVisible);
    assert(ForMeHUD::homeSections(192, 222).heroVisible);
    assert(!ForMeHUD::homeSections(192, 221).heroVisible);
    assert(!ForMeHUD::homeSections(220, 271).statusVisible);
    assert(ForMeHUD::homeSections(220, 272).statusVisible);
    const auto emptyViewport = ForMeHUD::homeViewport(0, 0);
    assert(emptyViewport.left == 0 && emptyViewport.right == 0 && emptyViewport.top == 0 && emptyViewport.bottom == 0);
    assert(!ForMeHUD::homeSections(-1, -1).heroVisible);
    unsigned sectionCases = 0;
    for (int windowWidth = -16; windowWidth <= 3840; windowWidth += 17)
        for (int windowHeight = -16; windowHeight <= 2160; windowHeight += 13)
        {
            const auto v = ForMeHUD::homeViewport(windowWidth, windowHeight);
            assert(v.left >= 0 && v.right >= v.left && v.right <= std::max(0, windowWidth));
            assert(v.bottom >= 0 && v.top >= v.bottom && v.top <= std::max(0, windowHeight));
            const int w = v.right - v.left, h = v.top - v.bottom;
            const auto home = ForMeHUD::homeSections(w, h);
            ++sectionCases;
            assert(home.usableWidth >= 0);
            if (home.heroVisible)
            {
                assert(home.usableWidth + 32 <= w && home.heroHeight + 32 <= h);
                const int textLeft = home.wide ? 250 : 20;
                assert(home.usableWidth - textLeft - 20 >= 120);
                if (home.veryNarrow) assert(home.heroHeight >= 190);
                else assert(textLeft + (home.compact ? 164 + 132 : 198 + 164) <= home.usableWidth);
            }
            if (home.statusVisible)
                assert(home.heroVisible && home.statusTop + home.statusHeight + 16 <= h);
            if (home.featuresVisible)
            {
                assert(home.statusVisible && home.cardWidth >= 88 && home.cardHeight >= 64);
                assert(home.columns * home.cardWidth + (home.columns - 1) * home.cardGap <= home.usableWidth);
                assert(home.featureTop + home.rows * home.cardHeight + (home.rows - 1) * home.cardGap + 16 <= h);
            }
            const auto lower = ForMeHUD::homeLowerRow(home.usableWidth, home.availableLowerHeight,
                                                     home.desiredLowerHeight, home.featuresVisible);
            if (lower.visible)
                assert(home.featuresVisible && home.lowerTop + lower.height + 16 == h);
            // Compare against the previous formula only where its complete
            // hero and status fit. Normal visible geometry is unchanged.
            if (home.statusVisible)
            {
                const int oldWidth = std::max(120, w - 32);
                const bool compact = oldWidth < 520, narrow = oldWidth < 360, wide = oldWidth >= 850;
                const int heroHeight = narrow ? 190 : (compact ? 142 : (wide ? 174 : 160));
                const int statusHeight = compact ? 38 : 44;
                const int columns = wide ? 5 : (narrow ? 1 : (compact ? 2 : 3));
                const int rows = (5 + columns - 1) / columns, gap = compact ? 8 : 12;
                const int featureTop = 16 + heroHeight + 12 + statusHeight + 12;
                const int available = h - featureTop - 16 - (rows - 1) * gap;
                const int cardHeight = std::min(compact ? 92 : (wide ? 126 : 108), available > 0 ? available / rows : 0);
                assert(home.usableWidth == oldWidth && home.heroHeight == heroHeight &&
                       home.statusHeight == statusHeight && home.columns == columns &&
                       home.featureTop == featureTop && home.cardHeight == cardHeight);
                assert(home.cardWidth == (oldWidth - gap * (columns - 1)) / columns);
            }
        }
    const auto recoveredHome = ForMeHUD::homeSections(1168, 788);
    assert(recoveredHome.heroVisible && recoveredHome.statusVisible && recoveredHome.featuresVisible);
    const auto recoveredLower = ForMeHUD::homeLowerRow(recoveredHome.usableWidth, recoveredHome.availableLowerHeight,
                                                      recoveredHome.desiredLowerHeight, recoveredHome.featuresVisible);
    assert(recoveredLower.visible && recoveredLower.height == 376);
    std::cout << "Home bounded sections: " << sectionCases << " viewport cases passed\n";
    const auto portraitThumb = ForMeHUD::lookbookInsetAspectFit(64, 40, 2, 307, 512);
    assert(portraitThumb.x == 21 && portraitThumb.y == 2 && portraitThumb.width == 21 && portraitThumb.height == 36);
    const auto portraitPreview = ForMeHUD::lookbookInsetAspectFit(350, 210, 1, 307, 512);
    assert(portraitPreview.x == 113 && portraitPreview.y == 1 && portraitPreview.width == 124 && portraitPreview.height == 208);
    const auto landscapePreview = ForMeHUD::lookbookInsetAspectFit(350, 210, 1, 512, 307);
    assert(landscapePreview.x == 2 && landscapePreview.y == 1 && landscapePreview.width == 346 && landscapePreview.height == 208);
    const auto fallbackPreview = ForMeHUD::lookbookInsetAspectFit(350, 210, 1, 0, 307);
    assert(fallbackPreview.width == landscapePreview.width && fallbackPreview.height == landscapePreview.height);
    assert(ForMeHUD::lookbookInsetAspectFit(4, 4, 2, 512, 307).width == 0);
    assert(ForMeHUD::lookbookInsetAspectFit(-1, 2, 1, 512, 307).width == 0);
    assert(ForMeHUD::lookbookInsetAspectFit(maxInt, maxInt, maxInt, 512, 307).width == 0);
    assert(!ForMeHUD::lookbookFullscreenArrows(250, 44).visible);
    assert(!ForMeHUD::lookbookFullscreenArrows(255, 43).visible);
    assert(ForMeHUD::lookbookFullscreenArrows(255, 44).visible);
    unsigned insetCases = 0;
    for (int w = -2; w <= 640; w += 9)
        for (int h = -2; h <= 480; h += 7)
        {
            for (int inset : {1, 2})
                for (int sw : {1, 307, 512, maxInt})
                    for (int sh : {1, 307, 512, maxInt})
                    {
                        const auto fit = ForMeHUD::lookbookInsetAspectFit(w, h, inset, sw, sh);
                        ++insetCases;
                        if (w <= 2 * inset || h <= 2 * inset) assert(fit.width == 0 && fit.height == 0);
                        if (!fit.width || !fit.height) continue;
                        const int iw = w - 2 * inset, ih = h - 2 * inset;
                        assert(fit.x >= inset && fit.y >= inset && fit.x + fit.width <= w - inset && fit.y + fit.height <= h - inset);
                        assert(fit.width == iw || fit.height == ih);
                        assert(w - 2 * fit.x - fit.width >= 0 && w - 2 * fit.x - fit.width <= 1);
                        assert(h - 2 * fit.y - fit.height >= 0 && h - 2 * fit.y - fit.height <= 1);
                        const long long error = static_cast<long long>(fit.width) * sh -
                                                static_cast<long long>(fit.height) * sw;
                        assert(error < sw && error > -static_cast<long long>(sh));
                    }
            const auto arrows = ForMeHUD::lookbookFullscreenArrows(w, h);
            assert(arrows.visible == (w / 5 > 50 && h >= 44));
            if (arrows.visible)
            {
                assert(arrows.leftX - 12 >= 0 && arrows.leftX + 8 < w / 5);
                assert(arrows.rightX + 12 <= w && arrows.rightX - 8 > w - w / 5);
                assert(arrows.leftX + 8 < arrows.rightX - 8);
                assert(arrows.centerY - 22 >= 0 && arrows.centerY + 22 <= h);
            }
        }
    std::cout << "Lookbook inset preview/thumbnail: " << insetCases << " rectangle cases passed\n";
    // Live preview uses its actual current texture dimensions, not the canvas aspect.
    const auto narrowLive = ForMeHUD::lookbookInsetAspectFit(100, 300, 1, 512, 307);
    assert(narrowLive.x == 1 && narrowLive.y == 121 && narrowLive.width == 98 && narrowLive.height == 58);
    const auto wideLive = ForMeHUD::lookbookInsetAspectFit(600, 100, 1, 512, 307);
    assert(wideLive.x == 218 && wideLive.y == 1 && wideLive.width == 163 && wideLive.height == 98);
    const auto resizedTexture = ForMeHUD::lookbookInsetAspectFit(100, 300, 1, 256, 512);
    assert(resizedTexture.width == 98 && resizedTexture.height == 196);
    assert(ForMeHUD::lookbookInsetAspectFit(2, 300, 1, 512, 307).width == 0);
    assert(ForMeHUD::lookbookInsetAspectFit(100, 2, 1, 512, 307).height == 0);
    const auto recoveredLive = ForMeHUD::lookbookInsetAspectFit(350, 210, 1, 512, 307);
    assert(recoveredLive.x == 2 && recoveredLive.y == 1 && recoveredLive.width == 346 && recoveredLive.height == 208);
    std::cout << "Live avatar preview: 6 explicit geometry and recovery cases passed\n";
    unsigned admissionCases = 0;
    for (bool active : {false, true})
        for (bool shown : {false, true})
            for (bool minimized : {false, true})
                for (bool photo : {false, true})
                    for (bool compare : {false, true})
                        for (bool fullscreen : {false, true})
                            for (bool capture : {false, true})
                            {
                                ++admissionCases;
                                const bool allowed = ForMeHUD::avatarPreviewShouldRender(
                                    active, shown, minimized, photo, compare, fullscreen, capture);
                                if (!active || !shown || minimized) assert(!allowed);
                                else if (capture) assert(allowed);
                                else assert(allowed == !(photo || compare || fullscreen));
                            }
    // A capture stays pending when paused. While lifecycle-active, admission
    // tracks the live owner state; an inactive close/minimized draw still waits
    // for the original activation path.
    bool pending = true;
    assert(!ForMeHUD::avatarPreviewShouldRender(true, true, true, true, false, false, pending));
    assert(!ForMeHUD::avatarPreviewShouldRender(true, false, false, true, false, false, pending));
    assert(!ForMeHUD::avatarPreviewShouldRender(false, true, false, true, false, false, pending));
    assert(ForMeHUD::avatarPreviewShouldRender(true, true, false, true, false, false, pending));
    pending = false; // consumed only by the unchanged successful capture path
    assert(!ForMeHUD::avatarPreviewShouldRender(true, true, false, true, false, false, pending));
    assert(!ForMeHUD::avatarPreviewShouldRender(true, true, false, false, true, false, pending));
    assert(!ForMeHUD::avatarPreviewShouldRender(true, true, false, false, false, true, pending));
    assert(ForMeHUD::avatarPreviewShouldRender(true, true, false, false, false, false, pending));
    assert(!ForMeHUD::avatarPreviewShouldRender(false, true, false, false, false, false, pending));
    std::cout << "Live avatar preview admission: " << admissionCases << " states and recovery transitions passed\n";
    for (int width = 320; width <= 3840; width += 8)
        for (int height = 360; height <= 2160; height += 24)
            for (bool open : {false, true})
            {
                const auto v = ForMeHUD::world(width, height, open);
                assert(v.dockLeft >= 12 && v.dockLeft + v.dockWidth <= width - 12);
                if (v.showChat)
                {
                    assert(v.chatBottom + v.chatHeight <= height - 82);
                    assert(12 + v.chatWidth + 12 <= v.dockLeft || v.chatBottom >= (open ? 260 : 94));
                }
            }
    for (int width = 320; width <= 3840; width += 16)
        for (int digits : {8, 60, 120, 240, 400})
        {
            const auto header = ForMeHUD::header(width, digits);
            assert(header.balanceLeft >= 0 && header.balanceWidth >= 96);
            assert(header.balanceLeft + header.balanceWidth <= width - 148);
            if (header.showBrand) assert(header.balanceLeft > 168);
            if (header.showLocation)
                assert(header.locationLeft + header.locationWidth + 16 <= header.balanceLeft);
            if (header.showConnection)
                assert(header.connectionLeft + 148 <= header.balanceLeft);
        }
    const auto reference = ForMeHUD::layout(1672, 940, false, 0, 588, 92);
    assert(reference.chatWidth == 380 && reference.chatHeight == 204 && reference.chatBottom == 24);
    const auto emptyDock = ForMeHUD::layout(580, 420, false, 0, 0, 0);
    assert(emptyDock.chatBottom == 24);
    for (int width = 320; width <= 3840; width += 16)
        for (int height = 360; height <= 2160; height += 24)
            for (bool collapsed : {false, true})
            for (int extra : {0, 32, 80, 112})
            for (int dockTop : {92, 153})
            {
                const int dockLeft = std::max(12, (width - 496) / 2);
                const auto value = ForMeHUD::layout(width, height, collapsed, extra, dockLeft, dockTop);
                assert(value.chatWidth <= width - 24);
                assert(value.chatHeight >= 96);
                assert(value.chatBottom + value.chatHeight <= height - 12);
                const bool horizontalGap = 12 + value.chatWidth + 16 <= dockLeft;
                const bool verticalGap = value.chatBottom >= dockTop + 12;
                assert(horizontalGap || verticalGap);
                const auto other = ForMeHUD::layout(width, height, !collapsed, 0, dockLeft, dockTop);
                assert(value.chatBottom == other.chatBottom && value.chatWidth == other.chatWidth);
            }
}
