#pragma once

#include <cstdint>
#include <optional>
#include <unordered_map>
#include <utility>

/**
 * NOTES:
 * 	- Remembers what each request was for until the server says if it worked or failed
 * 	- TRequest is what the caller needs back (a conversation id, the text of a message, etc)
 * 	- Every function stays in the header because a template class cannot have a .cpp file
 */
template<typename TRequest>
class PendingRequests
{
public:
	// NOTE: Called right after TcpClient::Send() with the id it returned
	void Add(std::uint64_t requestId, TRequest request)
	{
		m_requestsMap[requestId] = std::move(request);
	}

	// NOTE: The request worked so there is nothing left to remember (ignored if the id is not there)
	void Remove(std::uint64_t requestId)
	{
		m_requestsMap.erase(requestId);
	}

	// NOTE: The request failed so it is given back and removed (nullopt if the id is not there)
	[[nodiscard]] std::optional<TRequest> Take(std::uint64_t requestId)
	{
		const RequestsMapIterator requestsMapIterator = m_requestsMap.find(requestId);
		if (requestsMapIterator == m_requestsMap.end())
		{
			return std::nullopt;
		}

		std::optional<TRequest> request = std::move(requestsMapIterator->second);
		m_requestsMap.erase(requestsMapIterator);

		return request;
	}

private:
	using RequestsMap = std::unordered_map<std::uint64_t, TRequest>;
	using RequestsMapIterator = typename RequestsMap::iterator;

	RequestsMap m_requestsMap = {};
};
