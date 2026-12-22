#include "socket/EventRouter.h"

#include <utility>

// **********
// * PUBLIC *
// **********
EventRouter::AddResult EventRouter::Add(SocketEventName socketEventName, const std::vector<Middleware>& middlewares, Handler Run)
{
	if (!Run)
	{
		return AddResult::EMPTY_HANDLER;
	}

	if (HasEmptyMiddleware(middlewares))
	{
		return AddResult::EMPTY_MIDDLEWARE;
	}

	const RoutesMap::const_iterator routesMapIterator = m_routesMap.find(socketEventName);
	if (routesMapIterator != m_routesMap.end())
	{
		return AddResult::DUPLICATE_ROUTE;
	}

	Route route = {};
	// NOTE: Global middlewares are put first so they run before the ones registered on the route
	route.middlewares = m_globalMiddlewares;
	route.middlewares.insert(route.middlewares.end(), middlewares.begin(), middlewares.end());
	route.Run = std::move(Run);

	m_routesMap.insert(std::pair<SocketEventName, Route>(socketEventName, std::move(route)));

	return AddResult::OK;
}

bool EventRouter::Dispatch(SocketEventName socketEventName, Context& context) const
{
	const RoutesMap::const_iterator routesMapIterator = m_routesMap.find(socketEventName);
	if (routesMapIterator == m_routesMap.end())
	{
		return false;
	}

	const Route& route = routesMapIterator->second;

	// NOTE: A middleware stops the route by throwing which exits this loop before the handler runs
	for (const Middleware& Run : route.middlewares)
	{
		Run(context);
	}

	route.Run(context);

	return true;
}

EventRouter::UseResult EventRouter::Use(Middleware Run)
{
	if (!Run)
	{
		return UseResult::EMPTY_MIDDLEWARE;
	}

	if (!m_routesMap.empty())
	{
		return UseResult::EXISTING_ROUTE;
	}

	m_globalMiddlewares.push_back(std::move(Run));

	return UseResult::OK;
}

std::string EventRouter::ConvertAddResultToString(AddResult addResult) const
{
	switch (addResult)
	{
		case AddResult::OK:
			return "OK";

		case AddResult::DUPLICATE_ROUTE:
			return "DUPLICATE ROUTE";

		case AddResult::EMPTY_HANDLER:
			return "EMPTY HANDLER";

		case AddResult::EMPTY_MIDDLEWARE:
			return "EMPTY MIDDLEWARE";

		default:
			return "Unknown add result";
	}
}

std::string EventRouter::ConvertUseResultToString(UseResult useResult) const
{
	switch (useResult)
	{
		case UseResult::OK:
			return "OK";

		case UseResult::EMPTY_MIDDLEWARE:
			return "EMPTY MIDDLEWARE";

		case UseResult::EXISTING_ROUTE:
			return "EXISTING ROUTE";

		default:
			return "Unknown use result";
	}
}

// ***********
// * PRIVATE *
// ***********
bool EventRouter::HasEmptyMiddleware(const std::vector<Middleware>& middlewares) const
{
	for (const Middleware& Run : middlewares)
	{
		if (!Run)
		{
			return true;
		}
	}

	return false;
}
