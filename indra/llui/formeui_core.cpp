/**
 * @file formeui_core.cpp
 * @brief Native C++ UI tree, basic layout and input hit testing.
 */
#include "llviewerprecompiledheaders.h"
#include "formeui_core.h"

#include <algorithm>
#include <utility>

namespace FORMEUI
{
bool Rect::contains(float x, float y) const
{
    return x >= left && y >= bottom && x < left + width && y < bottom + height;
}

Element::Element(std::string id) : mId(std::move(id)) {}

Element& Element::addChild(std::unique_ptr<Element> child)
{
    if (!child || child.get() == this || child->mParent)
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
    if (mChildren.empty())
        return;

    if (mLayout == LayoutMode::Absolute)
    {
        for (auto& child : mChildren)
            child->measureAndArrange();
        return;
    }

    const float innerWidth = std::max(0.f, mBounds.width - 2.f * mStyle.padding);
    const float innerHeight = std::max(0.f, mBounds.height - 2.f * mStyle.padding);
    float cursor = mLayout == LayoutMode::Vertical
        ? mBounds.bottom + mBounds.height - mStyle.padding
        : mBounds.left + mStyle.padding;

    for (auto& child : mChildren)
    {
        if (!child->mVisible)
            continue;
        Rect bounds = child->mBounds;
        if (mLayout == LayoutMode::Vertical)
        {
            cursor -= bounds.height;
            bounds.left = mBounds.left + mStyle.padding;
            bounds.bottom = cursor;
            bounds.width = innerWidth;
            cursor -= mStyle.gap;
        }
        else
        {
            bounds.left = cursor;
            bounds.bottom = mBounds.bottom + mStyle.padding;
            bounds.height = innerHeight;
            cursor += bounds.width + mStyle.gap;
        }
        child->mBounds = bounds;
        child->measureAndArrange();
    }
}

Manager::Manager() : mRoot(std::make_unique<Element>("forme-ui-root"))
{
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

void Manager::setPointerPosition(float x, float y)
{
    mPointerX = x;
    mPointerY = y;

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
            mPressed->setState(ElementState::Pressed);
        }
        return;
    }

    Element* released = hitTest(mPointerX, mPointerY);
    if (released == mRoot.get())
        released = nullptr;

    Element* clicked = (released && released == mPressed) ? mPressed : nullptr;
    mPointerDown = false;
    mPressed = nullptr;

    if (mHovered && mHovered != mFocused)
        mHovered->setState(ElementState::Hovered);

    // Copy the callback before invoking it: handlers may change the UI tree.
    if (clicked)
        clicked->invokeClick();
}

void Manager::setFocus(Element* element)
{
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
    if (mFocused)
        mFocused->setState(ElementState::Normal);
    mFocused = nullptr;
}
} // namespace FORMEUI
