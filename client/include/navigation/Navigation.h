#pragma once

#include "layer/Layer.h"

#include <functional>
#include <memory>
#include <unordered_map>

// Forward declarations
class LayerStack;
class Logger;

class Navigation
{
public:
	enum class ScreenName
	{
		CHAT,
		LOGIN,
		REGISTER,
		SPLASH
	};

	struct Screen
	{
		std::unique_ptr<Layer> layer = nullptr;
	};

	Navigation(LayerStack& layerStack, const Logger& logger);

	// NOTE: Layers keep a reference to it so it is never copied or moved
	Navigation(const Navigation&) = delete;
	Navigation& operator=(const Navigation&) = delete;
	Navigation(Navigation&&) = delete;
	Navigation& operator=(Navigation&&) = delete;

	void AddScreen(ScreenName name, Screen screen);
	void GoBack();
	void GoToChatScreen();
	void GoToLoginScreen();
	void GoToRegisterScreen();
	void SetInitialScreen(ScreenName name);

private:
	LayerStack& m_layerStack;

	std::unordered_map<ScreenName, Screen> m_screensMap = {};

	// NOTE: Not used yet, kept so every class takes its logger the same way (drop [[maybe_unused]] once it logs)
	[[maybe_unused]] const Logger& m_logger;

	void Clear();
};
