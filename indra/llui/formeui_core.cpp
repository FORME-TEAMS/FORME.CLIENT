/**
 * @file formeui_core.cpp
 * @brief Native C++ UI tree, basic layout and input hit testing.
 */
#include "llviewerprecompiledheaders.h"
#include "formeui_core.h"
#include "formeui_layout.h"
#include "formeui_text.h"
#include "llrender.h"
#include "llgl.h"
#include "llfontgl.h"
#include "llcolor4.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace FORMEUI
{
bool Rect::contains(float x, float y) const
{
    return x >= left && y >= bottom && x < left + width && y < bottom + height;
}

Element::Element(std::string id, ElementKind kind)
    : mId(std::move(id)), mKind(kind)
{
}


void Element::setValue(std::string value)
{
    // Keep malformed byte sequences out of the model and renderer.
    if (!Text::isValidUtf8(value))
        return;
    if (mValue == value)
        return;
    mValue = std::move(value);
    mCaret = mValue.size();
    mSelectionAnchor = mCaret;
    auto callback = mOnTextChanged;
    if (callback)
    {
        const std::string changedValue = mValue;
        callback(changedValue);
    }
}

void Element::setCaret(std::size_t caret)
{
    mCaret = Text::clampBoundary(mValue, caret);
    mSelectionAnchor = mCaret;
}

void Element::setSelection(std::size_t anchor, std::size_t caret)
{
    mSelectionAnchor = Text::clampBoundary(mValue, anchor);
    mCaret = Text::clampBoundary(mValue, caret);
}

void Element::clearSelection()
{
    mSelectionAnchor = mCaret;
}

std::size_t Element::selectionStart() const
{
    return std::min(mSelectionAnchor, mCaret);
}

std::size_t Element::selectionEnd() const
{
    return std::max(mSelectionAnchor, mCaret);
}

std::string Element::selectedText() const
{
    if (mSecure || !hasSelection())
        return std::string();
    return mValue.substr(selectionStart(), selectionEnd() - selectionStart());
}

bool Element::eraseSelection()
{
    if (!hasSelection())
        return false;
    const std::size_t start = selectionStart();
    mValue.erase(start, selectionEnd() - start);
    mCaret = start;
    mSelectionAnchor = start;
    auto callback = mOnTextChanged;
    if (callback)
    {
        const std::string changedValue = mValue;
        callback(changedValue);
    }
    return true;
}

bool Element::eraseBackward()
{
    if (eraseSelection())
        return true;
    if (mCaret == 0 || mValue.empty())
        return false;
    const std::size_t start = Text::previousBoundary(mValue, mCaret);
    mValue.erase(start, mCaret - start);
    mCaret = start;
    mSelectionAnchor = mCaret;
    auto callback = mOnTextChanged;
    if (callback)
    {
        const std::string changedValue = mValue;
        callback(changedValue);
    }
    return true;
}

bool Element::eraseForward()
{
    if (eraseSelection())
        return true;
    if (mCaret >= mValue.size())
        return false;
    const std::size_t end = Text::nextBoundary(mValue, mCaret);
    mValue.erase(mCaret, end - mCaret);
    mSelectionAnchor = mCaret;
    auto callback = mOnTextChanged;
    if (callback)
    {
        const std::string changedValue = mValue;
        callback(changedValue);
    }
    return true;
}

bool Element::eraseWordBackward()
{
    if (eraseSelection())
        return true;
    const std::size_t start = Text::previousWordBoundary(mValue, mCaret);
    if (start == mCaret)
        return false;
    mValue.erase(start, mCaret - start);
    mCaret = start;
    mSelectionAnchor = start;
    auto callback = mOnTextChanged;
    if (callback)
    {
        const std::string changedValue = mValue;
        callback(changedValue);
    }
    return true;
}

bool Element::eraseWordForward()
{
    if (eraseSelection())
        return true;
    const std::size_t end = Text::nextWordBoundary(mValue, mCaret);
    if (end == mCaret)
        return false;
    mValue.erase(mCaret, end - mCaret);
    mSelectionAnchor = mCaret;
    auto callback = mOnTextChanged;
    if (callback)
    {
        const std::string changedValue = mValue;
        callback(changedValue);
    }
    return true;
}

bool Element::moveCaret(int direction, bool extendSelection)
{
    if (!extendSelection && hasSelection())
    {
        setCaret(direction < 0 ? selectionStart() : selectionEnd());
        return true;
    }
    const std::size_t next = direction < 0
        ? Text::previousBoundary(mValue, mCaret)
        : Text::nextBoundary(mValue, mCaret);
    if (next == mCaret)
        return false;
    if (!extendSelection)
        mSelectionAnchor = next;
    mCaret = next;
    return true;
}

bool Element::moveCaretByWord(int direction, bool extendSelection)
{
    if (!extendSelection && hasSelection())
    {
        setCaret(direction < 0 ? selectionStart() : selectionEnd());
        return true;
    }
    const std::size_t next = direction < 0
        ? Text::previousWordBoundary(mValue, mCaret)
        : Text::nextWordBoundary(mValue, mCaret);
    if (next == mCaret)
        return false;
    if (!extendSelection)
        mSelectionAnchor = next;
    mCaret = next;
    return true;
}

Element& Element::addChild(std::unique_ptr<Element> child)
{
    if (!child || child->mParent)
        return *this;

    // Reject inserting this element or any ancestor below one of its
    // descendants; otherwise recursive traversal and destruction would cycle.
    for (Element* ancestor = this; ancestor; ancestor = ancestor->mParent)
        if (ancestor == child.get())
            return *this;

    child->mParent = this;
    mChildren.emplace_back(std::move(child));
    return *mChildren.back();
}

bool Element::removeChild(const std::string& id)
{
    const auto it = std::find_if(mChildren.begin(), mChildren.end(),
        [&id](const std::unique_ptr<Element>& child) { return child->id() == id; });
    if (it == mChildren.end())
        return false;
    (*it)->mParent = nullptr;
    mChildren.erase(it);
    return true;
}

Element* Element::find(const std::string& id)
{
    if (mId == id)
        return this;
    for (auto& child : mChildren)
        if (Element* result = child->find(id))
            return result;
    return nullptr;
}

const Element* Element::find(const std::string& id) const
{
    if (mId == id)
        return this;
    for (const auto& child : mChildren)
        if (const Element* result = child->find(id))
            return result;
    return nullptr;
}

void Element::measureAndArrange()
{
    const auto clampWidth = [](const Element& element, float value)
    {
        return std::max(element.mMinWidth, std::min(element.mMaxWidth, value));
    };
    const auto clampHeight = [](const Element& element, float value)
    {
        return std::max(element.mMinHeight, std::min(element.mMaxHeight, value));
    };

    if (mLayout == LayoutMode::Absolute)
    {
        for (auto& child : mChildren)
        {
            child->mBounds.width = clampWidth(*child, child->mBounds.width);
            child->mBounds.height = clampHeight(*child, child->mBounds.height);
            child->measureAndArrange();
        }
        return;
    }

    const float padding = std::max(0.f, mStyle.padding);
    const float gap = std::max(0.f, mStyle.gap);
    const float innerWidth = std::max(0.f, mBounds.width - 2.f * padding);
    const float innerHeight = std::max(0.f, mBounds.height - 2.f * padding);
    const bool vertical = mLayout == LayoutMode::Vertical;

    std::vector<Element*> visibleChildren;
    std::vector<FlexItem> flexItems;
    visibleChildren.reserve(mChildren.size());
    flexItems.reserve(mChildren.size());

    for (auto& child : mChildren)
    {
        if (!child->mVisible)
            continue;

        visibleChildren.push_back(child.get());
        flexItems.push_back({
            vertical ? child->mBounds.height : child->mBounds.width,
            vertical ? child->mMinHeight : child->mMinWidth,
            vertical ? child->mMaxHeight : child->mMaxWidth,
            child->mFlexGrow,
            child->mFlexShrink
        });
    }

    if (visibleChildren.empty())
        return;

    const float gapTotal = gap * static_cast<float>(visibleChildren.size() - 1);
    const float availableMain = std::max(0.f,
        (vertical ? innerHeight : innerWidth) - gapTotal);
    const std::vector<float> mainSizes =
        distributeFlexSizes(flexItems, availableMain);

    float cursor = vertical
        ? mBounds.bottom + mBounds.height - padding
        : mBounds.left + padding;

    for (std::size_t i = 0; i < visibleChildren.size(); ++i)
    {
        Element& child = *visibleChildren[i];
        Rect bounds = child.mBounds;
        if (vertical)
        {
            bounds.height = mainSizes[i];
            bounds.width = clampWidth(child, innerWidth);
            cursor -= bounds.height;
            bounds.left = mBounds.left + padding;
            bounds.bottom = cursor;
        }
        else
        {
            bounds.width = mainSizes[i];
            bounds.height = clampHeight(child, innerHeight);
            bounds.left = cursor;
            bounds.bottom = mBounds.bottom + padding +
                (innerHeight - bounds.height) * 0.5f;
        }

        child.mBounds = bounds;
        child.measureAndArrange();
        cursor += vertical ? -gap : (bounds.width + gap);
    }
}

void Renderer::drawSolidRect(const Rect& bounds, const Color& color)
{
    if (bounds.width <= 0.f || bounds.height <= 0.f || color.a <= 0.f)
        return;

    gGL.color4f(color.r, color.g, color.b, color.a);
    // LLRender exposes triangle primitives (not legacy GL_QUADS).
    gGL.begin(LLRender::TRIANGLE_STRIP);
    gGL.vertex2f(bounds.left, bounds.bottom);
    gGL.vertex2f(bounds.left, bounds.bottom + bounds.height);
    gGL.vertex2f(bounds.left + bounds.width, bounds.bottom);
    gGL.vertex2f(bounds.left + bounds.width, bounds.bottom + bounds.height);
    gGL.end();
}

void Renderer::drawRoundedRect(const Rect& bounds, const Color& color, float radius)
{
    if (bounds.width <= 0.f || bounds.height <= 0.f || color.a <= 0.f)
        return;

    const float r = std::max(0.f, std::min(radius,
        std::min(bounds.width, bounds.height) * 0.5f));
    if (r < 0.5f)
    {
        drawSolidRect(bounds, color);
        return;
    }

    // A triangle fan with six segments per corner provides a smooth,
    // resolution-independent rounded panel without external assets.
    constexpr int segmentsPerCorner = 6;
    constexpr float pi = 3.14159265358979323846f;
    const float centers[4][2] =
    {
        {bounds.left + bounds.width - r, bounds.bottom + r},
        {bounds.left + bounds.width - r, bounds.bottom + bounds.height - r},
        {bounds.left + r, bounds.bottom + bounds.height - r},
        {bounds.left + r, bounds.bottom + r}
    };
    const float startAngles[4] = {-90.f, 0.f, 90.f, 180.f};

    gGL.color4f(color.r, color.g, color.b, color.a);
    gGL.begin(LLRender::TRIANGLE_FAN);
    gGL.vertex2f(bounds.left + bounds.width * 0.5f,
        bounds.bottom + bounds.height * 0.5f);

    for (int corner = 0; corner < 4; ++corner)
    {
        for (int segment = 0; segment <= segmentsPerCorner; ++segment)
        {
            const float angle = (startAngles[corner] +
                90.f * static_cast<float>(segment) / segmentsPerCorner) * pi / 180.f;
            gGL.vertex2f(centers[corner][0] + std::cos(angle) * r,
                centers[corner][1] + std::sin(angle) * r);
        }
    }

    // Close the fan at its first perimeter vertex.
    gGL.vertex2f(centers[0][0], centers[0][1] - r);
    gGL.end();
}

void Renderer::drawBorder(const Rect& bounds, const Color& color, float thickness)
{
    if (bounds.width <= 0.f || bounds.height <= 0.f || thickness <= 0.f || color.a <= 0.f)
        return;

    const float t = std::min(thickness, std::min(bounds.width, bounds.height) * 0.5f);
    drawSolidRect({bounds.left, bounds.bottom, bounds.width, t}, color);
    drawSolidRect({bounds.left, bounds.bottom + bounds.height - t, bounds.width, t}, color);
    drawSolidRect({bounds.left, bounds.bottom + t, t, std::max(0.f, bounds.height - 2.f * t)}, color);
    drawSolidRect({bounds.left + bounds.width - t, bounds.bottom + t, t,
        std::max(0.f, bounds.height - 2.f * t)}, color);
}

void Renderer::drawElement(const Element& element)
{
    if (!element.visible())
        return;

    const Rect& bounds = element.bounds();
    const Style& style = element.style();
    Color background = style.background;
    Color border = style.border;

    if (element.state() == ElementState::Hovered)
    {
        background.r = std::min(1.f, background.r + 0.055f);
        background.g = std::min(1.f, background.g + 0.045f);
        background.b = std::min(1.f, background.b + 0.075f);
        border.a = std::min(1.f, border.a + 0.08f);
    }
    else if (element.state() == ElementState::Pressed)
    {
        background.r *= 0.82f;
        background.g *= 0.82f;
        background.b *= 0.82f;
    }
    else if (element.state() == ElementState::Selected)
    {
        background.r = std::min(1.f, background.r + 0.10f);
        background.b = std::min(1.f, background.b + 0.14f);
    }
    else if (element.state() == ElementState::Disabled)
    {
        background.a *= 0.48f;
        border.a *= 0.45f;
    }

    if (element.kind() == ElementKind::TextInput &&
        element.state() == ElementState::Focused)
    {
        border = {0.62f, 0.43f, 0.86f, 1.f};
        background.r = std::min(1.f, background.r + 0.018f);
        background.b = std::min(1.f, background.b + 0.035f);
    }

    const float borderWidth = std::max(0.f, std::min(style.border_width,
        std::min(bounds.width, bounds.height) * 0.5f));

    if (borderWidth > 0.f && border.a > 0.f)
    {
        // Draw the border as a rounded outer shape with an inset rounded fill.
        // This keeps the corners consistent instead of stacking square strips.
        drawRoundedRect(bounds, border, style.radius);
        if (background.a > 0.f)
        {
            const Rect inner{bounds.left + borderWidth, bounds.bottom + borderWidth,
                std::max(0.f, bounds.width - 2.f * borderWidth),
                std::max(0.f, bounds.height - 2.f * borderWidth)};
            drawRoundedRect(inner, background,
                std::max(0.f, style.radius - borderWidth));
        }
    }
    else if (background.a > 0.f)
    {
        drawRoundedRect(bounds, background, style.radius);
    }

    // Text is rendered by the viewer's native font atlas, not an external UI toolkit.
    if (element.kind() == ElementKind::Label ||
        element.kind() == ElementKind::Button ||
        element.kind() == ElementKind::TextInput)
    {
        std::string shown;
        if (element.kind() == ElementKind::TextInput)
        {
            shown = element.value().empty() ? element.placeholder() : element.value();
            if (element.secure() && !element.value().empty())
                shown.assign(Text::characterCount(element.value()), '*');
        }
        else
        {
            shown = element.text();
        }

        if (!shown.empty())
        {
            const bool placeholder = element.kind() == ElementKind::TextInput &&
                element.value().empty();
            const float textAlpha = placeholder ? style.foreground.a * 0.58f : style.foreground.a;
            const LLColor4 textColor(style.foreground.r, style.foreground.g,
                style.foreground.b, textAlpha);
            const F32 textX = style.centered
                ? bounds.left + bounds.width * 0.5f
                : bounds.left + std::max(8.f, style.padding);
            const F32 textY = bounds.bottom + bounds.height * 0.5f;
            LLFontGL* font = style.large
                ? LLFontGL::getFontSansSerifBig()
                : LLFontGL::getFontSansSerif();
            const U8 fontStyle = style.bold ? LLFontGL::BOLD : LLFontGL::NORMAL;
            const S32 availableTextWidth = std::max(0,
                ll_round(bounds.width - 2.f * std::max(8.f, style.padding)));
            std::size_t displayStart = 0;
            std::size_t caretOffset = 0;
            std::size_t selectionStartOffset = 0;
            std::size_t selectionEndOffset = 0;
            const bool textInput = element.kind() == ElementKind::TextInput;
            const bool secureInput = textInput && element.secure() &&
                !element.value().empty();
            if (textInput && !placeholder && element.state() == ElementState::Focused)
            {
                // Keep the caret visible by scrolling the rendered UTF-8 suffix.
                // Secure fields use one display glyph per character without
                // ever constructing a substring of the underlying password.
                caretOffset = secureInput
                    ? Text::characterCount(element.value().substr(0, element.caret()))
                    : element.caret();
                caretOffset = std::min(caretOffset, shown.size());
                displayStart = caretOffset;
                const F32 scrollWidth = std::max(0.f,
                    static_cast<F32>(availableTextWidth) - 12.f);
                while (displayStart > 0)
                {
                    const std::size_t previous = Text::previousBoundary(shown, displayStart);
                    if (font->getWidthF32(shown.substr(previous,
                            caretOffset - previous)) > scrollWidth)
                        break;
                    displayStart = previous;
                }
                if (element.hasSelection())
                {
                    selectionStartOffset = secureInput
                        ? Text::characterCount(element.value().substr(0,
                            element.selectionStart()))
                        : element.selectionStart();
                    selectionEndOffset = secureInput
                        ? Text::characterCount(element.value().substr(0,
                            element.selectionEnd()))
                        : element.selectionEnd();
                }
            }
            const std::string visibleText = shown.substr(displayStart);

            // Draw the selected range behind glyphs, clipped to the visible
            // suffix and field width. Password fields only measure mask glyphs.
            if (textInput && element.state() == ElementState::Focused &&
                element.hasSelection() && selectionEndOffset > displayStart)
            {
                const std::size_t visibleStart = std::max(selectionStartOffset, displayStart);
                const std::size_t visibleEnd = std::min(selectionEndOffset, shown.size());
                if (visibleEnd > visibleStart)
                {
                    const std::string prefix = visibleText.substr(0,
                        visibleStart - displayStart);
                    const std::string selected = visibleText.substr(
                        visibleStart - displayStart, visibleEnd - visibleStart);
                    const F32 selectionX = textX + font->getWidthF32(prefix);
                    const F32 selectionWidth = font->getWidthF32(selected);
                    const F32 innerRight = bounds.left + bounds.width -
                        std::max(8.f, style.padding);
                    const F32 visibleSelectionLeft = std::max(textX,
                        std::min(innerRight, selectionX));
                    const F32 visibleSelectionRight = std::max(visibleSelectionLeft,
                        std::min(innerRight, selectionX + selectionWidth));
                    if (visibleSelectionRight > visibleSelectionLeft)
                        drawRoundedRect({visibleSelectionLeft,
                            bounds.bottom + bounds.height * 0.24f,
                            visibleSelectionRight - visibleSelectionLeft,
                            bounds.height * 0.52f},
                            {0.35f, 0.23f, 0.58f, 0.82f}, 3.f);
                }
            }

            font->renderUTF8(visibleText, 0, textX, textY, textColor,
                style.centered ? LLFontGL::HCENTER : LLFontGL::LEFT,
                LLFontGL::VCENTER, fontStyle,
                LLFontGL::NO_SHADOW, S32_MAX, availableTextWidth);

            if (element.kind() == ElementKind::TextInput &&
                element.state() == ElementState::Focused)
            {
                const std::size_t visibleCaretOffset = caretOffset >= displayStart
                    ? caretOffset - displayStart : 0;
                const std::string visiblePrefix = visibleText.substr(0,
                    std::min(visibleCaretOffset, visibleText.size()));
                const F32 innerRight = bounds.left + bounds.width -
                    std::max(8.f, style.padding);
                // Keep the insertion caret inside the field even when the value
                // is longer than the visible text area. The display suffix scrolls
                // with the caret, and this clamp keeps its marker within the field.
                const F32 caretX = std::max(textX,
                    std::min(innerRight - 1.5f, textX + font->getWidthF32(visiblePrefix)));
                const Color caretColor = style.foreground;
                drawSolidRect({caretX, bounds.bottom + bounds.height * 0.22f,
                    1.5f, bounds.height * 0.56f}, caretColor);
            }
        }
    }

    // Children are drawn in insertion order; later children appear above earlier ones.
    for (const auto& child : element.children())
        drawElement(*child);
}

void Renderer::draw(const Element& root)
{
    // Flush queued geometry before switching to the FORME UI overlay pass.
    gGL.flush();

    // Keep the viewer's depth, cull and blend-enable state isolated from the
    // overlay pass. The guard restores the previous state when it leaves scope.
    {
        LLGLSUIDefault uiState;
        gGL.setSceneBlendType(LLRender::BT_ALPHA);
        drawElement(root);
        gGL.flush();
        gGL.color4f(1.f, 1.f, 1.f, 1.f);
    }
}

Manager::Manager() : mRoot(std::make_unique<Element>("forme-ui-root"))
{
    // The root is a transparent canvas; only explicitly styled child elements draw.
    Style rootStyle;
    rootStyle.background.a = 0.f;
    rootStyle.border.a = 0.f;
    rootStyle.border_width = 0.f;
    mRoot->setStyle(rootStyle);
}

void Manager::setViewport(float width, float height)
{
    mRoot->setBounds({0.f, 0.f, std::max(0.f, width), std::max(0.f, height)});
}

void Manager::layout()
{
    mRoot->measureAndArrange();
}

Element* Manager::hitTestRecursive(Element& element, float x, float y)
{
    if (!element.visible() || !element.enabled() || !element.bounds().contains(x, y))
        return nullptr;
    const auto& children = element.children();
    for (auto it = children.rbegin(); it != children.rend(); ++it)
        if (Element* hit = hitTestRecursive(**it, x, y))
            return hit;
    return &element;
}

Element* Manager::hitTest(float x, float y)
{
    return hitTestRecursive(*mRoot, x, y);
}

bool Manager::containsElement(const Element& root, const Element* candidate) const
{
    if (&root == candidate)
        return true;
    for (const auto& child : root.children())
        if (containsElement(*child, candidate))
            return true;
    return false;
}

void Manager::pruneReferences()
{
    // Compare pointer values against the live tree before dereferencing them.
    // Elements may be removed by callbacks while the manager still holds focus
    // or pointer-capture references.
    if (mFocused && !containsElement(*mRoot, mFocused))
        mFocused = nullptr;
    else if (mFocused && (!mFocused->visible() || !mFocused->enabled()))
    {
        mFocused->setState(ElementState::Normal);
        mFocused = nullptr;
    }

    if (mHovered && !containsElement(*mRoot, mHovered))
        mHovered = nullptr;
    else if (mHovered && (!mHovered->visible() || !mHovered->enabled()))
    {
        mHovered->setState(ElementState::Normal);
        mHovered = nullptr;
    }

    if (mPressed && !containsElement(*mRoot, mPressed))
        mPressed = nullptr;
    else if (mPressed && (!mPressed->visible() || !mPressed->enabled()))
    {
        mPressed->setState(mPressed == mFocused
            ? ElementState::Focused : ElementState::Normal);
        mPressed = nullptr;
    }
}

Element* Manager::focused()
{
    pruneReferences();
    return mFocused;
}

void Manager::setPointerPosition(float x, float y)
{
    pruneReferences();
    mPointerX = x;
    mPointerY = y;

    // Dragging inside or outside a text field extends the active selection.
    if (mPointerDown && mPressed &&
        mPressed->kind() == ElementKind::TextInput)
    {
        const Rect& bounds = mPressed->bounds();
        const Style& style = mPressed->style();
        LLFontGL* font = style.large
            ? LLFontGL::getFontSansSerifBig()
            : LLFontGL::getFontSansSerif();
        const F32 targetX = std::max(0.f,
            std::min(bounds.width - 2.f * std::max(8.f, style.padding),
                x - bounds.left - std::max(8.f, style.padding)));
        const std::string& value = mPressed->value();
        std::size_t caret = std::min(mPressed->caret(), value.size());
        std::size_t visibleStart = caret;
        const F32 scrollWidth = std::max(0.f,
            bounds.width - 2.f * std::max(8.f, style.padding) - 12.f);
        while (visibleStart > 0)
        {
            const std::size_t previous = Text::previousBoundary(value, visibleStart);
            const std::string candidate = value.substr(previous, caret - previous);
            const F32 width = mPressed->secure()
                ? font->getWidthF32(std::string(Text::characterCount(candidate), '*'))
                : font->getWidthF32(candidate);
            if (width > scrollWidth)
                break;
            visibleStart = previous;
        }
        caret = visibleStart;
        F32 previousWidth = 0.f;
        while (caret < value.size())
        {
            const std::size_t next = Text::nextBoundary(value, caret);
            const std::string character = value.substr(caret, next - caret);
            const F32 width = mPressed->secure()
                ? font->getWidthF32("*") : font->getWidthF32(character);
            if (targetX < (previousWidth + width) * 0.5f)
                break;
            caret = next;
            previousWidth += width;
        }
        mPressed->setSelection(mPressed->selectionAnchor(), caret);
    }

    Element* hit = hitTest(mPointerX, mPointerY);
    if (hit == mRoot.get())
        hit = nullptr;

    if (mHovered && mHovered != mPressed && mHovered != mFocused)
        mHovered->setState(ElementState::Normal);

    mHovered = hit;
    if (mHovered && mHovered != mPressed && mHovered != mFocused)
        mHovered->setState(ElementState::Hovered);

    if (mPressed && mPointerDown)
        mPressed->setState(ElementState::Pressed);
}

void Manager::setPointerDown(bool down)
{
    pruneReferences();
    if (down == mPointerDown)
        return;

    if (down)
    {
        mPointerDown = true;
        mPressed = hitTest(mPointerX, mPointerY);
        if (mPressed == mRoot.get())
            mPressed = nullptr;
        if (mPressed)
        {
            setFocus(mPressed);
            if (mPressed->kind() == ElementKind::TextInput)
            {
                const Rect& bounds = mPressed->bounds();
                const Style& style = mPressed->style();
                LLFontGL* font = style.large
                    ? LLFontGL::getFontSansSerifBig()
                    : LLFontGL::getFontSansSerif();
                const F32 targetX = std::max(0.f,
                    mPointerX - bounds.left - std::max(8.f, style.padding));
                const std::string& value = mPressed->value();
                std::size_t caret = std::min(mPressed->caret(), value.size());
                std::size_t visibleStart = caret;
                const F32 scrollWidth = std::max(0.f,
                    bounds.width - 2.f * std::max(8.f, style.padding) - 12.f);
                while (visibleStart > 0)
                {
                    const std::size_t previous = Text::previousBoundary(value, visibleStart);
                    const std::string candidate = value.substr(previous, caret - previous);
                    const F32 width = mPressed->secure()
                        ? font->getWidthF32(std::string(Text::characterCount(candidate), '*'))
                        : font->getWidthF32(candidate);
                    if (width > scrollWidth)
                        break;
                    visibleStart = previous;
                }
                caret = visibleStart;
                F32 previousWidth = 0.f;
                while (caret < value.size())
                {
                    const std::size_t next = Text::nextBoundary(value, caret);
                    const std::string character = value.substr(caret, next - caret);
                    const F32 width = mPressed->secure()
                        ? font->getWidthF32("*") : font->getWidthF32(character);
                    if (targetX < (previousWidth + width) * 0.5f)
                        break;
                    caret = next;
                    previousWidth += width;
                }
                mPressed->setCaret(caret);
            }
            mPressed->setState(ElementState::Pressed);
        }
        return;
    }

    Element* released = hitTest(mPointerX, mPointerY);
    if (released == mRoot.get())
        released = nullptr;

    Element* clicked = (released && released == mPressed) ? mPressed : nullptr;
    mPointerDown = false;
    if (mPressed)
        mPressed->setState(mPressed == mFocused
            ? ElementState::Focused : ElementState::Normal);
    mPressed = nullptr;

    if (mHovered && mHovered != mFocused)
        mHovered->setState(ElementState::Hovered);

    // Copy the callback before invoking it: handlers may change the UI tree.
    if (clicked)
        clicked->invokeClick();
}

void Manager::setFocus(Element* element)
{
    pruneReferences();
    if (element && !containsElement(*mRoot, element))
        return;
    if (element && (!element->visible() || !element->enabled()))
        return;
    if (mFocused == element)
        return;

    if (mFocused)
        mFocused->setState(ElementState::Normal);
    mFocused = element;
    if (mFocused)
        mFocused->setState(ElementState::Focused);
}

void Manager::clearFocus()
{
    pruneReferences();
    if (mFocused)
        mFocused->setState(ElementState::Normal);
    mFocused = nullptr;
}

bool Manager::insertText(const std::string& utf8)
{
    pruneReferences();
    if (!mFocused || mFocused->kind() != ElementKind::TextInput ||
        !mFocused->enabled() || !mFocused->visible() || utf8.empty() ||
        !Text::isValidUtf8(utf8))
        return false;

    Element* edited = mFocused;
    const std::size_t caret = edited->hasSelection()
        ? edited->selectionStart()
        : std::min(edited->caret(), edited->value().size());
    std::string value = edited->value();
    if (edited->hasSelection())
        value.erase(caret, edited->selectionEnd() - caret);
    value.insert(caret, utf8);
    edited->setValue(std::move(value));

    // Text-change handlers may replace or remove the focused field.
    pruneReferences();
    if (mFocused == edited)
        edited->setCaret(caret + utf8.size());
    return true;
}

bool Manager::backspace()
{
    pruneReferences();
    if (!mFocused || mFocused->kind() != ElementKind::TextInput ||
        !mFocused->enabled() || !mFocused->visible())
        return false;
    return mFocused->eraseBackward();
}

bool Manager::deleteForward()
{
    pruneReferences();
    if (!mFocused || mFocused->kind() != ElementKind::TextInput ||
        !mFocused->enabled() || !mFocused->visible())
        return false;
    return mFocused->eraseForward();
}

bool Manager::deleteWord(int direction)
{
    pruneReferences();
    if (!mFocused || mFocused->kind() != ElementKind::TextInput ||
        !mFocused->enabled() || !mFocused->visible())
        return false;
    return direction < 0
        ? mFocused->eraseWordBackward()
        : mFocused->eraseWordForward();
}

bool Manager::moveCaret(int direction, bool extendSelection)
{
    pruneReferences();
    if (!mFocused || mFocused->kind() != ElementKind::TextInput ||
        !mFocused->enabled() || !mFocused->visible())
        return false;
    return mFocused->moveCaret(direction, extendSelection);
}

bool Manager::moveCaretByWord(int direction, bool extendSelection)
{
    pruneReferences();
    if (!mFocused || mFocused->kind() != ElementKind::TextInput ||
        !mFocused->enabled() || !mFocused->visible())
        return false;
    return mFocused->moveCaretByWord(direction, extendSelection);
}

bool Manager::moveCaretToBoundary(bool end, bool extendSelection)
{
    pruneReferences();
    if (!mFocused || mFocused->kind() != ElementKind::TextInput ||
        !mFocused->enabled() || !mFocused->visible())
        return false;
    const std::size_t boundary = end ? mFocused->value().size() : 0;
    if (extendSelection)
        mFocused->setSelection(mFocused->selectionAnchor(), boundary);
    else
        mFocused->setCaret(boundary);
    return true;
}

bool Manager::activateFocused()
{
    pruneReferences();
    if (!mFocused || mFocused->kind() != ElementKind::Button ||
        !mFocused->enabled() || !mFocused->visible())
        return false;

    mFocused->invokeClick();
    return true;
}

bool Manager::focusNext(bool reverse)
{
    pruneReferences();
    std::vector<Element*> focusable;
    std::function<void(Element&)> collect = [&](Element& element)
    {
        if (!element.visible() || !element.enabled())
            return;
        if (element.kind() == ElementKind::TextInput ||
            (element.kind() == ElementKind::Button && element.clickable()))
            focusable.push_back(&element);
        for (const auto& child : element.children())
            collect(*child);
    };
    collect(*mRoot);
    if (focusable.empty())
        return false;

    auto current = std::find(focusable.begin(), focusable.end(), mFocused);
    std::size_t index = current == focusable.end()
        ? (reverse ? 0 : focusable.size() - 1)
        : static_cast<std::size_t>(std::distance(focusable.begin(), current));
    index = reverse
        ? (index + focusable.size() - 1) % focusable.size()
        : (index + 1) % focusable.size();
    setFocus(focusable[index]);
    return true;
}

bool Manager::selectAll()
{
    pruneReferences();
    if (!mFocused || mFocused->kind() != ElementKind::TextInput ||
        !mFocused->enabled() || !mFocused->visible() || mFocused->value().empty())
        return false;
    mFocused->setSelection(0, mFocused->value().size());
    return true;
}

bool Manager::copyFocusedSelection(std::string& text)
{
    pruneReferences();
    text.clear();
    if (!mFocused || mFocused->kind() != ElementKind::TextInput ||
        !mFocused->enabled() || !mFocused->visible() ||
        mFocused->secure() || !mFocused->hasSelection())
        return false;
    text = mFocused->selectedText();
    return !text.empty();
}

bool Manager::eraseFocusedSelection()
{
    pruneReferences();
    if (!mFocused || mFocused->kind() != ElementKind::TextInput ||
        !mFocused->enabled() || !mFocused->visible())
        return false;
    return mFocused->eraseSelection();
}

bool Manager::clearFocusedText()
{
    pruneReferences();
    if (!mFocused || mFocused->kind() != ElementKind::TextInput ||
        !mFocused->enabled() || !mFocused->visible())
        return false;
    mFocused->setValue(std::string());
    return true;
}
} // namespace FORMEUI
