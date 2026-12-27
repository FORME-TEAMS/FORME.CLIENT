/**
 * @file formeui_core.h
 * @brief Native C++ UI foundation for FORME.CLIENT.
 *
 * This module is independent from XUI/XML. Rendering is supplied by the
 * FORME UI renderer and the viewer's existing graphics backend.
 */
#ifndef LL_FORMEUI_CORE_H
#define LL_FORMEUI_CORE_H

#include <algorithm>
#include <cstdint>
#include <functional>
#include <memory>
#include <limits>
#include <string>
#include <vector>
#include <utility>

namespace FORMEUI
{
struct Color
{
    float r{0.f}, g{0.f}, b{0.f}, a{1.f};
};

struct Rect
{
    float left{0.f}, bottom{0.f}, width{0.f}, height{0.f};

    bool contains(float x, float y) const;
};

enum class ElementState : std::uint8_t
{
    Normal, Hovered, Pressed, Focused, Selected, Disabled
};

enum class ElementKind : std::uint8_t
{
    Panel, Label, Button, TextInput, Image
};

enum class LayoutMode : std::uint8_t
{
    Absolute, Vertical, Horizontal
};

struct Style
{
    Color background{0.12f, 0.10f, 0.16f, 0.94f};
    Color border{0.38f, 0.25f, 0.52f, 0.9f};
    Color foreground{0.94f, 0.92f, 0.98f, 1.f};
    float border_width{1.f};
    float radius{12.f};
    float padding{12.f};
    float gap{8.f};
    bool bold{false};
    bool large{false};
    bool centered{false};
};

class Element
{
public:
    explicit Element(std::string id, ElementKind kind = ElementKind::Panel);
    virtual ~Element() = default;

    Element(const Element&) = delete;
    Element& operator=(const Element&) = delete;

    Element& addChild(std::unique_ptr<Element> child);
    bool removeChild(const std::string& id);
    Element* find(const std::string& id);
    const Element* find(const std::string& id) const;

    const std::string& id() const { return mId; }
    ElementKind kind() const { return mKind; }
    void setText(std::string text) { mText = std::move(text); }
    const std::string& text() const { return mText; }
    void setPlaceholder(std::string placeholder) { mPlaceholder = std::move(placeholder); }
    const std::string& placeholder() const { return mPlaceholder; }
    void setSecure(bool secure) { mSecure = secure; }
    bool secure() const { return mSecure; }
    void setTextChanged(std::function<void(const std::string&)> callback) { mOnTextChanged = std::move(callback); }
    void setValue(std::string value);
    const std::string& value() const { return mValue; }
    std::size_t caret() const { return mCaret; }
    std::size_t selectionAnchor() const { return mSelectionAnchor; }
    void setCaret(std::size_t caret);
    void setSelection(std::size_t anchor, std::size_t caret);
    void clearSelection();
    bool hasSelection() const { return mSelectionAnchor != mCaret; }
    std::size_t selectionStart() const;
    std::size_t selectionEnd() const;
    bool eraseSelection();
    std::string selectedText() const;
    bool eraseBackward();
    bool eraseForward();
    bool eraseWordBackward();
    bool eraseWordForward();
    bool moveCaret(int direction, bool extendSelection = false);
    bool moveCaretByWord(int direction, bool extendSelection = false);
    bool moveCaretToBoundary(bool end, bool extendSelection = false);
    Element* parent() const { return mParent; }
    const std::vector<std::unique_ptr<Element>>& children() const { return mChildren; }

    void setBounds(const Rect& bounds) { mBounds = bounds; }
    const Rect& bounds() const { return mBounds; }
    void setVisible(bool visible) { mVisible = visible; }
    bool visible() const { return mVisible; }
    void setEnabled(bool enabled) { mEnabled = enabled; }
    bool enabled() const { return mEnabled; }
    void setLayout(LayoutMode mode) { mLayout = mode; }
    LayoutMode layout() const { return mLayout; }
    // Linear-layout sizing constraints and flexible space distribution.
    void setFlex(float grow, float shrink = 0.f)
    {
        mFlexGrow = std::max(0.f, grow);
        mFlexShrink = std::max(0.f, shrink);
    }
    void setMinSize(float width, float height)
    {
        mMinWidth = std::max(0.f, width);
        mMinHeight = std::max(0.f, height);
        mMaxWidth = std::max(mMaxWidth, mMinWidth);
        mMaxHeight = std::max(mMaxHeight, mMinHeight);
    }
    void setMaxSize(float width, float height)
    {
        mMaxWidth = std::max(mMinWidth, width);
        mMaxHeight = std::max(mMinHeight, height);
    }
    void setStyle(const Style& style) { mStyle = style; }
    const Style& style() const { return mStyle; }
    void setState(ElementState state) { mState = state; }
    ElementState state() const { return mState; }
    void setOnClick(std::function<void()> callback) { mOnClick = std::move(callback); }
    bool clickable() const { return static_cast<bool>(mOnClick); }
    void invokeClick()
    {
        if (!mOnClick || !mEnabled || !mVisible)
            return;

        // A click callback may mutate the element tree and destroy this element.
        // Keep a local copy so the callable remains alive for the duration.
        auto callback = mOnClick;
        callback();
    }

    virtual void measureAndArrange();

private:
    std::string mId;
    ElementKind mKind{ElementKind::Panel};
    std::string mText;
    std::string mValue;
    std::size_t mCaret{0};
    std::size_t mSelectionAnchor{0};
    std::string mPlaceholder;
    bool mSecure{false};
    std::function<void(const std::string&)> mOnTextChanged;
    Element* mParent{nullptr};
    std::vector<std::unique_ptr<Element>> mChildren;
    Rect mBounds;
    Style mStyle;
    LayoutMode mLayout{LayoutMode::Absolute};
    float mMinWidth{0.f};
    float mMinHeight{0.f};
    float mMaxWidth{std::numeric_limits<float>::max()};
    float mMaxHeight{std::numeric_limits<float>::max()};
    float mFlexGrow{0.f};
    float mFlexShrink{0.f};
    ElementState mState{ElementState::Normal};
    bool mVisible{true};
    bool mEnabled{true};
    std::function<void()> mOnClick;
};

class Renderer
{
public:
    // Draws the visible FORME UI tree using the viewer's active LLRender context.
    void draw(const Element& root);

private:
    void drawElement(const Element& element);
    void drawSolidRect(const Rect& bounds, const Color& color);
    void drawRoundedRect(const Rect& bounds, const Color& color, float radius);
    void drawBorder(const Rect& bounds, const Color& color, float thickness);
};

class Manager
{
public:
    Manager();
    Element& root() { return *mRoot; }
    const Element& root() const { return *mRoot; }

    void setViewport(float width, float height);
    void layout();
    Element* hitTest(float x, float y);
    void setPointerPosition(float x, float y);
    void setPointerDown(bool down);
    void setFocus(Element* element);
    void clearFocus();
    bool insertText(const std::string& utf8);
    bool backspace();
    bool deleteForward();
    bool deleteWord(int direction);
    bool moveCaret(int direction, bool extendSelection = false);
    bool moveCaretToBoundary(bool end, bool extendSelection = false);
    bool activateFocused();
    bool focusNext(bool reverse = false);
    bool clearFocusedText();
    bool selectAll();
    bool copyFocusedSelection(std::string& text);
    bool eraseFocusedSelection();
    Element* focused();

private:
    Element* hitTestRecursive(Element& element, float x, float y);
    bool containsElement(const Element& root, const Element* candidate) const;
    void pruneReferences();
    std::unique_ptr<Element> mRoot;
    Element* mFocused{nullptr};
    Element* mHovered{nullptr};
    Element* mPressed{nullptr};
    float mPointerX{0.f};
    float mPointerY{0.f};
    bool mPointerDown{false};
};

} // namespace FORMEUI
#endif
