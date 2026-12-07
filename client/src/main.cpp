#include "auth/AuthApi.h"
#include "conversations/ConversationsApi.h"
#include "debug/DebugLogger.h"
#include "debug/DebugOverlay.h"
#include "deserializer/LoggedinSocketEventPayloadDeserializer.h"
#include "deserializer/RegisteredSocketEventPayloadDeserializer.h"
#include "layer/LayerStack.h"
#include "layer/ChatLayer.h"
#include "layer/LoginLayer.h"
#include "layer/RegisterLayer.h"
#include "layer/SplashLayer.h"
#include "log/Logger.h"
#include "messages/MessagesApi.h"
#include "navigation/Navigation.h"
#include "presences/PresencesApi.h"
#include "sessions/SessionStore.h"
#include "socket/TcpClient.h"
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
    const Gui::InitResult guiInitResult = gui.Init(glfwWindow);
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
    Logger messagesApiLogger("MESSAGES", "client/src/messages/MessagesApi");
    Logger presencesApiLogger("PRESENCES", "client/src/presences/PresencesApi");
    Logger usersApiLogger("USERS", "client/src/users/UsersApi");
    Logger navigationLogger("NAVIGATION", "client/src/navigation/Navigation");
    Logger sessionStoreLogger("SESSION", "client/src/sessions/SessionStore");
    Logger tcpClientLogger("CLIENT", "core/src/socket/TcpClient");
    DebugLogger chatLogger("CHAT", "client/src/layer/ChatLayer", debugOverlay);
    DebugLogger loginLogger("LOGIN", "client/src/layer/LoginLayer", debugOverlay);
    DebugLogger registerLogger("REGISTER", "client/src/layer/RegisterLayer", debugOverlay);
    DebugLogger splashLogger("SPLASH", "client/src/layer/SplashLayer", debugOverlay);

    // Tcp client
    constexpr std::chrono::seconds PING_INTERVAL = std::chrono::seconds(30);
    TcpClient tcpClient(PING_INTERVAL, tcpClientLogger);
    constexpr int SERVER_PORT = 5000;
    const bool isConnected = tcpClient.Connect(SERVER_PORT, "127.0.0.1");
    if (!isConnected)
    {
        return EXIT_FAILURE;
    }

    // Stores
    SessionStore sessionStore(sessionStoreLogger);

    // Apis
    AuthApi authApi(tcpClient, sessionStore, authApiLogger);
    ConversationsApi conversationsApi(tcpClient, conversationsApiLogger);
    MessagesApi messagesApi(tcpClient, messagesApiLogger);
    PresencesApi presencesApi(tcpClient, presencesApiLogger);
    UsersApi usersApi(tcpClient, usersApiLogger);

    // Navigation
    Navigation navigation(layerStack, navigationLogger);

    Navigation::Screen chatScreen = {};
    chatScreen.layer = std::make_unique<ChatLayer>("Chat", gui, navigation, authApi, conversationsApi, messagesApi, presencesApi, usersApi, chatLogger);
    Navigation::Screen loginScreen = {};
    loginScreen.layer = std::make_unique<LoginLayer>("Login", gui, navigation, authApi, loginLogger);
    Navigation::Screen registerScreen = {};
    registerScreen.layer = std::make_unique<RegisterLayer>("Register", gui, navigation, authApi, registerLogger);
    Navigation::Screen splashScreen = {};
    splashScreen.layer = std::make_unique<SplashLayer>("Splash", gui, navigation, authApi, splashLogger);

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
