// Copyright (C) 2026 ForMe.World contributors.
// SPDX-License-Identifier: LGPL-2.1-only
#include "formeui_text.h"

#include <cassert>
#include <iostream>
#include <string>

int main()
{
    using FORMEUI::Text::characterCount;
    using FORMEUI::Text::isValidUtf8;
    using FORMEUI::Text::nextBoundary;
    using FORMEUI::Text::previousBoundary;
    using FORMEUI::Text::previousWordBoundary;
    using FORMEUI::Text::nextWordBoundary;
    using FORMEUI::Text::selectionRange;

    const std::string mixed = "A\xC3\xA9\xE2\x82\xAC\xF0\x9F\x8C\x8D";
    assert(isValidUtf8(mixed));
    assert(characterCount(mixed) == 4);
    assert(nextBoundary(mixed, 0) == 1);
    assert(nextBoundary(mixed, 1) == 3);
    assert(nextBoundary(mixed, 3) == 6);
    assert(nextBoundary(mixed, 6) == 10);
    assert(previousBoundary(mixed, 10) == 6);
    assert(previousBoundary(mixed, 6) == 3);
    assert(previousBoundary(mixed, 3) == 1);
    assert(previousBoundary(mixed, 1) == 0);
    const auto reverseSelection = selectionRange(mixed, 6, 1);
    assert(reverseSelection.start == 1 && reverseSelection.end == 6);
    const auto forwardSelection = selectionRange(mixed, 1, 6);
    assert(forwardSelection.start == 1 && forwardSelection.end == 6);
    const auto snappedSelection = selectionRange(mixed, 2, 5);
    assert(snappedSelection.start == 1 && snappedSelection.end == 3);
    const auto emptySelection = selectionRange(mixed, 3, 3);
    assert(emptySelection.start == emptySelection.end);

    const std::string words = "FORME client 3D";
    assert(previousWordBoundary(words, 5) == 0);
    assert(previousWordBoundary(words, 6) == 0);
    assert(previousWordBoundary(words, 9) == 6);
    assert(nextWordBoundary(words, 0) == 5);
    assert(nextWordBoundary(words, 5) == 12);
    assert(nextWordBoundary(words, 7) == 12);
    assert(nextWordBoundary(words, 13) == words.size());
    const std::string unicodeWords = "FORME \xD0\xBC\xD0\xB8\xD1\x80";
    assert(nextWordBoundary(unicodeWords, 0) == 5);
    assert(nextWordBoundary(unicodeWords, 6) == unicodeWords.size());
    assert(previousWordBoundary(unicodeWords, unicodeWords.size()) == 6);

    assert(isValidUtf8(""));
    assert(isValidUtf8("plain ASCII"));
    assert(!isValidUtf8(std::string("\x80", 1)));                 // stray continuation
    assert(!isValidUtf8(std::string("\xC0\xAF", 2)));           // overlong encoding
    assert(!isValidUtf8(std::string("\xE0\x80\x80", 3)));     // overlong encoding
    assert(!isValidUtf8(std::string("\xED\xA0\x80", 3)));     // UTF-16 surrogate
    assert(!isValidUtf8(std::string("\xF4\x90\x80\x80", 4))); // above U+10FFFF
    assert(!isValidUtf8(std::string("\xF0\x9F\x8C", 3)));      // truncated sequence
    assert(!isValidUtf8(std::string("\xE2\x28\xA1", 3)));     // invalid continuation

    std::cout << "FORME UI UTF-8 validation and caret boundaries: 23 assertions passed\n";
    return 0;
}
