#include "layers/SplashLayer.h"

#include "auth/AuthApi.h"
#include "navigation/Navigation.h"
#include "themes/TextStyles.h"
#include "themes/Theme.h"
#include "themes/ThemeSwitcher.h"

// **********
// * PUBLIC *
// **********
SplashLayer::SplashLayer(
	const std::string& id,
	const Gui& gui,
	Navigation& navigation,
	const ThemeSwitcher& themeSwitcher,
	AuthApi& authApi,
	const Logger& logger
)
	: Layer(id, logger)
	, m_gui(gui)
	, m_navigation(navigation)
	, m_themeSwitcher(themeSwitcher)
	, m_authApi(authApi)
	, m_authenticatedObserver(*this, &SplashLayer::HandleAuthenticated)
	, m_authenticateFailedObserver(*this, &SplashLayer::HandleAuthenticateFailed)
{}

void SplashLayer::OnAttach()
{
	m_authApi.GetAuthenticatedSubject().Subscribe(&m_authenticatedObserver);
	m_authApi.GetAuthenticateFailedSubject().Subscribe(&m_authenticateFailedObserver);

	if (!m_authApi.HasStoredSession())
	{
		// NOTE: Navigating to login here would clear the layer stack before pushing into it while it is still pushing this layer so it is deferred to the next update
		m_mustNavigateToLoginScreen = true;

		return;
	}

	m_authApi.Authenticate();
}

void SplashLayer::OnDetach()
{
	m_authApi.GetAuthenticatedSubject().Unsubscribe(&m_authenticatedObserver);
	m_authApi.GetAuthenticateFailedSubject().Unsubscribe(&m_authenticateFailedObserver);
}

void SplashLayer::OnRender()
{
	const Theme& theme = m_themeSwitcher.GetCurrentTheme();

	// SPLASH WINDOW
	Gui::Window splashWindow = {};
	splashWindow.name = "splashWindow";
	splashWindow.size = m_gui.GetViewportSize();
	splashWindow.bgColor = theme.windowBackgroundColor;
	splashWindow.DrawContent = [this, &theme]() {
		// TITLE TEXT
		Gui::Font titleTextFont = {};
		titleTextFont.size = SPLASH_BRAND_TEXT_STYLE.fontSize;
		titleTextFont.weight = SPLASH_BRAND_TEXT_STYLE.fontWeight;

		Gui::Text titleText = {};
		titleText.value = "Chatwell";
		titleText.color = theme.brandTextColor;
		titleText.font = titleTextFont;

		const Vector2 titleTextSize = m_gui.GetTextSize(titleText);
		m_gui.AlignCenter(titleTextSize);
		m_gui.DrawText(titleText);
	};

	m_gui.DrawWindow(splashWindow);
}

void SplashLayer::OnUpdate()
{
	if (!m_mustNavigateToLoginScreen)
	{
		return;
	}

	m_mustNavigateToLoginScreen = false;
	m_navigation.GoToLoginScreen();
}

// ***********
// * PRIVATE *
// ***********
void SplashLayer::HandleAuthenticated(const AuthenticatedEvent&)
{
	m_navigation.GoToChatScreen();
}

void SplashLayer::HandleAuthenticateFailed(const AuthenticateFailedEvent&)
{
	m_mustNavigateToLoginScreen = true;
}
