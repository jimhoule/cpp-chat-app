#pragma once

#include "Gui.h"

#include "auth/AuthenticatedEvent.h"
#include "auth/AuthenticateFailedEvent.h"
#include "layer/Layer.h"
#include "observer/Observer.h"

// Forward declarations
class AuthApi;
class Logger;
class Navigation;
class ThemeSwitcher;

class SplashLayer : public Layer
{
public:
	SplashLayer(
		const std::string& id,
		const Gui& gui,
		Navigation& navigation,
		const ThemeSwitcher& themeSwitcher,
		AuthApi& authApi,
		const Logger& logger
	);

	void OnAttach() override;
	void OnDetach() override;
	void OnRender() override;
	void OnUpdate() override;

private:
	const Gui& m_gui;

	Navigation& m_navigation;

	// NOTE: const here because this layer only reads the theme by getting the current one
	const ThemeSwitcher& m_themeSwitcher;

	AuthApi& m_authApi;
	Observer<AuthenticatedEvent, SplashLayer> m_authenticatedObserver;
	Observer<AuthenticateFailedEvent, SplashLayer> m_authenticateFailedObserver;

	bool m_mustNavigateToLoginScreen = false;

	void HandleAuthenticated(const AuthenticatedEvent& authenticatedEvent);
	void HandleAuthenticateFailed(const AuthenticateFailedEvent& authenticateFailedEvent);
};
