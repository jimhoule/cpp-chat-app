#include "layers/LoginLayer.h"

#include "auth/AuthApi.h"
#include "navigation/Navigation.h"
#include "themes/BorderStyles.h"
#include "themes/Theme.h"
#include "themes/ThemeSwitcher.h"

// **********
// * PUBLIC *
// **********
LoginLayer::LoginLayer(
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
	, m_loggedInObserver(*this, &LoginLayer::HandleLoggedIn)
{}

void LoginLayer::OnAttach()
{
	m_authApi.GetLoggedInSubject().Subscribe(&m_loggedInObserver);
}

void LoginLayer::OnDetach()
{
	m_authApi.GetLoggedInSubject().Unsubscribe(&m_loggedInObserver);
	Reset();
}

void LoginLayer::OnSuspend()
{
	Reset();
}

void LoginLayer::OnRender()
{
	const Theme& theme = m_themeSwitcher.GetCurrentTheme();

	Gui::Border outlineBorder = {};
	outlineBorder.color = theme.borderColor;
	outlineBorder.height = OUTLINE_BORDER_STYLE.height;

	Gui::Window loginWindow = {};
	loginWindow.name = "LoginWindow";
	loginWindow.size = m_gui.GetViewportSize();
	loginWindow.bgColor = theme.windowBackgroundColor;
	loginWindow.DrawContent = [this, &theme, &outlineBorder]() {
		const Vector2 loginWindowAvailableSpace = m_gui.GetAvailableSpace();

		// LOGIN FORM CONTAINER
		Gui::Container loginFormContainer = {};
		loginFormContainer.id = "LoginFormContainer";
		loginFormContainer.size = Vector2(loginWindowAvailableSpace.x * 0.30f, loginWindowAvailableSpace.y * 0.60f);
		loginFormContainer.cornerRounding = 10.f;
		loginFormContainer.bgColor = theme.surfaceColor;
		loginFormContainer.border = outlineBorder;
		loginFormContainer.DrawContent = [this, &theme, &outlineBorder](const Gui::Container::State&) {
			const Vector2 loginFormContainerAvailableSpace = m_gui.GetAvailableSpace();

			// TITLE CONTAINER
			Gui::Container titleContainer = {};
			titleContainer.id = "TitleContainer";
			titleContainer.size = Vector2(loginFormContainerAvailableSpace.x, loginFormContainerAvailableSpace.y * 0.25f);
			titleContainer.bgColor = Rgba::TRANSPARENT;
			titleContainer.DrawContent = [this, &theme](const Gui::Container::State&) {
				// TITLE TEXT
				Gui::Text titleText = {};
				titleText.value = "Login";
				titleText.height = 40.0f;
				titleText.color = theme.brandTextColor;

				Vector2 titleTextSize = m_gui.GetTextSize(titleText);
				m_gui.AlignCenter(titleTextSize);
				m_gui.DrawText(titleText);
			};

			m_gui.DrawContainer(titleContainer);

			// INPUTS CONTAINER
			Gui::Container inputsContainer = {};
			inputsContainer.id = "InputsContainer";
			inputsContainer.size = Vector2(loginFormContainerAvailableSpace.x, loginFormContainerAvailableSpace.y * 0.50f);
			inputsContainer.padding = Vector2(15.0f, 0.0f);
			inputsContainer.bgColor = Rgba::TRANSPARENT;
			inputsContainer.DrawContent = [this, &theme, &outlineBorder](const Gui::Container::State&) {
				const Vector2 inputsContainerAvailableSpace = m_gui.GetAvailableSpace();

				// EMAIL TEXT INPUT SINGLELINE
				Gui::Placeholder emailTextInputPlaceholder = {};
				emailTextInputPlaceholder.color = theme.placeholderTextColor;
				emailTextInputPlaceholder.text = "Email";

				Gui::TextInput emailTextInput = {};
				emailTextInput.id = "EmailTextInput";
				emailTextInput.padding = Vector2(15.0f, 15.0f);
				emailTextInput.cornerRounding = 10.f;
				emailTextInput.bgColor = theme.inputBackgroundColor;
				emailTextInput.placeholder = emailTextInputPlaceholder;
				emailTextInput.textColor = theme.textColor;
				emailTextInput.border = outlineBorder;

				Gui::TextInputSingleline emailTextInputSingleline = {};
				emailTextInputSingleline.textInput = emailTextInput;
				emailTextInputSingleline.width = inputsContainerAvailableSpace.x;

				m_gui.DrawTextInputSingleline(m_email, emailTextInputSingleline);

				// PASSWORD TEXT INPUT SINGLELINE
				Gui::Placeholder passwordTextInputPlaceholder = {};
				passwordTextInputPlaceholder.color = theme.placeholderTextColor;
				passwordTextInputPlaceholder.text = "Password";

				Gui::TextInput passwordTextInput = {};
				passwordTextInput.id = "PasswordTextInput";
				passwordTextInput.padding = Vector2(15.0f, 15.0f);
				passwordTextInput.cornerRounding = 10.f;
				passwordTextInput.bgColor = theme.inputBackgroundColor;
				passwordTextInput.placeholder = passwordTextInputPlaceholder;
				passwordTextInput.textColor = theme.textColor;
				passwordTextInput.border = outlineBorder;

				Gui::TextInputSingleline passwordTextInputSingleline = {};
				passwordTextInputSingleline.textInput = passwordTextInput;
				passwordTextInputSingleline.width = inputsContainerAvailableSpace.x;

				m_gui.SetPositionY(inputsContainerAvailableSpace.y * 0.50f);
				m_gui.DrawTextInputSingleline(m_password, passwordTextInputSingleline);
			};

			m_gui.SetPositionY(titleContainer.size.y);
			m_gui.DrawContainer(inputsContainer);

			// BUTTONS CONTAINER
			Gui::Container buttonsContainer = {};
			buttonsContainer.id = "ButtonsContainer";
			buttonsContainer.size = Vector2(loginFormContainerAvailableSpace.x, loginFormContainerAvailableSpace.y * 0.25f);
			buttonsContainer.padding = Vector2(15.0f, 0.0f);
			buttonsContainer.bgColor = Rgba::TRANSPARENT;
			buttonsContainer.DrawContent = [this, &theme](const Gui::Container::State&) {
				const Vector2 buttonsContainerAvailableSpace = m_gui.GetAvailableSpace();

				// LOGIN BUTTON
				Gui::Button loginButton = {};
				loginButton.label = "Login";
				loginButton.size = Vector2(buttonsContainerAvailableSpace.x, buttonsContainerAvailableSpace.y * 0.50f);
				loginButton.bgColor = theme.primaryButtonColor;
				loginButton.bgColorActive = theme.primaryButtonColorActive;
				loginButton.bgColorHovered = theme.primaryButtonColorHovered;
				loginButton.textColor = theme.primaryButtonTextColor;
				loginButton.cornerRounding = 50.0f;
				loginButton.isDisabled = m_email.empty() || m_password.empty();
				loginButton.OnClick = [this]() {
					HandleLoginButtonClicked();
				};

				m_gui.DrawButton(loginButton);

				// REGISTER BUTTON CONTAINER
				const std::string registerTextValue = "Don't have an account ? ";
				Vector2 registerTextValueSize = m_gui.GetTextSize(registerTextValue);

				const std::string registerButtonLabel = "Register";
				Vector2 registerButtonLabelSize = m_gui.GetTextSize(registerButtonLabel);

				/**
				 * NOTES:
				 * 	- The container is exactly as wide as the text and the label together
				 * 	- The trailing space in registerTextValue separates the text from the link
				 */
				Gui::Container registerButtonContainer = {};
				registerButtonContainer.id = "RegisterButtonContainer";
				registerButtonContainer.size = Vector2(registerTextValueSize.x + registerButtonLabelSize.x, registerTextValueSize.y);
				registerButtonContainer.bgColor = Rgba::TRANSPARENT;
				registerButtonContainer.DrawContent = [this, &registerButtonLabel, &registerTextValue, &theme](const Gui::Container::State&) {
					// REGISTER TEXT
					Gui::Text registerText = {};
					registerText.color = theme.mutedTextColor;
					registerText.value = registerTextValue;

					m_gui.DrawText(registerText);

					// REGISTER BUTTON
					Gui::Button registerButton = {};
					registerButton.label = registerButtonLabel;
					registerButton.size = m_gui.GetTextSize(registerButtonLabel);
					registerButton.bgColor = Rgba::TRANSPARENT;
					registerButton.bgColorActive = Rgba::TRANSPARENT;
					registerButton.bgColorHovered = Rgba::TRANSPARENT;
					registerButton.textColor = theme.linkTextColor;
					registerButton.OnClick = [this]() {
						HandleRegisterButtonClicked();
					};

					// NOTE: No extra gap because the container width does not include one
					m_gui.DisplayInline(0.0f);
					m_gui.DrawButton(registerButton);
				};

				m_gui.AlignCenter(registerButtonContainer.size);
				m_gui.DrawContainer(registerButtonContainer);
			};

			m_gui.SetPositionY(titleContainer.size.y + inputsContainer.size.y);
			m_gui.DrawContainer(buttonsContainer);
		};

		m_gui.AlignCenter(loginFormContainer.size);
		m_gui.DrawContainer(loginFormContainer);
	};

	m_gui.DrawWindow(loginWindow);
}

// ***********
// * PRIVATE *
// ***********
void LoginLayer::HandleLoginButtonClicked()
{
	AuthApi::LoginParams loginParams = {};
	loginParams.email = m_email;
	loginParams.password = m_password;
	m_authApi.Login(loginParams);
}

void LoginLayer::HandleRegisterButtonClicked()
{
	m_navigation.GoToRegisterScreen();
}

void LoginLayer::HandleLoggedIn(const LoggedInEvent&)
{
	m_navigation.GoToChatScreen();
}

void LoginLayer::Reset()
{
	m_email = "";
	m_password = "";
}
