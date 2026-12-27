/**
 * @file formeui_login.h
 * @brief Native C++ login screen composition for FORME.CLIENT.
 */
#ifndef LL_FORMEUI_LOGIN_H
#define LL_FORMEUI_LOGIN_H

#include "formeui_core.h"

#include <functional>
#include <memory>
#include <string>

namespace FORMEUI
{
struct LoginActions
{
    std::function<void(const std::string&, const std::string&, bool)> onLogin;
    std::function<void()> onRegister;
    std::function<void()> onForgotPassword;
    std::function<void()> onSettings;
};

class LoginScreen
{
public:
    explicit LoginScreen(LoginActions actions = {});
    Manager& manager() { return mManager; }
    const Manager& manager() const { return mManager; }
    void reshape(float width, float height);
    void draw();
    bool handleCharacter(const std::string& utf8);
    bool handleBackspace();
    bool handleDelete();
    bool handleWordBackspace();
    bool handleWordDelete();
    bool handleSelectAll();
    bool selectedText(std::string& text) const;
    bool handleCut();
    bool handlePaste(const std::string& utf8);
    bool handleArrowLeft(bool extendSelection = false);
    bool handleArrowRight(bool extendSelection = false);
    bool handleWordLeft(bool extendSelection = false);
    bool handleWordRight(bool extendSelection = false);
    bool handleHome(bool extendSelection = false);
    bool handleEnd(bool extendSelection = false);
    bool handleTab(bool reverse = false);
    bool handleEnter();
    void handlePointerMove(float x, float y);
    void handlePointerDown(float x, float y);
    void handlePointerUp(float x, float y);
    bool rememberMe() const { return mRememberMe; }
    void setRememberMe(bool remember);
    void setCredentials(const std::string& username, const std::string& password,
                        bool hasSavedPassword, bool remember);

private:
    void build();
    Manager mManager;
    Renderer mRenderer;
    LoginActions mActions;
    Element* mCard{nullptr};
    Element* mUsername{nullptr};
    Element* mPassword{nullptr};
    Element* mRemember{nullptr};
    bool mRememberMe{false};
};
} // namespace FORMEUI
#endif
