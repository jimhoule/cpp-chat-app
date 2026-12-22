#pragma once

#include "socket/Socket.h"
#include "socket/SocketEventName.h"

#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

/**
 * NOTES:
 * 	- Finds the route of an event and runs its middlewares and then its handler
 * 	- Knows nothing about connections so it can be tested without a socket
 */
class EventRouter
{
public:
	enum class AddResult
	{
		OK,
		DUPLICATE_ROUTE,
		EMPTY_HANDLER,
		EMPTY_MIDDLEWARE
	};

	enum class UseResult
	{
		OK,
		EMPTY_MIDDLEWARE,
		EXISTING_ROUTE
	};

	struct Context
	{
		int clientSocket = NO_SOCKET;
		std::string serializedPayload = "";
		// NOTE: Set by the authentication middleware, stays null on routes that do not require it
		const std::string* userId = nullptr;
	};

	using Handler = std::function<void(const Context&)>;
	using Middleware = std::function<void(Context&)>;

	[[nodiscard]] AddResult Add(SocketEventName socketEventName, const std::vector<Middleware>& middlewares, Handler Run);
	/**
	 * NOTES:
	 * 	- Returns false when the event has no route
	 * 	- What a middleware or a handler throws reaches the caller
	 */
	[[nodiscard]] bool Dispatch(SocketEventName socketEventName, Context& context) const;
	// NOTE: The middleware runs on every route so it must be added before the first one
	[[nodiscard]] UseResult Use(Middleware Run);

	[[nodiscard]] std::string ConvertAddResultToString(AddResult addResult) const;
	[[nodiscard]] std::string ConvertUseResultToString(UseResult useResult) const;

private:
	struct Route
	{
		std::vector<Middleware> middlewares = {};
		Handler Run = nullptr;
	};

	using RoutesMap = std::unordered_map<SocketEventName, Route>;

	std::vector<Middleware> m_globalMiddlewares = {};
	RoutesMap m_routesMap = {};

	// NOTE: A middleware is empty when it is nullptr or was never assigned and calling it would throw
	[[nodiscard]] bool HasEmptyMiddleware(const std::vector<Middleware>& middlewares) const;
};
