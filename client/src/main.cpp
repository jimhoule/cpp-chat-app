#include "auth/AuthApi.h"
#include "conversations/ConversationsApi.h"
#include "debug/DebugLogger.h"
#include "debug/DebugOverlay.h"
#include "deserializers/LoggedinSocketEventPayloadDeserializer.h"
#include "deserializers/RegisteredSocketEventPayloadDeserializer.h"
#include "filesystem/LocalDataDirectory.h"
#include "layer/LayerStack.h"
#include "layers/ChatLayer.h"
#include "layers/LoginLayer.h"
#include "layers/RegisterLayer.h"
#include "layers/SplashLayer.h"
#include "log/Logger.h"
#include "messages/MessagesApi.h"
#include "navigation/Navigation.h"
#include "presences/PresencesApi.h"
#include "sessions/SessionStore.h"
#include "settings/SettingsStore.h"
#include "socket/TcpClient.h"
#include "themes/TextStyles.h"
#include "themes/ThemeName.h"
#include "themes/ThemeSwitcher.h"
#include "themes/Themes.h"
#include "users/UsersApi.h"

#include <GLAD/glad.h>
#include <GLFW/glfw3.h>

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <utility>

int main()
{
	if(!glfwInit())
	{
		std::cout << "Failed to initialize GLFW" << std::endl;
		return EXIT_FAILURE;
	}

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);  // 3.2+ only
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);            // Required on Mac

	constexpr int WINDOW_WIDTH = 1280;
	constexpr int WINDOW_HEIGHT = 720;
	const std::string windowTitle = "Login";

	GLFWwindow* glfwWindow = glfwCreateWindow(
		WINDOW_WIDTH,
		WINDOW_HEIGHT,
		windowTitle.c_str(),
		NULL,
		NULL
	);

	if(glfwWindow == nullptr)
	{
		std::cout << "Failed to open GLFW Window" << std::endl;
		return EXIT_FAILURE;
	}
	glfwMakeContextCurrent(glfwWindow);

	if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
	{
		std::cout << "Failed to initialize GLAD" << std::endl;
		return EXIT_FAILURE;
	}

	glViewport(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT);

	// Gui
	Gui gui = {};
	const Gui::InitResult guiInitResult = gui.Init(glfwWindow, BODY_TEXT_STYLE.fontSize);
	if (guiInitResult != Gui::InitResult::OK)
	{
		std::cout << "Failed to initialize GUI, " + gui.ConvertInitResultToString(guiInitResult) << std::endl;
		return EXIT_FAILURE;
	}

	// Layer stack
	LayerStack layerStack = {};

	// Debug overlay
	DebugOverlay debugOverlay(gui, layerStack);

	// Loggers
	Logger authApiLogger("AUTH", "client/src/auth/AuthApi");
	Logger conversationsApiLogger("CONVERSATIONS", "client/src/conversations/ConversationsApi");
	Logger filesystemLogger("FILESYSTEM", "client/src/filesystem/LocalDataDirectory");
	Logger messagesApiLogger("MESSAGES", "client/src/messages/MessagesApi");
	Logger presencesApiLogger("PRESENCES", "client/src/presences/PresencesApi");
	Logger usersApiLogger("USERS", "client/src/users/UsersApi");
	Logger navigationLogger("NAVIGATION", "client/src/navigation/Navigation");
	Logger sessionStoreLogger("SESSION", "client/src/sessions/SessionStore");
	Logger settingsStoreLogger("SETTINGS", "client/src/settings/SettingsStore");
	Logger tcpClientLogger("CLIENT", "core/src/socket/TcpClient");
	Logger themesLogger("THEMES", "client/src/themes/ThemeSwitcher");
	DebugLogger chatLogger("CHAT", "client/src/layers/ChatLayer", debugOverlay);
	DebugLogger loginLogger("LOGIN", "client/src/layers/LoginLayer", debugOverlay);
	DebugLogger registerLogger("REGISTER", "client/src/layers/RegisterLayer", debugOverlay);
	DebugLogger splashLogger("SPLASH", "client/src/layers/SplashLayer", debugOverlay);

	// Tcp client
	constexpr std::chrono::seconds PING_INTERVAL = std::chrono::seconds(30);
	TcpClient tcpClient(PING_INTERVAL, tcpClientLogger);
	constexpr int SERVER_PORT = 5000;
	const bool isConnected = tcpClient.Connect(SERVER_PORT, "127.0.0.1");
	if (!isConnected)
	{
		return EXIT_FAILURE;
	}

	// Filesystem
	LocalDataDirectory localDataDirectory(filesystemLogger);

	// Stores
	SessionStore sessionStore(localDataDirectory, sessionStoreLogger);
	SettingsStore settingsStore(localDataDirectory, settingsStoreLogger);

	// Themes
	ThemeSwitcher themeSwitcher(settingsStore, themesLogger);
	themeSwitcher.AddTheme(ThemeName::DARK, DARK_THEME);
	themeSwitcher.AddTheme(ThemeName::LIGHT, LIGHT_THEME);
	themeSwitcher.AddTheme(ThemeName::NEON, NEON_THEME);

	const ThemeName initialThemeName = settingsStore.LoadTheme().value_or(ThemeName::DARK);
	themeSwitcher.SetInitialTheme(initialThemeName);

	// Apis
	AuthApi authApi(tcpClient, sessionStore, authApiLogger);
	ConversationsApi conversationsApi(tcpClient, conversationsApiLogger);
	MessagesApi messagesApi(tcpClient, messagesApiLogger);
	PresencesApi presencesApi(tcpClient, presencesApiLogger);
	UsersApi usersApi(tcpClient, usersApiLogger);

	// Navigation
	Navigation navigation(layerStack, navigationLogger);

	Navigation::Screen chatScreen = {};
	chatScreen.layer = std::make_unique<ChatLayer>("Chat", gui, navigation, themeSwitcher, authApi, conversationsApi, messagesApi, presencesApi, usersApi, chatLogger);
	Navigation::Screen loginScreen = {};
	loginScreen.layer = std::make_unique<LoginLayer>("Login", gui, navigation, themeSwitcher, authApi, loginLogger);
	Navigation::Screen registerScreen = {};
	registerScreen.layer = std::make_unique<RegisterLayer>("Register", gui, navigation, themeSwitcher, authApi, registerLogger);
	Navigation::Screen splashScreen = {};
	splashScreen.layer = std::make_unique<SplashLayer>("Splash", gui, navigation, themeSwitcher, authApi, splashLogger);

	navigation.AddScreen(Navigation::ScreenName::CHAT, std::move(chatScreen));
	navigation.AddScreen(Navigation::ScreenName::LOGIN, std::move(loginScreen));
	navigation.AddScreen(Navigation::ScreenName::REGISTER, std::move(registerScreen));
	navigation.AddScreen(Navigation::ScreenName::SPLASH, std::move(splashScreen));

	navigation.SetInitialScreen(Navigation::ScreenName::SPLASH);

	while(!glfwWindowShouldClose(glfwWindow))
	{
		tcpClient.Update();

		glfwPollEvents();

		layerStack.Update();
		gui.Clear();

		// Clears screen
		glClearColor(250.0f / 255.0f, 119.0f / 255.0f, 110.0f / 255.0f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT);

		layerStack.Render();
		debugOverlay.Render();
		gui.Render();

		glfwSwapBuffers(glfwWindow);
	}

	tcpClient.Close();

	layerStack.Clear();
	gui.Destroy();

	glfwDestroyWindow(glfwWindow);
	glfwTerminate();

	return EXIT_SUCCESS;
}
