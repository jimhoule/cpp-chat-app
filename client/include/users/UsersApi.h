#pragma once

#include "deserializer/UsersSearchedSocketEventPayloadDeserializer.h"
#include "observer/IObservable.h"
#include "observer/Subject.h"
#include "serializer/SearchUsersSocketEventSerializer.h"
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

    UsersApi(TcpClient& tcpClient, Logger& logger);
    ~UsersApi();

    // NOTE: Exposes observable view only so callers cannot notify
    [[nodiscard]] IObservable<UsersSearchedEvent>& GetUsersSearchedSubject();

    void Search(const SearchUsersParams& searchUsersParams);
    
private:
    TcpClient& m_tcpClient;

    Subject<UsersSearchedEvent> m_usersSearchedSubject = {};

    SearchUsersSocketEventSerializer m_searchUsersSocketEventSerializer = {};
    UsersSearchedSocketEventPayloadDeserializer m_usersSearchedSocketEventPayloadDeserializer = {};

    Logger& m_logger;

    void HandleUsersSearched(const TcpClient::EventContext& context);
};
