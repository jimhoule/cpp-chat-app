#pragma once

#include "deserializers/UsersSearchedSocketEventPayloadDeserializer.h"
#include "observer/IObservable.h"
#include "observer/Subject.h"
#include "serializers/SearchUsersSocketEventSerializer.h"
#include "socket/TcpClient.h"
#include "users/UsersSearchedEvent.h"


// Forward declarations
class Logger;

class UsersApi
{
public:
	struct SearchUsersParams
	{
		std::string search;
	};

	UsersApi(TcpClient& tcpClient, const Logger& logger);
	~UsersApi();

	// NOTE: Not copyable because the tcp client keeps a pointer to it
	UsersApi(const UsersApi&) = delete;
	UsersApi& operator=(const UsersApi&) = delete;

	// NOTE: Exposes observable view only so callers cannot notify
	[[nodiscard]] IObservable<UsersSearchedEvent>& GetUsersSearchedSubject();

	void Search(SearchUsersParams searchUsersParams);

private:
	TcpClient& m_tcpClient;

	Subject<UsersSearchedEvent> m_usersSearchedSubject = {};

	SearchUsersSocketEventSerializer m_searchUsersSocketEventSerializer = {};
	UsersSearchedSocketEventPayloadDeserializer m_usersSearchedSocketEventPayloadDeserializer = {};

	// NOTE: Not used yet, kept so every class takes its logger the same way (drop [[maybe_unused]] once it logs)
	[[maybe_unused]] const Logger& m_logger;

	void HandleUsersSearched(const TcpClient::EventContext& context);
};
