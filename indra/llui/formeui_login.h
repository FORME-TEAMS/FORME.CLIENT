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
};

class LoginScreen
{
public:
    explicit LoginScreen(LoginActions actions = {});
    Manager& manager() { return mManager; }
    const Manager& manager() const { return mManager; }
    void reshape(float width, float height);

private:
    void build();
    Manager mManager;
    LoginActions mActions;
    Element* mCard{nullptr};
    Element* mUsername{nullptr};
    Element* mPassword{nullptr};
    Element* mRemember{nullptr};
    bool mRememberMe{false};
};
} // namespace FORMEUI
#endif
