#include "layers/RegisterLayer.h"

#include "auth/AuthApi.h"
#include "navigation/Navigation.h"
#include "themes/BorderStyles.h"
#include "themes/Theme.h"
#include "themes/ThemeSwitcher.h"

// **********
// * PUBLIC *
// **********
RegisterLayer::RegisterLayer(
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
	, m_registeredObserver(*this, &RegisterLayer::HandleRegistered)
{}

void RegisterLayer::OnAttach()
{
	m_authApi.GetRegisteredSubject().Subscribe(&m_registeredObserver);
}

void RegisterLayer::OnDetach()
{
	m_authApi.GetRegisteredSubject().Unsubscribe(&m_registeredObserver);
	Reset();
}

void RegisterLayer::OnRender()
{
	const Theme& theme = m_themeSwitcher.GetCurrentTheme();

	Gui::Border outlineBorder = {};
	outlineBorder.color = theme.borderColor;
	outlineBorder.height = OUTLINE_BORDER_STYLE.height;

	Gui::Window registerWindow = {};
	registerWindow.name = "RegisterWindow";
	registerWindow.size = m_gui.GetViewportSize();
	registerWindow.bgColor = theme.windowBackgroundColor;
	registerWindow.DrawContent = [this, &theme, &outlineBorder]() {
		const Vector2 registerWindowAvailableSpace = m_gui.GetAvailableSpace();

		// REGISTER FORM CONTAINER
		Gui::Container registerFormContainer = {};
		registerFormContainer.id = "RegisterFormContainer";
		registerFormContainer.size = Vector2(registerWindowAvailableSpace.x * 0.30f, registerWindowAvailableSpace.y * 0.70f);
		registerFormContainer.cornerRounding = 10.f;
		registerFormContainer.bgColor = theme.surfaceColor;
		registerFormContainer.border = outlineBorder;
		registerFormContainer.DrawContent = [this, &theme, &outlineBorder](const Gui::Container::State&) {
			const Vector2 registerFormContainerAvailableSpace = m_gui.GetAvailableSpace();

			// TITLE CONTAINER
			Gui::Container titleContainer = {};
			titleContainer.id = "TitleContainer";
			titleContainer.size = Vector2(registerFormContainerAvailableSpace.x, registerFormContainerAvailableSpace.y * 0.20f);
			titleContainer.bgColor = Rgba::TRANSPARENT;
			titleContainer.DrawContent = [this, &theme](const Gui::Container::State&) {
				// TITLE TEXT
				Gui::Text titleText = {};
				titleText.value = "Register";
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
			inputsContainer.size = Vector2(registerFormContainerAvailableSpace.x, registerFormContainerAvailableSpace.y * 0.60f);
			inputsContainer.padding = Vector2(15.0f, 0.0f);
			inputsContainer.bgColor = Rgba::TRANSPARENT;
			inputsContainer.DrawContent = [this, &theme, &outlineBorder](const Gui::Container::State&) {
				const Vector2 inputsContainerAvailableSpace = m_gui.GetAvailableSpace();

				// FIRSTNAME TEXT INPUT SINGLELINE
				Gui::Placeholder firstNameTextInputPlaceholder = {};
				firstNameTextInputPlaceholder.color = theme.placeholderTextColor;
				firstNameTextInputPlaceholder.text = " FirstName";

				Gui::TextInput firstNameTextInput = {};
				firstNameTextInput.id = "FirstNameTextInput";
				firstNameTextInput.padding = Vector2(15.0f, 15.0f);
				firstNameTextInput.cornerRounding = 10.f;
				firstNameTextInput.bgColor = theme.inputBackgroundColor;
				firstNameTextInput.placeholder = firstNameTextInputPlaceholder;
				firstNameTextInput.textColor = theme.textColor;
				firstNameTextInput.border = outlineBorder;

				Gui::TextInputSingleline firstNameTextInputSingleline = {};
				firstNameTextInputSingleline.textInput = firstNameTextInput;
				firstNameTextInputSingleline.width = inputsContainerAvailableSpace.x;

				m_gui.DrawTextInputSingleline(m_firstName, firstNameTextInputSingleline);

				// LASTNAME TEXT INPUT SINGLELINE
				Gui::Placeholder lastNameTextInputPlaceholder = {};
				lastNameTextInputPlaceholder.color = theme.placeholderTextColor;
				lastNameTextInputPlaceholder.text = " LastName";

				Gui::TextInput lastNameTextInput = {};
				lastNameTextInput.id = "LastNameTextInput";
				lastNameTextInput.padding = Vector2(15.0f, 15.0f);
				lastNameTextInput.cornerRounding = 10.f;
				lastNameTextInput.bgColor = theme.inputBackgroundColor;
				lastNameTextInput.placeholder = lastNameTextInputPlaceholder;
				lastNameTextInput.textColor = theme.textColor;
				lastNameTextInput.border = outlineBorder;

				Gui::TextInputSingleline lastNameTextInputSingleline = {};
				lastNameTextInputSingleline.textInput = lastNameTextInput;
				lastNameTextInputSingleline.width = inputsContainerAvailableSpace.x;

				m_gui.SetPositionY(inputsContainerAvailableSpace.y * 0.25f);
				m_gui.DrawTextInputSingleline(m_lastName, lastNameTextInputSingleline);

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

				m_gui.SetPositionY(inputsContainerAvailableSpace.y * 0.50f);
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

				m_gui.SetPositionY(inputsContainerAvailableSpace.y * 0.75f);
				m_gui.DrawTextInputSingleline(m_password, passwordTextInputSingleline);
			};

			m_gui.SetPositionY(titleContainer.size.y);
			m_gui.DrawContainer(inputsContainer);

			// BUTTONS CONTAINER
			Gui::Container buttonsContainer = {};
			buttonsContainer.id = "ButtonsContainer";
			buttonsContainer.size = Vector2(registerFormContainerAvailableSpace.x, registerFormContainerAvailableSpace.y * 0.20f);
			buttonsContainer.padding = Vector2(15.0f, 0.0f);
			buttonsContainer.bgColor = Rgba::TRANSPARENT;
			buttonsContainer.DrawContent = [this, &theme](const Gui::Container::State&) {
				const Vector2 buttonsContainerAvailableSpace = m_gui.GetAvailableSpace();

				// REGISTER BUTTON
				Gui::Button registerButton = {};
				registerButton.label = "Register";
				registerButton.size = Vector2(buttonsContainerAvailableSpace.x, buttonsContainerAvailableSpace.y * 0.50f);
				registerButton.bgColor = theme.primaryButtonColor;
				registerButton.bgColorActive = theme.primaryButtonColorActive;
				registerButton.bgColorHovered = theme.primaryButtonColorHovered;
				registerButton.textColor = theme.primaryButtonTextColor;
				registerButton.cornerRounding = 50.0f;
				registerButton.isDisabled = m_firstName.empty() || m_lastName.empty() || m_email.empty() || m_password.empty();
				registerButton.OnClick = [this]() {
					HandleRegisterButtonClicked();
				};

				m_gui.DrawButton(registerButton);

				// LOGIN BUTTON CONTAINER
				const std::string loginTextValue = "Already have an account ? ";
				Vector2 loginTextValueSize = m_gui.GetTextSize(loginTextValue);

				const std::string loginButtonLabel = "Login";
				Vector2 loginButtonLabelSize = m_gui.GetTextSize(loginButtonLabel);

				/**
				 * NOTES:
				 * 	- The container is exactly as wide as the text and the label together
				 * 	- The trailing space in loginTextValue separates the text from the link
				 */
				Gui::Container loginButtonContainer = {};
				loginButtonContainer.id = "LoginButtonContainer";
				loginButtonContainer.size = Vector2(loginTextValueSize.x + loginButtonLabelSize.x, loginTextValueSize.y);
				loginButtonContainer.bgColor = Rgba::TRANSPARENT;
				loginButtonContainer.DrawContent = [this, &loginButtonLabel, &loginTextValue, &theme](const Gui::Container::State&) {
					// LOGIN TEXT
					Gui::Text loginText = {};
					loginText.color = theme.mutedTextColor;
					loginText.value = loginTextValue;

					m_gui.DrawText(loginText);

					// LOGIN BUTTON
					Gui::Button loginButton = {};
					loginButton.label = loginButtonLabel;
					loginButton.size = m_gui.GetTextSize(loginButtonLabel);
					loginButton.bgColor = Rgba::TRANSPARENT;
					loginButton.bgColorActive = Rgba::TRANSPARENT;
					loginButton.bgColorHovered = Rgba::TRANSPARENT;
					loginButton.textColor = theme.linkTextColor;
					loginButton.OnClick = [this]() {
						HandleLoginButtonClicked();
					};

					// NOTE: No extra gap because the container width does not include one
					m_gui.DisplayInline(0.0f);
					m_gui.DrawButton(loginButton);
				};

				m_gui.AlignCenter(loginButtonContainer.size);
				m_gui.DrawContainer(loginButtonContainer);
			};

			m_gui.SetPositionY(titleContainer.size.y + inputsContainer.size.y);
			m_gui.DrawContainer(buttonsContainer);
		};

		m_gui.AlignCenter(registerFormContainer.size);
		m_gui.DrawContainer(registerFormContainer);
	};

	m_gui.DrawWindow(registerWindow);
}

// ***********
// * PRIVATE *
// ***********
void RegisterLayer::HandleLoginButtonClicked()
{
	m_navigation.GoBack();
}

void RegisterLayer::HandleRegisterButtonClicked()
{
	AuthApi::RegisterParams registerParams = {};
	registerParams.firstName = m_firstName;
	registerParams.lastName = m_lastName;
	registerParams.email = m_email;
	registerParams.password = m_password;
	m_authApi.Register(registerParams);
}

void RegisterLayer::HandleRegistered(const RegisteredEvent&)
{
	m_navigation.GoToChatScreen();
}

void RegisterLayer::Reset()
{
	m_firstName = "";
	m_lastName = "";
	m_email = "";
	m_password = "";
}
