# C++ Chat App

Chat client and server built using C++.

## Stack

- C++17
- CMake
- Docker

## Project layout

| Directory | Contents |
|---|---|
| `core/` | The chat platform's shared toolkit, used by the client, the server and any other app speaking this protocol — socket layer, JSON wrapper, event types with their serializers and deserializers, models, views, utils (strings, `Debouncer`), logging, observer, layer stack |
| `server/` | TCP server, modules, handlers, services, repositories, middlewares |
| `client/` | GLFW/ImGui desktop app — layers, navigation, APIs, local stores |
| `gui/` | ImGui wrapper (`Gui`) and GUI helpers (`ScrollAnchor`) used by the client layers |
| `vendor/` | Submodules (GLFW, GLAD, ImGui, glm, nlohmann_json, libsodium, stduuid, stb, epoll-shim) |
| `test/` | CTest suite (currently a placeholder) |
| `telemetry/` | Planned, not created yet: `protocol/`, `server/` (internal server between the chat servers and the dashboard: admin auth, metrics, load tests) and `dashboard/` (standalone Unreal Slate telemetry dashboard, see "Planned: telemetry dashboard") |
| `loadgen/` | Planned, not created yet: headless fake chat users, controlled from the dashboard |

**Folder names.** A folder name is one lowercase word. A folder that holds many classes of one kind is plural: `layers`, `models`, `views`, `serializers`, `deserializers`, the server's `repositories` and `providers`. A folder named after a feature, a tool or an area stays singular: `auth`, `navigation`, `log`, `json`, `socket`, `filesystem`, and core's `layer` (`Layer` and `LayerStack`). Inside a feature folder, class names start with the feature (`sessions/SessionStore`, `messages/MessagesApi`). A technical folder names its classes after what they are (`log/Logger`, `filesystem/LocalDataDirectory`).

When the dashboard project starts, the project is renamed **Chatwell** (the name describes the chat; telemetry and the dashboard are tooling around it), and the repo is grouped by system with one-word folders: `server/` and `client/` move to `chat/server/` and `chat/client/`, and the chat-specific parts of `core/` move to `chat/protocol/`. The telemetry side gets `telemetry/protocol/`, `telemetry/server/` and `telemetry/dashboard/` (see "Splitting `core` first").

## Build and run

```bash
make build_debug                              # cmake -S . -B build -D CMAKE_BUILD_TYPE=Debug
make start_server
make start_client_local                       # single client, session in tmp/
make start_client_local CLIENT_NAME=client1   # named client, session in tmp/client1/
make start_all_local                          # tmux: server + two clients, separate sessions
```

Build types are constrained to `Debug` and `Release` in the top-level `CMakeLists.txt`; anything else is a configure error. The build type is baked into the client binary and decides where it stores data, so Debug and Release never share a session.

Source files are collected with `file(GLOB ...)`, which CMake evaluates only when it configures. After adding a `.cpp` file, re-run `make build_debug` (or `cmake ..` in `build/`) before building, otherwise the link fails with "Undefined symbols".

## Socket protocol

Both sides speak one JSON shape over a raw TCP socket:

```json
{ "name": "LOGGEDIN", "payload": { "sessionId": "...", "user": { ... } } }
```

TCP is a byte stream, not a message stream: one `read()` can return half an event or several glued together. Every event is therefore sent as a **length-prefixed frame**, `[4-byte payload length, network byte order][payload]`, built and parsed by `core/socket/Framer`. Each socket has its own `Framer` (in each `Connection` on the server, in the single `m_connection` on the client) that buffers bytes across reads and hands back only complete payloads. A length above 10 MB means the stream is out of sync and the connection is closed.

`SocketEventName` travels as a **string**, not an enum position, so inserting a value in the middle can't silently change the meaning of the ones after it. Every event has a typed payload struct in `core/include/socket/`, with a serializer and/or a deserializer in the neighbouring directories — each side only builds the direction it uses, so the pairs are deliberately asymmetric.

Events are named as command/result pairs: `LOGIN`/`LOGGEDIN`, `REGISTER`/`REGISTERED`, `AUTHENTICATE`/`AUTHENTICATED`, `LOGOUT`/`LOGGEDOUT`, `OPEN_CONVERSATION`/`CONVERSATION_OPENED`, `CLOSE_CONVERSATION`/`CONVERSATION_CLOSED`, `FIND_ALL_OPEN_CONVERSATIONS_BY_USER_ID`/`ALL_OPEN_CONVERSATIONS_FOUND_BY_USER_ID`, `FIND_MESSAGES_PAGE_BY_CONVERSATION_ID`/`MESSAGES_PAGE_FOUND_BY_CONVERSATION_ID`, `FIND_ALL_OPEN_MESSAGES_READ_STATES_BY_USER_ID`/`ALL_OPEN_MESSAGES_READ_STATES_FOUND_BY_USER_ID`, `FIND_MESSAGES_READ_STATE_BY_CONVERSATION_ID`/`MESSAGES_READ_STATE_FOUND_BY_CONVERSATION_ID`, `MARK_MESSAGES_READ`/`MESSAGES_MARKED_READ`, `SEARCH_USERS`/`USERS_SEARCHED`. `MESSAGES_MARKED_READ` goes to every socket of the user, not only the one that asked, so their other devices update their badges. Broadcasts are their own names: `USER_ONLINE`, `USER_OFFLINE`, `MESSAGE_CREATED`.

Failures come back as a single `ERROR` event carrying a `SocketErrorCode` and the `failedEventName` of the request that failed, so the client can tell which request it answers.

## Server

Composition happens in `server/src/main.cpp`. Each **module** owns its loggers, service and handler, and registers its routes on the `TcpServer`:

```
TcpServer  →  route (middlewares + handler)  →  Service  →  Repository
```

- **Handlers** receive an `EventContext` (client socket, `serializedPayload`, and `userId` once authenticated), deserialize the payload, call a service, serialize the result, send it. They never contain domain rules.
- **Services** own the domain rules and take `Dto` structs as input, returning a `ServiceResult<Code, Data>` — a result code plus an optional payload. They never throw for expected failures.
- **Views** are what services return: `Dto` in, `View` out. Repositories return models (`User`, `Conversation`, `Message`), every public service method returns views (`UserView`, `ConversationView`, `MessageView`), so handlers and serializers never see a password. Each view has its JSON conversion in `core/json` (`UserJson`, `ConversationJson`, `MessageJson`), shared by every serializer and deserializer that carries it.
- **Repositories** are behind interfaces (`ISessionsRepository`, `IUsersRepository`, …) with in-memory implementations today, so storage can be swapped without touching services.
- **Notifiers** react to a server-internal event, not a client request, and push to clients. `PresencesNotifier` is the first: `PresencesModule` binds its `HandleUserBound` / `HandleUserUnbound` to the presence hooks. Each one first records the change through `PresencesService` (`MarkOnline` / `MarkOffline`), returns if `hasChanged` is false, then sends `USER_ONLINE` (to everyone but the bound socket, with the `UserView` fetched through `UsersService`) or `USER_OFFLINE`. Presence is connection-based: online on a user's first bound socket, offline on their last, so several devices and closing the app are handled. `AuthHandler` only binds and unbinds. A notifier never throws, because it runs inside another request or from `CloseClientSocket`; it logs an Error and returns. Verified in the app (2026-12-04): with the same user on two clients, closing one keeps them online for others and closing the last one sends `USER_OFFLINE`; re-authenticating causes no offline/online flicker.
- **Middlewares** run before a handler and stop the route by throwing. `RequireAuthentication` rejects unauthenticated sockets and sets `context.userId`.
- **Handler binding.** Handlers are bound as an object and a method, the way the client's `Observer` binds `(*this, &ChatLayer::HandleX)`. A module registers `tcpServer.On(SocketEventName::SEARCH_USERS, { RequireAuthentication(tcpServer) }, m_usersHandler, &UsersHandler::HandleSearchUsers)`.
  - **How:** two `On` templates (with and without middlewares) wrap the object and method into an `EventHandler` and pass it to the private `AddRoute`. Routing, middlewares and dispatch didn't change. There is no public `std::function` overload, so every route is a named method.
  - **Why:** handlers are plain public `Handle*` methods. Stack traces name them, tests can call them directly, and the naming matches the client.
  - **Safety:** `AddRoute` refuses a second route for the same event (Error log, the first one stays) and rejects a null method.
  - **No owner and no `Off` on the server:** it stores one route per event name and never removes one. Routes live as long as the process, and at shutdown the modules are destroyed after the event loop has stopped.
- **`HandleErrors`** is the single error sink: it catches `ExpectedException` (client at fault), `JsonException` (malformed payload) and anything else (server at fault), logs at the right level, and replies with an `ERROR` event.

**Naming.** Every Find and Count method in a repository or service ends in `By<Key>`, where `Key` is the name of its main parameter. Other parameters stay out of the name: `MessagesService::FindPageByConversationId` takes `{ conversationId, userId, cursor }`. A module calls its own entity's id `id`, so it writes `ById` (`ConversationsService::FindById`, `FindLastReadMessagePositionById(id, userId)`). It calls another module's entity `<entity>Id` and writes `By<Entity>Id` (`MessagesService::FindReadStateByConversationId`). Other verbs take no `By` (`AdvanceLastReadMessagePosition`, `IsConversationUser`, `UpdateIsOpen`, `MarkRead`). Each `Dto` is named after its method and ends in `Dto`.

Parameters follow the same idea. The id of the entity a method acts on is `id`, whatever else is passed with it. Here the entity is the module's own entity, or the one named by the Dto, socket payload or client `Params`: `CloseConversationDto { id, userId }`, `IsConversationUser(id, userId)`, sessions' `Delete { id }`, `CloseConversationSocketEventPayload { id }`, `UserOfflineSocketEventPayload { id }`. The name and the class already say which entity it is. There are three exceptions:
- `By<Key>` names the field (`FindMessagesPageByConversationIdSocketEventPayload { conversationId, cursor }`).
- Another entity's id stays `<entity>Id` (`conversationId` in `MessagesService` and `CreateMessageSocketEventPayload`). This includes payloads whose event doesn't name the entity, such as `sessionId` in `AUTHENTICATE`, `LOGGEDIN`, `LOGOUT` and `REGISTERED`.
- An id with another role keeps a descriptive name, even for the entity the method acts on. Examples are `beforeMessageId` in `FindByConversationIdBefore`, and `messageId` in `MarkMessagesRead`, which means "read up to this message".

JSON keys follow the field names.

Client Api classes drop `By` everywhere: methods (`FindAllOpen()`, `FindPage(...)`), `Params` (`FindMessagesPageParams`), events (`MessagesPageFoundEvent`) and subjects. Their `Params` follow the same `id` rule (`CloseConversationParams { id }`).

Services never call their own public methods — shared logic goes into a private helper instead. `SessionsService::IsExpired` and `GenerateExpirationTime` are examples. Calling *another* service's public methods is fine, and returns views.

### Connections

`TcpServer` keeps two indexes that must agree:

- `m_connectionsMap` — socket → `Connection` (which holds an optional user id, the socket's `Framer` and its write buffer)
- `m_userClientSocketsMap` — user id → sockets, for fan-out to someone on several devices

`BindConnectionUser` and `UnbindConnectionUser` are the only things allowed to touch them, and `BindConnectionUser` unbinds first. That makes rebinding safe, which matters because one TCP connection can be bound to several users over its life — the client keeps a single connection for the whole app run, so logging out and back in as someone else reuses the same socket.

`UnbindConnectionUser` is idempotent, so the logout handler, `CloseClientSocket` and `BindConnectionUser` can all call it without checking first.

**Presence hooks.** `OnUserBound(owner, &X::HandleUserBound)` and `OnUserUnbound(owner, &X::HandleUserUnbound)` add a listener, never replace one, so any module can listen (presence now, server metrics later). Each event has its own context struct, `UserBoundContext` / `UserUnboundContext`, holding the user id, so one can gain fields without touching the other. Bound also carries the `clientSocket` that was bound, so a listener can skip it; unbound doesn't need it, because the socket is already unbound when its listeners run.
- **Bound** fires only for a user's **first** socket. A second device fires nothing, and re-authenticating as the same user on the same socket returns early, so there's no offline → online flicker.
- **Unbound** fires only when a user's **last** socket is unbound. The listeners run after both indexes are updated, so a listener sees the user gone from `m_userClientSocketsMap`, and a `SendAll` from it skips the closing socket.
- The hooks fire on bind / unbind, not on TCP connect: a raw connection exists before login and has no user.
- Listeners must not throw: unbind also runs from `CloseClientSocket`, outside any route.

A connection stores only the user's id, not a `UserView`. Every handler only needs the id, and a copy of the user taken at login would go stale on a rename. Code that needs the full user fetches it through `UsersService`. `GetConnectionUserId` returns `nullptr` for a socket that isn't authenticated.

## Client

`client/src/main.cpp` is wiring only — loggers, socket, GUI, stores, themes, APIs, navigation, screens — then the render loop. It performs no actions.

- **Layers** are screens (`SplashLayer`, `LoginLayer`, `RegisterLayer`, `ChatLayer`) with an `OnAttach` / `OnUpdate` / `OnRender` / `OnDetach` lifecycle, held in a `LayerStack`.
- **Navigation** owns the layers for the app's lifetime and pushes them onto the stack.
- **APIs** (`AuthApi`, `ConversationsApi`, `MessagesApi`, `PresencesApi`, `UsersApi`) mirror the server modules and are transport: they serialize and send, register socket handlers, and notify a `Subject<TEvent>` so layers can subscribe without knowing about sockets.
- **`TcpClient`** allows several handlers per event name. Each handler is registered as an owner and a method, `On(name, this, &UsersApi::HandleUsersSearched)`, and each Api's handlers are private `Handle*` methods. The owner is a pointer because it is also the key: `Off(name, this)` removes only that owner's handler. The private `AddHandler` rejects a null method and logs an Error when the same owner registers the same event twice. `TcpClient` takes a `Logger`. Handlers receive a `TcpClient::EventContext`, the same shape as the server's (only `serializedPayload` today), so new per-event data can be added without changing every handler's signature.
- **Stores** are local persistence: `SessionStore` and `SettingsStore`.
- **`SettingsStore`** (`client/settings/`) has SessionStore's shape (`const LocalDataDirectory&` and a logger, a JSON file called `settings`), but one file holds every setting. Each setting gets its own typed pair, `SaveTheme(ThemeName)` and `LoadTheme()` returning `std::optional<ThemeName>`, so callers never handle raw keys. Two private helpers do the shared work: `ReadFile` returns the parsed file, or an empty `Json` when it is missing or corrupt (corrupt logs a warning), and `WriteFile` writes it back. A save reads the file, sets only its own key and writes the whole file, so saving the theme keeps the other settings. A load catches a missing key without a warning, since a file that holds other settings but no theme is normal. The file gets default permissions, because nothing in it is secret.
- **`ThemeSwitcher`** (`client/themes/`) has Navigation's shape: `AddTheme(ThemeName, const Theme&)`, `SetTheme`, `GetCurrentTheme`, copy and move deleted. It owns nothing: the map holds pointers to the `constexpr` themes, which live for the whole program, so a switch only moves a pointer. `GetCurrentTheme` returns a reference, because a pointer return means "may be absent" in this codebase and every layer would null-check it each frame. `SetTheme` saves the choice through `SettingsStore`. `SetInitialTheme` doesn't, because at startup the value was just read from the file (or is the default); this mirrors `Navigation::SetInitialScreen`. `main.cpp` registers the three themes, then calls `SetInitialTheme(settingsStore.LoadTheme().value_or(ThemeName::DARK))` before any layer exists, so `GetCurrentTheme` never sees a null pointer. A theme that was never added throws from `at()` and stops the app. It takes no `Gui&`: `Gui` never learns what a theme is, and layers pass theme colors to it as props.
- **`LocalDataDirectory`** (`client/filesystem/`) is the folder every store writes its file into. `main.cpp` creates one before the stores, and each store takes it as a `const&`. Its constructor works out the path once. `LOCAL_DATA_DIRECTORY` comes first, then the OS app data directory, then the working directory with a warning. `EnsureExists()` creates the folder before a store saves: it doesn't exist on a first run. It logs and returns `false` if that fails. `GetFilePath(name)` returns the path of one store's file. It is a class rather than a free function because creating the folder belongs to it too, so the stores don't each repeat it. It handles only files that aren't secret: once the session id moves to the OS credential store, `SessionStore` stops using it. The folder is called `filesystem/` because `storage` would be confused with remote file storage. It stays in the client: Unreal has its own file paths and config for the dashboard.
- **`MessageHistories`** (`client/messages/`) holds the loaded messages, next cursor and loading flag of each conversation, keyed by conversation id. It has no GUI or network dependency: `ChatLayer` decides when to fetch and calls `Has` / `Add` / `AppendLiveMessage` / `StartLoading` / `MergePage` / `Remove` / `Find`, so the history rules live in one place.
- **`MessagesReadStates`** (`client/messages/`) holds the read state of each open conversation, keyed by conversation id, with the same shape and no GUI or network dependency. `SetAll` (login) and `Set` (one conversation) store what the server sends. `ApplyLiveMessage(message, isUnread)` applies a `MESSAGE_CREATED` message: it raises `latestMessagePosition` and adds 1 to the count only if `ChatLayer` says the message is unread. It stores no message, which is why it isn't called `AppendLiveMessage` like the `MessageHistories` method. `Find` returns `nullptr` when there's no read state yet. `Remove` and `Clear` are called on close and logout.
- **`Presences`** (`client/presences/`) holds the presence of each user in the open conversations, keyed by user id (`ChatLayer` holds it as `m_otherUsersPresences`: everyone except the current user, whose own status lives in `AuthApi`; the class stays generic, the rule is in the member name), with the same shape as `MessagesReadStates`. `SetAll` takes the open-conversations list (`ALL_OPEN_PRESENCES_FOUND_BY_USER_ID`, requested by `ChatLayer` right after conversations load) and drops every other entry. `Set(presences)` takes one conversation's list (`ALL_PRESENCES_FOUND_BY_CONVERSATION_ID`, requested when a conversation is opened or reopened) and keeps the other entries. `Set(presence)` applies `USER_ONLINE` / `USER_OFFLINE`, which `PresencesApi` publishes as `UserOnlineEvent` / `UserOfflineEvent`. The two `Set` overloads do the same thing for one or many and `SetAll` has its own name because it drops entries, the same split as `TcpServer::SendTo` and `SendAll`. `Find(userId)` returns `nullptr` when there's no presence yet, and `Clear` runs on logout. Every update is one map write keyed by user id, so the client never loops over conversations.
- **`MessagesFirstUnreadMatcher`** (`client/messages/`) finds where the "new messages" divider goes: the first message after the read position captured when the conversation was selected, not sent by the user. It's called per message inside `ChatLayer`'s draw loop (`Match`, then `EndFrame`), so the messages aren't walked twice. See "On the client" under Read state.
- **`ScrollAnchor`** (`gui/`) keeps a scrolling list on the same item when older items are prepended. The layer owns one per list and calls it during the draw: `ConsumeCorrectedScrollY` before the container, `MeasureItem` for each item, `EndFrame` at the end, and `Start` before merging an older page. `IsSettled` tells the load trigger when the scroll position can be trusted, and `HasAnchor` tells the auto-scroll to stay out of the way. ChatLayer keeps the loading decisions. `ScrollAnchor` only knows about ImGui frame timing.

**UI sizes derived from another value are always multiplied.** When a layer makes a size or position smaller or bigger than another value, it writes `value * 0.75f`, never `value / 1.33f`. The factor then reads directly as the percentage (75% of the value), and every derived size in a layer reads the same way. Example: the unread badge is `conversationContainerAvailableSpace.y * 0.75f`, not `/ 1.33f`.

Layers follow one shape: call an API method, subscribe to the matching subject, navigate when it fires. Subjects live only on the Api classes and fire on server events. State classes such as `MessageHistories` have none, so a follow-up to a server event (for example marking messages read once the first history page is merged) runs in the layer's handler for that event, right after it updates the state.

**Chat state lives in `ChatLayer`, not in a shared client state object** (decided 2026-11-25). `ChatLayer` owns the conversations list, the selection, `MessageHistories` and `MessagesReadStates`, and `AuthApi` holds the current user. `ChatLayer` is the only code that reads this state. Extracting it now would mean designing a shared object without knowing what a second reader needs, such as observers or read-only access. That will be decided when a second reader actually arrives. The expected one is local OS notifications, which need the sender's name and so need the conversations list outside `ChatLayer`. The rules already live in their own classes, so moving them later is mostly moving members. The cost is accepted: `ChatLayer.cpp` stays large. If a shared object is introduced, it won't be called a "store", because that word means disk persistence in this codebase (`SessionStore`).

## Auth and sessions

### Flow

```
first run            SplashLayer → no stored session → LoginLayer
login / register     server creates a session → client saves the id → ChatLayer
later runs           SplashLayer → AUTHENTICATE with the stored id → AUTHENTICATED → ChatLayer
stale session        SplashLayer → AUTHENTICATE → ERROR → AuthApi clears the id → LoginLayer
logout               LOGOUT → server deletes the session and unbinds → LOGGEDOUT → LoginLayer
shutdown             connection drops, session record survives
```

A session lasts 7 days and is refreshed on every successful `AUTHENTICATE`, so an active user is never logged out. Sessions are in-memory on the server, so every server restart makes stored ids stale; during development that is the normal path, not an edge case.

### Where the session id lives

The server stores the session **record** (id, userId, createdAt, expiredAt). The client stores only the **id**, because a fresh TCP connection carries no identity — the server can't know who is connecting until the client presents something. Same split as a browser cookie.

On disk, as JSON, one file per build type:

```
~/Library/Application Support/Chat/Debug/session     macOS
~/.config/Chat/Debug/session                         Linux
%APPDATA%\Chat\Debug\session                         Windows
```

`LocalDataDirectory` works out this folder. `LOCAL_DATA_DIRECTORY` overrides it, which is what lets `make start_all_local` run two clients as two different users on one machine.

The file is written with mode `0600` — the default would let every account on the machine read a credential that is enough to authenticate as the user. The permissions are set on the empty file before the session id is written, so the id is never in a file others can read; if they can't be set, the file is removed and the user logs in again next launch, and a failed write is detected. The OS credential store (Keychain, Credential Manager, libsecret) is the stronger option desktop apps usually use; it's parked. `SessionStore` uses `std::filesystem` (C++17), which every hosted platform provides; Unreal has its own file layer, so code meant to run inside the dashboard avoids it.

## Read state (mark-as-read, unread counts)

Status: the server side is built: storage, message positions, the repository counting, `MarkRead`, the read states at login, the read state of one conversation, and their routes. On the client, `MessagesApi` sends the login request, the one-conversation request and `MarkRead`, and `ChatLayer` keeps every read state in `MessagesReadStates` (login, marks, opens, reopens, live messages, close and logout). It also sends the mark-read requests (below). The sidebar badges and the divider are built. See `NEXT_STEPS.txt`.

### The four values

| Value | Where | Meaning |
|---|---|---|
| `Message.id` | every message | A UUID that identifies the message. Used for history cursors, dedup and lookups, and it's what the client sends when marking as read. |
| `Message.position` | every message | The message's send order: 1 for the first message stored on the server, then 2, 3, ... It's global across all conversations and assigned by the repository in `Create` (a counter in memory, a `seq` column in Postgres). It's only compared, never interpreted. |
| `lastReadMessagePosition` | `ConversationUser`, one per user per conversation | The position of the last message this user has read here. `0` means they have read nothing yet. |
| `latestMessagePosition` | read state sent to the client | The position of the newest message in the conversation, whoever sent it. `0` means the conversation has no messages. |

`0` is never a real position, because positions start at 1. That's why it can safely mean "nothing read" and "no messages".

**Unread** = messages in the conversation with a position **greater than** `lastReadMessagePosition`, not sent by the user themselves.

**Why messages have no `readAt`.** Read state is one bookmark per user per conversation (`lastReadMessagePosition` on `ConversationUser`), never a field on each message. Everything at or below the bookmark is read for that user. The unread count, the divider and `MarkRead` all work from it, the same way as Slack's `last_read`. A `readAt` on `Message` doesn't work:
  - **Several readers:** in a group conversation, some participants have read a message and others haven't, so one field can't hold it. It would take a read record per user per message.
  - **Writes:** opening a conversation with 50 unread messages would cost 50 writes instead of one bookmark move.

**Read receipts** ("Seen" under a message, like WhatsApp or iMessage) don't need a per-message field either. A message is seen by Bob if its position is at or below Bob's bookmark. A "Seen at 3:42" time would be one `lastReadAt` next to the bookmark on `ConversationUser`, not a timestamp on every message. Read receipts are a product decision for later. Slack doesn't show them, so the Slack-style feature doesn't need them. Until then, read positions stay off `ConversationUserView`, because that view goes to every participant and sending positions in it would amount to read receipts.

### Worked example

Two conversations share the server. Alice and Bob talk in conversation A. Something else happens in conversation B.

| position | conversation | sender |
|---|---|---|
| 1 | A | Alice |
| 2 | B | ... |
| 3 | A | Bob |
| 4 | A | Bob |
| 5 | B | ... |
| 6 | A | Alice |
| 7 | A | Bob |

Alice's `lastReadMessagePosition` in A is `3`, so she has read up to Bob's message 3.

- Messages in A after 3: 4 (Bob), 6 (Alice), 7 (Bob).
- 6 is Alice's own, so it doesn't count.
- **Alice's unread count in A = 2** (messages 4 and 7). **`latestMessagePosition` = 7**.

### Marking as read: `MarkRead`, step by step

The client sends `MARK_MESSAGES_READ` with the **id** of the newest message it is **displaying**. That isn't necessarily the newest one on the server: a message that arrived but isn't on screen yet must stay unread.

It's sent whenever new messages become visible in the selected conversation:

- **When a conversation is opened for the first time**, once its first history page is merged (`ChatLayer::HandleMessagesPageFound`, right after `MergePage`)
- **When the user switches back to a conversation that's already loaded** (`SelectConversation`)
- **When a new message arrives in the conversation being viewed** (`MESSAGE_CREATED`), unless the user sent it (own messages are never counted)

All three go through two private `ChatLayer` helpers. `IsConversationDisplayed(conversationId)` is true when the conversation is selected and its history is loaded. `MarkMessagesRead(conversationId)` sends the id of the last message in the history, which is the newest one shown, because the history is kept oldest first. It sends nothing when the history is empty. Older pages don't trigger a mark (they go above what's already shown), and neither does a page that arrives after the user switched to another conversation.

Window focus isn't checked yet, so a message drawn while the app is in the background counts as read. Scroll position isn't checked either: opening a conversation scrolls to the bottom, so its newest messages count as seen.

Say Alice's screen shows up to message 6, and she sends message 6's id.

1. **`FindById(id of 6)`** → message 6, with its position `6`. The service then checks that the message belongs to A. If no message has that id, or it's in another conversation, the answer is `UNKNOWN_MESSAGE`. The conversation check matters: without it, a message from another conversation with a higher position would move A's read position past messages Alice never saw.
2. **`AdvanceLastReadMessagePosition(A, Alice, 6)`** → the stored value is `3`, and 6 > 3, so it becomes `6`. It returns what's stored now: `6`. If Alice isn't in A, the answer is `NOT_CONVERSATION_USER`.
3. **`CountByConversationIdAfter(A, afterPosition = 6, excluded = Alice)`** → messages in A after 6: only 7 (Bob). **count = 1, `latestMessagePosition` = 7.**
4. The server sends `MESSAGES_MARKED_READ` with `{ conversationId: A, lastReadMessagePosition: 6, latestMessagePosition: 7, unreadCount: 1 }` to **all** of Alice's sockets, so her other devices update too.

Note that the count is **1, not 0**. Message 7 reached the server but wasn't on Alice's screen, so it's still unread. That's why the client never sets the count to 0 itself and always takes the state the server sends.

**What happens to message 7 next.** It only stays unread for a moment:

1. `MESSAGE_CREATED` for message 7 reaches Alice's client, a moment after the reply above or even before it.
2. The client shows it, because Alice is looking at conversation A. It does **not** add 1 to the badge, because live messages in the selected, loaded conversation are excluded.
3. Showing it is the third trigger (a new message arrives in the conversation being viewed), so the client sends `MARK_MESSAGES_READ` with message 7's id.
4. The server runs the same steps: `FindById` → message 7 (position `7`), `AdvanceLastReadMessagePosition` moves 6 → `7`, and `CountByConversationIdAfter(7)` finds nothing. It replies `{ A, lastReadMessagePosition: 7, latestMessagePosition: 7, unreadCount: 0 }`, and the badge goes to 0.

So the count goes 1 → 0 within moments, and it only ever counts what Alice really hasn't seen. **A message counts as read once it has been displayed, never just because it reached the server.**

**A late or duplicate mark.** If a request to mark message 4 arrives after that (an old request, or another device), step 2 sees 4 is not greater than 6 and changes nothing. It still returns `6`, steps 3 and 4 run the same way, and the answer is `OK`. The request can be repeated safely, and the position never moves back.

### Why the compare happens inside the write

If the service read the position, compared it, then wrote it, two requests running at the same time could do this:

1. Request X (mark 7) reads `3`.
2. Request Y (mark 5) reads `3`.
3. X writes `7`.
4. Y writes `5`. **The position has moved backwards.**

`AdvanceLastReadMessagePosition` does "write only if greater" as **one** storage operation: one `UPDATE ... WHERE last_read_message_position < $new` in Postgres, and one method under one lock in memory. Nothing can run between the check and the write. This is why the position is stored, rather than the message id: an id would need its order looked up in another table first, and that brings back the read, compare, write race.

### How `CountByConversationIdAfter` walks the messages (in memory)

`m_messages` holds every conversation's messages in position order. `CountByConversationIdAfter(A, afterPosition = 3, excluded = Alice)` walks it **backwards, newest first**, so it can stop early:

| message seen | what happens |
|---|---|
| 7 (A, Bob) | first message of A seen, so `latestMessagePosition = 7`. 7 > 3, Bob ≠ Alice → **count 1** |
| 6 (A, Alice) | 6 > 3, but it's Alice's own → not counted |
| 5 (B) | other conversation → skipped |
| 4 (A, Bob) | 4 > 3, Bob → **count 2** |
| 3 (A, Bob) | 3 ≤ 3, already read, and everything older is too → **stop** |

Result: count = 2, `latestMessagePosition` = 7. The `latestMessagePosition == 0` check in the loop means "nothing from this conversation has been seen yet". Because the walk is backwards, the first match is the newest message, and it's stored only once.

Cost: the walk covers only the messages since the read position, so it's tiny for someone who is caught up. `FindById` also walks backwards, because the message being marked is almost always among the newest.

### At login

The client asks `FIND_ALL_OPEN_MESSAGES_READ_STATES_BY_USER_ID` once the conversation list arrives. The server reads every open conversation's stored position (one call) and counts all of them in one batch (one call). That's two round trips, however many conversations there are, and it happens once per login, not per message.

The batch count is `CountByConversationIdsAfter`, the login version of `CountByConversationIdAfter`. `CountByConversationIdAfter` counts one conversation, and calling it in a loop would mean one scan (later one Postgres query) per conversation. The batch method takes every conversation with its read position and returns one `MessagesCount` per conversation from a single pass:

```
in:  { c1 → 3, c2 → 0, c5 → 12 }                     conversationId → lastReadMessagePosition
out: { c1 → {count 2, latest 7}, c2 → {count 1, latest 4}, c5 → {count 0, latest 12} }
```

Each message follows the same rules as in `CountByConversationIdAfter`, applied to its own conversation. A conversation not in the input is skipped. The first message seen for a conversation sets its `latestMessagePosition`. A position at or below that conversation's read position is already read. A sender other than the user counts 1. In memory, the walk stops once a position is **below** the smallest read position, because from there everything older is read in every conversation. It stops below it, not at it: the message at the smallest read position can be the newest message of its conversation (a read position is always a message of that conversation, since `MarkRead` checks it). If c1 has read up to 3 and message 3 is its newest, stopping at 3 would leave c1's `latestMessagePosition` at 0. Visiting 3 sets it to 3, and the walk stops at 2. Unlike `CountByConversationIdAfter`, a read message doesn't end the walk (other conversations may still have unread messages further back), and every input conversation starts at `{count 0, latest 0}`, so a conversation without messages still gets an entry.

`FindAllOpenReadStatesByUserId` chains the two calls: positions from `ConversationsService`, then `CountByConversationIdsAfter`, then one `MessagesReadStateView` per conversation. The server replies with `ALL_OPEN_MESSAGES_READ_STATES_FOUND_BY_USER_ID`, a list of those views in no particular order (the client looks each one up by `conversationId`). The names mirror the conversation list (`FIND_ALL_OPEN_CONVERSATIONS_BY_USER_ID`), because both cover exactly the same set: one entry per open conversation. The JSON converters for `MessagesReadStateView` live in `MessageJson`, since JSON files are grouped by module, like `ConversationJson`, which holds both `ConversationView` and `ConversationUserView`.

The positions don't come from the conversation views, which deliberately leave them out so other participants can't see who read what. `ConversationsService` has a separate storage-only method, `FindAllOpenLastReadMessagePositionsByUserId`, that reads them from the stored records without building any view. It returns a map of conversationId → `lastReadMessagePosition`, which goes straight into the batch count.

That method has its **own repository method** with the same name, rather than reusing the repository's `FindAllOpenByUserId` and picking the positions out in the service. Both are one round trip in Postgres. The difference is what each round trip carries:

| | Reusing `FindAllOpenByUserId` | Dedicated method |
|---|---|---|
| Query | `conversation_users` joined to `conversations`, joined again to `conversation_users` to load every participant | `SELECT conversation_id, last_read_message_position FROM conversation_users WHERE user_id = $1 AND is_open` |
| Rows (20 open conversations × 5 people) | 100, one per participant, every column | 20, one per conversation, two columns |
| Server work | builds 20 full `Conversation` objects, keeps 20 numbers | fills a map of 20 pairs |
| Grows with | participants | conversations |

With an index on `conversation_users (user_id)`, Postgres goes straight to the user's rows, and it can answer from the index alone if the index includes the two columns. In memory, the gain is negligible. The rule behind the choice: a repository method returns what the caller needs, not a bigger object for the caller to trim.

**Compared with Slack** (from its public API shapes, its internals aren't public). Slack also stores `last_read` per user per channel, on the membership. Its older API put the caller's own `last_read` and `unread_count` on each channel object in the list (one call). Its newer web client splits this into `client.boot` (the channel list) and `client.counts` (per channel `last_read`, `latest`, `has_unreads`, `mention_count`), so the costlier counts don't delay the list. We follow the newer split:

| | Slack (newer) | This app |
|---|---|---|
| Conversation list | `client.boot` | `FIND_ALL_OPEN_CONVERSATIONS_BY_USER_ID` |
| Read state / counts | `client.counts` | `FIND_ALL_OPEN_MESSAGES_READ_STATES_BY_USER_ID` |
| Where `last_read` is stored | channel membership | `ConversationUser` |
| Who computes counts | server | server |

Putting the caller's position on `ConversationView` (Slack's older way) was rejected. It would save one repository read per login, but `ConversationView` is also sent to other participants, so it would need a different view per recipient, and one mistake would leak read positions. The cost of the split is that the conversations repository is read twice per login (list, then positions): one cheap extra query per login, never per message.

Cost: in Postgres the count is one `GROUP BY` query on the `(conversation_id, seq)` index. Each conversation jumps straight to its messages after its read position, so only unread rows are read. The in-memory store has no such index, so its batch scan goes back to the oldest read position among the user's conversations. One conversation where nothing has been read means scanning every stored message once per login. That's a limitation of the temporary store, not of the design. A simpler in-memory version without the early stop (reading the whole list every time) was considered and gives the same result; the early stop was kept. The one slow case left in Postgres is a conversation with a huge number of unread messages. If that ever matters, counts can be cached or capped ("99+") inside the repository without changing any interface.

**Two calls, not one query.** Postgres could compute positions and counts in a single round trip: a query on `conversation_users` for the user's open conversations, with two `LATERAL` subqueries on `messages` per conversation (the newest `seq`, and `COUNT(*)` of rows after the read position not sent by the user), both using the `(conversation_id, seq)` index. It isn't used because it crosses module ownership: `conversation_users` belongs to the conversations module and `messages` to the messages module, and each repository only touches its own tables. Keeping two calls costs one extra round trip per login. If login latency ever matters, a dedicated read-state query can replace the two calls below `FindAllOpenReadStatesByUserId` without changing its signature.

### On the client

- **`MessagesApi`** sends `FindAllOpenReadStates()`, `FindReadState({ conversationId })` and `MarkRead({ conversationId, messageId })`, and exposes three subjects: `AllOpenMessagesReadStatesFound` (the list at login), `MessagesReadStateFound` (one conversation, to the asking socket) and `MessagesMarkedRead` (one read state, received by every device of the user).
- **The stored state is set** by every read state the server sends. `MessagesReadStates::SetAll` sets the whole list at login. `Set` adds or overwrites one conversation on `MESSAGES_MARKED_READ` and on the one-conversation reply. Nothing else writes the count, so the server's value always wins, and a mark that was ignored needs no special handling. The methods are named `Set` rather than `Replace` because an entry may not exist yet (the same meaning as `Json::Set`).
- **Conversations that open after login** (opened by the user, or reopened by an incoming message) have no read state yet, because read states arrive once at login. When `CONVERSATION_OPENED` or `CONVERSATION_REOPENED` arrives, the client asks the server for that one conversation's read state with `FIND_MESSAGES_READ_STATE_BY_CONVERSATION_ID`. The server answers `MESSAGES_READ_STATE_FOUND_BY_CONVERSATION_ID` to the asking socket only (`MessagesService::FindReadStateByConversationId`: the user's position from `ConversationsService::FindLastReadMessagePositionById`, which also checks that the user is in the conversation, then one `CountByConversationIdAfter`). Both sides are built: `ChatLayer` sends the request from its `CONVERSATION_OPENED` and `CONVERSATION_REOPENED` handlers. The client never invents one: a read position of 0 would put the divider above messages the user already read. Two alternatives were rejected:
  - **Putting the read state in those events.** A read state is per user, but `CONVERSATION_REOPENED` is serialized once and sent to every reopened user, so it would need a different payload and a count query per recipient inside message creation.
  - **Refetching every read state.** That re-reads all open conversations to update one badge.

  The request is sent from the client's handler for the event, never at the same time as it, so the conversation is visible for one round trip **without a badge**. Login works the same way (the list first, then the read states). The sidebar rule is: no read state for a conversation means no badge and no highlighted name, so nothing is ever shown wrong, only briefly missing. Any `MESSAGE_CREATED` that arrives around the request is counted exactly once whatever the order. Before the reply there's no entry, so the message is ignored and the reply's count includes it. After the reply, the double-count guard applies.
- **A live message (`MESSAGE_CREATED`) adds 1** to the unread count only if `message.position > latestMessagePosition`, and then `latestMessagePosition` is raised. With several threads or servers, a read state that already counted message 7 can arrive **before** the `MESSAGE_CREATED` for 7. Without this check, 7 would be counted twice. Own messages and the selected, loaded conversation don't add 1. `ChatLayer` decides that (`isUnread`) because it knows the current user and the selection; the class only applies the position check. In `ChatLayer::HandleMessageCreated` the message is appended to the history first, then applied to the read state, then marked read if it's on screen. The order doesn't change the result, it follows what happens. The same check decides both: a message from someone else in the conversation on screen isn't counted and is marked read right away.
- **The sidebar badge:** a conversation with `unreadCount > 0` gets a bold, white name and a red rounded badge with the count on the right of its row. No read state, or a count of 0, draws the row as usual: regular weight, grey name, no badge. This follows Slack, where an unread name is both bold and brighter and read names are dimmed grey. Bold alone would leave both the same color, and the color is what makes unread rows stand out. Slack only shows the count badge for mentions on channels, but every DM message counts as a mention, so an unread DM gets the badge too. All conversations here are DMs and mentions are deferred, so every unread conversation gets the badge. The close button already sits on the right of the row but only appears on hover, so the badge shows when the row isn't hovered and the close button when it is, the same swap Slack does between the badge and the row actions. The row ends with early returns: hovered draws the close button and stops, no unread messages stops, otherwise the badge is drawn. `hasUnreadMessages` folds in the `nullptr` check, because the row is drawn every frame and reaches the moment before the read state arrives (a missing check crashed the client on open and reopen). The badge is one red container, a circle (`cornerRounding` at half its size) sized from the row, with the count drawn bold and centered inside it. The count is lifted 1 px after centering: ImGui rounds the font's ascent up to a whole pixel, so text sits up to 1 px low, and Lato leaves slightly more room above digits than below. Read names are white at about 70% opacity rather than a flat grey, so they dim correctly on both the normal and the selected row color.
- **The "new messages" divider:** when a conversation is selected, the client saves its `lastReadMessagePosition` **before** marking as read moves it. The red line is drawn before the first loaded message with a higher position. In the example, Alice opens A with a saved position of 3, so the line goes above message 4. It stays there while A is selected, even after the server moves her position to 6. The rule lives in `MessagesFirstUnreadMatcher` (`client/messages/`), with no GUI or network dependency. `ChatLayer` calls `Reset` then `Capture` when a conversation is selected, and `Capture` again when a read state arrives late. `Capture` ignores `nullptr` and keeps the first value, so a later reply never moves the line. A read state arrives after its conversation was selected in three cases:
  - **The user opened a conversation from search.** `HandleConversationOpened` selects it right away, so its read state always arrives after the selection. `HandleMessagesReadStateFound` returns early if the reply isn't for the selected conversation, then passes the event's read state to `Capture`. Passing its address is safe because `Capture` copies the position and never keeps the pointer.
  - **The user clicked a reopened conversation before its read state arrived.** A reopened conversation is added without taking the focus. Its sidebar row shows before its read state arrives, so the user can click it in between. The same handler covers this case.
  - **The user clicked a row right after login.** Nothing is selected at login, so the `Capture` in `HandleAllOpenMessagesReadStatesFound` is usually ignored (`Find("")` returns `nullptr`). But the sidebar rows show as soon as the conversations arrive, before the read states, so the user can click one in between. That handler keeps `Find(m_selectedConversationId)` because its event is a list. While drawing, `ChatLayer` calls `Match(message, currentUserId)` for each message inside its existing draw loop, the same way it calls `ScrollAnchor`. `Match` returns true only for the first message after the captured position that the user didn't send, and `EndFrame` resets that for the next frame. The captured position is a `std::optional`: "not known yet" draws no line, while `0` means nothing has been read. **How the divider is drawn:**
  - **The row:** an auto-resized, transparent row container drawn just before the message, so the scroll anchor measures that message below the divider.
  - **The text:** red bold `" New"` (the badge's red), right aligned. Its leading space is the gap before the line: `GetTextSize` measures it, and it scales with the font.
  - **The line:** a red `Gui::Divider` whose `width` stops it at the text. It's placed at the top plus half the text height, which centers it on the text.
  - **Why not `AlignCenterY`:** it centers in the container's available height, and an auto-resized container has no height on its first frame. The line would jump every time a conversation with unread messages is opened.
  - **`Gui::Divider::width`:** added for this. If it's left unset, `DrawDivider` keeps the full window width, so the search modal divider looks the same.
  - **Height:** `DrawDivider` only draws a line and takes no space, so the row's height is the text's height.

One edge case is known and not fixed. Suppose there are more unread messages than one page. The divider then sits above the oldest loaded message and moves into the older page when that page arrives. The scroll correction overshoots by one divider height, so the view jumps by that much. `NEXT_STEPS.txt` has the planned fix.

## Design decisions

**One connection for the app's lifetime.** The client connects once at startup and disconnects at shutdown. Logout does not drop the socket — it ends the session and unbinds the connection server-side. This is why `BindConnectionUser` has to tolerate rebinding.

**Logout clears the stored session, shutdown does not.** Surviving shutdown is the entire reason the id is on disk. The two are different intentions: closing the app means "I'm done for now", logging out means "forget me".

**`AUTHENTICATED` carries only the user, no session id.** The client sent the id in the request, so echoing it back is redundant. `LOGGEDIN` and `REGISTERED` do carry it because they mint a new session. Since 2026-12-04 `AUTHENTICATED`, `LOGGEDIN` and `REGISTERED` also carry the user's own `PresenceView`, Slack's "self" block; still no session id on `AUTHENTICATED`.

**`Authenticate()` and `Logout()` take no parameters.** `Login` and `Register` take params because the user typed something. The other two need only the stored session id, which `AuthApi` can read itself — passing it in would make the calling layer a courier for a value it never uses. `HasStoredSession()` is the one query that leaks out, because `SplashLayer` has to branch on it.

**Logout on a missing session id is not an error.** The caller wanted the session gone and it is. More importantly, logout must still unbind the connection, which is true whether or not the id was found.

**An unknown conversation and "not your conversation" return the same code.** When a request names a conversation, the service returns `NOT_CONVERSATION_USER` both when the requester isn't a user of it and when it doesn't exist (`ConversationsService` reports the second as `UNKNOWN_CONVERSATION`, and the calling service maps it). From the requester's side that is accurate, since nobody is a user of a conversation that doesn't exist. It also hides which conversations exist: with two codes, anyone could send random ids and learn which ones are real. `MessagesService` does this for read states and marks, and `PresencesService::FindAllByConversationId` does the same. That method checks membership on the user ids `ConversationsService::FindAllUserIdsById` already returned (one hash lookup), instead of a separate `IsConversationUser` call, so it costs one repository call.

**Values vs references for locals, and `const` on returns.** A function that returns by value is stored in a value (`const PresenceView presence = FindSelfPresenceByUserId(id);`): since C++17 the object is built directly in place, so nothing is copied, and a `const&` bound to the temporary would compile but hide what happens. Pointing at something that already exists uses a reference (`const UserView& user = authResult.data.user;`), which avoids a copy of data that lives elsewhere. `const` on a return type is only used for pointers and references (`const PresenceView* Find(...) const`), where it protects the owner's data; a by-value return is never `const`, because it would stop the caller from moving out of it. The caller decides: locals that are only read are `const`, and locals whose data is handed on are non-`const` and moved (store-then-move).

**The connection heartbeat lives in the TCP classes.** Following Slack RTM, the client sends `PING` after 30 s without sending anything and the server answers `PONG`. The server owns the policy: a connection it hasn't received anything from in 90 s (any message counts) is closed through the normal `CloseClientSocket` path, so unbind, `OnUserUnbound` and `USER_OFFLINE` follow with no presence changes. It is transport, not domain, so there is no module: like the `Framer` and the write buffer, it lives in `TcpServer` / `TcpClient`, covers unauthenticated sockets too, and runs before routing, middlewares and handlers. The TCP classes stay reusable and know nothing about chat; the server and client `main.cpp` pass the timings, the way NestJS configures Socket.IO's `pingInterval` / `pingTimeout` at the app level. `PING` / `PONG` are transport frame types in a layered envelope, not `SocketEventName` values: every frame carries a `type`, `{"type":"EVENT","event":{"name":...,"payload":...}}` for app events and `{"type":"PING"}` / `{"type":"PONG"}` for the heartbeat, like Discord's opcodes or Engine.IO's packet types (named, not numbered, to match the event names). A core `TcpFrameType` enum holds `UNKNOWN`, `EVENT`, `PING` and `PONG`, with `UNKNOWN` as its first pair so a garbage type is never read as an event. It's named after the `Framer`'s unit, a frame; Discord's "op" was rejected as not descriptive. The serializers still produce `{name, payload}`; the TCP classes wrap that string on send and read `type` first on receive, so a `PING` never reaches routing and app code never sees it. The first decision was Slack RTM's (ping as a reserved event name, refused by `On()`), rejected for a protocol change on both apps for two messages, unless the TCP classes became a standalone library. The planned protocol split does exactly that: `TcpServer<ChatEventName>` and `TcpClient<TelemetryEventName>` serve two protocols, and reserved names would have forced every protocol enum to declare `PING` / `PONG`. The envelope keeps transport out of the app enums. How it's built: on the server, the `PING` case of `DispatchTcpFrame` answers through a private `SendTcpFrame` (the old body of `SendTo`, which now only wraps `EVENT`, since a `PONG` isn't an event). Each `Connection` keeps `lastReceivedAt` (a `steady_clock`, which can't jump like the wall clock), set on accept and on every read. `epoll_wait` has a 1 s timeout so the loop wakes up even when idle, and `CloseSilentConnections()` runs at the end of each pass, after the events, so data that just arrived counts first. It collects the silent sockets, then closes them in a second loop, because `CloseClientSocket` erases from the map being looped over. On the client, `SendTcpFrame` sets `lastSentAt` for every frame, and `Update()` sends a `PING` only when nothing went out for the ping interval. The `PONG` is ignored for now. The apps pass `PING_INTERVAL` (30 s, client) and `SILENCE_TIMEOUT` (90 s, server, three missed pings). An interval repeats and a timeout fires once, the same split as Socket.IO's `pingInterval` / `pingTimeout`. Nothing logs `PING` / `PONG`, which would flood the log; only a silent close is logged. Tested with lowered values (4 s / 12 s): idle clients stay online, and a client frozen with `kill -STOP` goes offline for the others within the timeout.

**Service methods that call a repository are not `const`.** Only private helpers (`CollectUserIds`, the `Convert...` methods) and pure computations (`EncryptionService::Encrypt`, `UuidService::Generate`) are `const`. A repository-calling method would compile as `const`, but only because `const` doesn't reach through `std::unique_ptr`: the pointer can't be reseated, while the repository it points to can still be modified. So on such a method `const` is a promise the compiler never checks, and a `const` method could call `MarkOnline` and still compile. The service owns its repository, so the repository's state is the service's state, and a method that can change it doesn't claim to be `const`.

**Presence is its own module.** Users are durable data; presence is connection state that will live on different storage (Redis, while durable data goes to Postgres) and grow its own logic (multi-instance check, rich presence). The module is named `presences`, plural, like `users`, `conversations` and `messages`: presence is a resource with its own view, while `auth` and `uuid` stay singular because they are services, not resources. Its classes take the module name as prefix (`PresencesService`, like `UsersService` in `users`), while names that describe one presence stay singular (`PresenceChangeResult`, `MarkPresenceOnlineDto`), the same split as `UserResult` / `UsersResult`. Socket events keep `USER_ONLINE` / `USER_OFFLINE`: event names say what happened to whom, not which module sent them.

**Presence writes return the change, not the state.** `MarkOnline` / `MarkOffline` return `PresenceChange { hasChanged }`: after `MarkOnline` the user is online by definition, so the caller needs "did this call flip the status?". The check happens inside the write (`insert().second` / `erase() > 0` in memory, one atomic statement in Postgres), so two instances binding the same user at once can't both broadcast. With several instances, `hasChanged` is false when the user is already online through another instance; this instance still records its presence but doesn't broadcast. A record exists only while the user is online; offline is never stored, it is the absence of a record.

**The presence dot is a `ChatLayer` helper, not a `Gui` element or a `Badge`.** `gui/` is a generic ImGui wrapper that knows nothing about users or presence. A `Badge` component would be built around the unread count's text, which the dot doesn't have; it gets extracted when a second count badge appears. The helper draws only the dot, not the image, because the profile picture is an `ImageButton` and conversation items use an `Image`.

**Shapes are drawn on the window draw list, not as containers.** A `Gui::Container` is an ImGui child window, with its own id, clipping and scroll state, meant to hold content. The presence dot started as one and crashed the client: `DrawContainer` calls `DrawContent` unguarded, and the dot had no content (`std::bad_function_call`). `Gui::Circle` / `DrawCircle` instead draws straight onto the window draw list, like `DrawImagePositioned`: no child window, no id, and the cursor doesn't move, so the caller doesn't have to save and restore it. It is named after what it is, not the app's use for it ("Dot" stays in `ChatLayer::DrawPresenceDot`). It isn't a Raw element: in `Gui`, Raw means the foreground draw list, never clipped and always on top, so a raw dot would float over everything when its conversation scrolls away.

**`ChatLayer` assumes a current user.** The draw code dereferences `AuthApi::GetCurrentUser()` without checking for `nullptr`, on purpose. Navigation guarantees it: the chat screen is entered only from the three auth success paths, after `AuthApi` has set the user, and it is left on `LOGGED_OUT` in the same event that clears the user, before another frame is drawn. A silent `return` when it is missing would only hide a broken invariant, and a navigation guard would be overkill for a single protected screen; an `assert` is the option if it should be made loud in Debug.

**The presence dot.** `ChatLayer::DrawPresenceDot(userId, imagePosition, imageSize)` draws a `Gui::Circle` over the bottom-right corner of an image that was already drawn: green for `ONLINE`, gray otherwise. `imagePosition` is read with `m_gui.GetPosition()` before the image is drawn, and the dot's size and position come from `imageSize`, so the same helper works on the profile picture (an `ImageButton`) and on conversation items (an `Image`). The status comes from `FindPresenceStatusByUserId`, the one place that picks the source: `AuthApi` for the current user, `m_otherUsersPresences` for everyone else, `OFFLINE` when nothing has arrived yet. Every call site passes a user id and never has to know whose dot it is. Conversation items show the dot only for 1:1 conversations and conversations with oneself; groups get none, as in Slack. A conversation item picks one `displayedConversationUser`: it starts as the current user and is replaced by the first other user found, so the name, the "(you)" suffix for a conversation with oneself, and the dot all come from the same user. Search results have no dot yet (parked: presences are only fetched for open conversations, and Slack fetches presence for whatever users are on screen with `presence_query`).

**Presence is fetched apart from conversations.** Like read states, the client asks for presences after conversations load, and the server works out whose. `PresencesService::FindAllOpenByUserId` gets the user ids of the requester's open conversations from `ConversationsService::FindAllOpenUserIdsByUserId` (a set, each user once) and builds one `PresenceView` per id through `FindByUserIds`. `FindAllByConversationId` gets one conversation's ids from `ConversationsService::FindAllUserIdsById` and checks that the requester is among them with one hash lookup, so it costs one `ConversationsService` call. Presence stays out of `ConversationUserView`: status is stored once per user, not copied per conversation, as in Slack, and the client never needs a nested loop to update it. Fetches hold other users only: `FindAllOpenByUserId` removes the requester from the ids.

**Your own presence comes with your login, like Slack's `self`.** Slack never gets your own status from a presence query: the connect response carries a `self` block with it, and changes to it arrive through `manual_presence_change`, sent only to your connections. Here `AUTHENTICATED`, `LOGGEDIN` and `REGISTERED` carry your `PresenceView` (the auth handler binds first, which marks you online, then asks `AuthService::FindSelfPresenceByUserId`, which reads `PresencesService::FindByUserId`; it can't be done inside `Login`, which returns before the bind, and the handler only talks to its own service), and `AuthApi` keeps it next to the current user. Everyone else's status lives in `ChatLayer::m_otherUsersPresences`. This came from a bug: your status used to arrive in the fetch only because you are a member of your own conversations, so right after registering, with none, your own dot was gray (`USER_ONLINE` skips your own socket). It can't share the map either, because `SetAll` clears it when the open presences arrive. Assuming "logged in means online" on the client was rejected: it is wrong once away exists and puts logic on the client. Subscriptions later change only who receives other users' changes; your own status stays in the login response.

**Presence has a status per user, with one enum per layer.** A presence is `PresenceView { status, userId }`, not a bare online id, so away and busy (as in Slack) can be added without changing the payload. The server returns an entry for every user asked about, `OFFLINE` included, so the client assigns statuses and never infers "missing means offline". The model enum `PresenceStatus` and the view enum `PresenceViewStatus` each live in their own file (like `SocketEventName.h`), because a view never includes a model. Only the view enum goes on the wire, so only it gets `NLOHMANN_JSON_SERIALIZE_ENUM`. They hold the same values today (`OFFLINE`, `ONLINE`) and split later: the model could have `MANUAL_AWAY` / `AUTO_AWAY`, so the server knows whether activity clears away, while the view shows `AWAY`. Each repository maps its storage to the model enum and the service maps the model enum to the view enum. In memory, membership in the online set becomes `ONLINE` / `OFFLINE`. In Redis, a `presence:{userId}` key with a TTL refreshed by the heartbeat means online. In Postgres, a `presence_status` enum maps the same way. Live online/offline state belongs in Redis, and a manual away or busy that must survive reconnects belongs in Postgres as a user setting. The repository merges both, so the service and the client never see where a status came from. It is the first repository that builds its model instead of returning a stored one.

**Each API handles its own errors, there is no error API.** An API that must react to a failure registers `ERROR` on `TcpClient` itself and filters on `failedEventName` (the requests it sends) first, then on the code. Layers listen to their API's events, never to `ERROR`. A separate error API was only needed while `TcpClient` allowed one handler per event name.

**Any `AUTHENTICATE` failure leaves the splash screen, only a dead session clears the store.** `AuthApi` notifies `AuthenticateFailedEvent` for every failure so the splash screen can never hang, but clears the stored id only on `UNKNOWN_SESSION` / `EXPIRED_SESSION`. On `INTERNAL` the session may still be valid, so the next launch retries it. The store is cleared before the event is sent, so it is clean before the UI reacts.

**Services take `Dto` structs and return `ServiceResult`.** Expected failures are result codes, not exceptions. Only handlers throw, and only `ExpectedException`, which `HandleErrors` turns into a client-facing code.

**`models/User.h` stays in `core/`.** `core/` is the chat platform's shared toolkit, not a generic library: anything speaking this protocol (the client, this server, a second server) builds on it, so the protocol enum, the models and the views all belong there. The price is that keeping passwords off the wire is a convention, not something the compiler enforces: only a users repository or `UsersService` touches `User`, and the password hash never leaves `UsersService` (`VerifyCredentials` checks it internally). `grep -rn "models/User.h"` should only hit the users repository.

**Conversation views embed their participants as `UserView`s, fetched in one batch.** The server resolves user info rather than the client, since a client round trip costs far more than a lookup inside the server. `ConversationsService` collects the distinct participant ids of every conversation it returns, calls `UsersService::FindByIds` once (an `unordered_set` of ids, one repository query), and assembles the views from an id → `UserView` map, so there is no per-conversation lookup (N+1). A participant whose user no longer exists is skipped with a warning. Messages carry only `senderId`. The client resolves it against the selected conversation's participants (`ChatLayer::FindConversationUser`), so the sender's name is not repeated in every message and doesn't go stale on a rename. There is no null check on the result, on purpose: the server only accepts messages from participants. That stops holding once participants can leave a group conversation.

**User search is server-side.** `SEARCH_USERS` sends the typed text; the server matches it case-insensitively against email, first and last name and answers `USERS_SEARCHED` with `UserView`s. An empty search returns nothing rather than every user. The caller is not excluded, since you can message yourself. The client debounces the input (300 ms, `core/utils/Debouncer`, polled in `ChatLayer::OnUpdate` since the render loop has no timers), so one request goes out once typing stops instead of one per keystroke.

**Opening a conversation sends only the other people.** The client sends the user ids it picked; the server adds the initiator from the authenticated connection, never from the payload, then sorts and deduplicates them. Picking yourself therefore gives a one-participant conversation, shown as "<first name> (you)". `Open` is idempotent: the same set of users always returns the same conversation, so the client replaces it if it is already listed instead of adding a duplicate, then selects it. The sidebar only changes when the server answers (`CONVERSATION_OPENED` / `CONVERSATION_REOPENED` / `CONVERSATION_CLOSED`), never optimistically.

**Sending a message reaches every participant and reopens the conversation.** `MessagesService::Create` first checks that the sender is a user of the conversation. An unknown conversation and a non-member give the same `NOT_FOUND`, so a client cannot probe which conversation ids exist. Then it validates the text, stores the message, and reopens the conversation for every user who had closed it (`OpenForAllUsers`), returning the message, the conversation and the ids of the users it reopened for. The handler sends those users `CONVERSATION_REOPENED` first, so their client lists the conversation before the message arrives, then sends `MESSAGE_CREATED` to every participant on all their sockets, the sender included, so their other devices get it too. A user with no socket is offline and is skipped quietly. The client shows a message only when the server sends it back, never optimistically.

**Reopened is its own event, not `CONVERSATION_OPENED`.** `CONVERSATION_OPENED` answers the client's own `OPEN_CONVERSATION`, so the client adds the conversation and selects it. `CONVERSATION_REOPENED` means someone else's message brought it back, so the client adds it without taking the focus. Both carry a `ConversationView`, like `CONVERSATION_OPENED` and `CONVERSATION_CLOSED` already do. Separate names keep the client stateless (no "did I ask for this?" flag), let future listeners such as notifications or unread counts subscribe to reopens only, and let the payloads grow apart. Only users who had the conversation closed get it, so an active chat does not resend the whole conversation with every message.

**Message history is loaded in cursor pages, when a conversation is selected.** Selecting a conversation with no history entry creates the entry and sends `FIND_MESSAGES_PAGE_BY_CONVERSATION_ID` with an empty cursor. The server checks membership, fetches 42 + 1 messages before the cursor (send order, newest first, reversed so each page is oldest first), drops the extra oldest one when present and sets `nextCursor` to the id of the new oldest message, otherwise leaves it empty. An empty `nextCursor` is the only "no more pages" signal, a short page is not. The response carries the `conversationId` next to a generic `PageView` (`core/views/PageView`, `core/json/PageJson`), because several conversations can load at once and the protocol has no request id. The cursor is a plain string on both sides, `""` meaning the first page, so the client sends back exactly the `nextCursor` it received.

**The history entry is created when the fetch is sent, and every page is deduplicated.** A history entry means "loading or loaded". Live `MESSAGE_CREATED` messages are appended only to conversations that have an entry, the others are ignored because their first page will include them. Creating the entry before the page arrives keeps a message that lands while the page is in flight, at the cost of a possible duplicate: if the server stored it before building the page, it is in both. Every merged page drops messages whose id is already in the history, then is inserted in front as is (pages are always older than what is there). Closing a conversation erases its entry, so selecting it again fetches fresh.

**Older pages load near the top, and the view stays on the same message.** When the messages view is within one container height of the top, the client sends the history's `nextCursor`. A per-conversation `isLoading` flag in the history entry blocks sending the same cursor again while a page is in flight, so no debounce is needed, and there is no scroll-direction check, so a short history with no scrollbar keeps loading until it fills the view. Prepending a page would otherwise push the view down, so a `ScrollAnchor` (gui library, owned by ChatLayer) anchors on the message that was first before the merge, measures how far it moved, and corrects the scroll through `Gui::Container::scrollY`, which applies `SetNextWindowScroll` before the container begins. The measurement waits one frame, because ImGui gives a child window no height on the frame it first appears. Message containers use the message id as their ImGui id (not the list index), so a prepended page doesn't take over another message's stored size. Only older pages anchor. The first page goes to the bottom through the existing auto-scroll. The trigger also waits until the layout has settled, meaning the bottom of the list hasn't moved since the previous frame. Until then the scroll position is stale, and a check right after the first page arrived would request a second page the user never scrolled to. `ScrollAnchor` is its own class rather than a `Gui` element because it keeps state across frames, while `Gui` elements are rebuilt every frame. The messages container id includes the conversation id, so each conversation keeps its own scroll position during a session.

**Gui element settings are struct fields, and "not set" is `Gui::UNSET`.** Elements are plain structs rebuilt every frame (`Container`, `Text`, ...), so an optional setting like `Container::scrollY` or `Text::height` is a field that the wrapper applies only when it is not `Gui::UNSET` (`-1.0f`). That way every other element keeps ImGui's default behavior. It is a sentinel rather than `std::optional`, like the rest of the wrapper, and it is not `NULL`, which is a null pointer constant and equal to `0`, a valid scroll position. `-1.0f` must never be a real value for a field that uses it. ImGui's own "leave this scroll axis unchanged" value is a separate private constant in `Gui.cpp` (`IMGUI_SCROLL_UNCHANGED`), because it belongs to ImGui's API and must not change if `UNSET` does. Every `Container` needs a non-empty `id` that is unique among its siblings: it becomes the ImGui child window id, and ImGui asserts on an empty id at the root of a window. Since ImGui 1.92 a font is not tied to one size, and ImGui builds and caches each size the first time it is drawn, so there is no font per size to load.

**Scrollbars are a `Gui::Scrollbar` field with a mode, not a visible flag.** `Container`, `Window` and `Modal` each have a `scrollbar` (color, hovered color, `Gui::ScrollbarMode`), the same way `Border` groups its color and height. It replaced a `bool isScrollbarVisible`, which was misleading because ImGui only shows a scrollbar when the content overflows, and `false` also turned off scrolling with the mouse wheel. There are two modes. `AUTO` shows the bar only when the content overflows, and the wheel scrolls; it's the `Container` default, since containers always scrolled. `DISABLED` never shows the bar and the wheel does nothing; it's the `Window` and `Modal` default, matching the old `false`. Each struct sets its own default, like `Border`. Empty colors keep ImGui's style colors. `ALWAYS` (`ImGuiWindowFlags_AlwaysVerticalScrollbar`) was not added. Its only use would be to stop the content getting narrower when the bar appears, and a test showed no visible jump in the message list. It also looks wrong with the transparent track: when the content fits, the grab fills the whole height. Add `ALWAYS` if a screen ever shows that jump, and `HIDDEN` (no bar, the wheel still scrolls) if a screen wants the bar hidden.

**`Gui` structs group related settings, and helpers keep pushes in step.** Settings that belong together are their own struct, like `Border`: `Scrollbar`, and `WindowOptions` for the five window flags that `Window` and `Modal` share. Types that only exist for one element are nested inside it: `DropDownMenu::Item` and `Container::State`. A plain `bool` stays a `bool` when it sets exactly one ImGui flag. An enum is used only when one setting drives several flags or could have a third behavior, as `ScrollbarMode` does. Each struct is converted to ImGui flags by an overload of `ToImGuiWindowFlags`, so the argument type says which one is called. A group of pushes that several draw functions share gets a helper. `PushScrollbarColors` returns how many colors it pushed, so the caller pops that count. `PushTextInputStyles` and `PopTextInputStyles` sit side by side, so their counts stay in step. Optional pushes used by only one function, such as a button's hover color, keep their paired `if` checks. Colors for the draw list go through `ToImU32`. Draw functions take their element as `const&`. Only the text inputs take a non-const `std::string&`, because ImGui writes the typed text into it. Dropdown items are plain values: the menu is their only owner and is rebuilt every frame. Values returned by value are never `const`, because `const` on a returned scalar triggers a `-Wextra` warning and on a class it blocks moves. `DrawSearchInput` is generic over the suggestion type and isn't used yet. It is kept for future pages. Until something calls it, the build doesn't check it, because a template is only checked when it's used. It was checked once by calling it from a throwaway file. `OpenModal` must be called from the window that draws the modal. `CloseModal` takes no id and must be called from inside the modal's content, because it calls ImGui's `CloseCurrentPopup`. `Gui` keeps no list of open modals: `AreAnyModalsOpen` asks ImGui (`IsPopupOpen` with any id at any level). Our modals are the only ImGui popups, since the drop-down menu is drawn by hand, so a future non-modal popup would also count.

**Fonts: Lato Regular and Bold, one push per text.** ImGui has no bold style, text is drawn with the current font, so bold means a second font file. The app uses Lato, the font of Slack's chat UI, because it has a Bold weight (the previous font, Audiowide, only came in Regular). It is free under the SIL Open Font License, which is why `assets/Lato-OFL.txt` ships next to `Lato-Regular.ttf` and `Lato-Bold.ttf`. `Gui::Init` loads Regular first, which makes it ImGui's default, then Bold, keeping a pointer to it (`m_boldFont`; the font itself is owned by ImGui's atlas). `Text::weight` (`Gui::FontWeight::REGULAR` or `BOLD`) is the only thing a caller sets. The private `Gui::PushTextFont(text)` makes one `PushFont(font, height)`: the bold font or `nullptr` (keep the current one), and `text.height` or `0.0f` (keep the current size). It always pushes, even when nothing changes (that push is valid and does nothing), so `DrawText`, `DrawTextWrapped` and `GetTextSize` always pop with `PopFont()`. `GetTextSize` uses it too, so bold text is measured with the bold font. The one-argument `PushFont(font)` must not be used: it still compiles as an obsolete compatibility function but resets the size to the font's default, ignoring `text.height`. The pops stay explicit rather than in an RAII guard, matching every other push and pop in `Gui`, and ImGui asserts in debug builds if a stack is left unbalanced at the end of a frame. Pushing a font for every text every frame is normal immediate-mode use and costs a stack entry and a cached lookup. Synthetic bold through ImGui's FreeType loader was rejected because it adds FreeType as a dependency.

**Three layers on the wire, each reading only its own fields.** `{"type":"EVENT","event":{"name":"LOGIN","payload":{...}}}` is read in three steps. `Framer` removes the length prefix. `TcpFrameDeserializer` reads `type` into a `TcpFrame` (the transport layer, `socket/TcpFrame.h`: `TcpFrameType type` and `std::string event`, empty for `PING` / `PONG`) and keeps `event` as raw JSON. `PING` / `PONG` are handled right there; for `EVENT`, `SocketEventDeserializer` reads `name` into a `SocketEvent<std::string>` and keeps `payload` as raw JSON for routing, and the handler's payload deserializer parses it. Sending is the reverse: the app's serializer produces `{name, payload}`, the TCP class wraps it in `TcpFrame(EVENT, event)`, `TcpFrameSerializer` serializes it and `Framer::Encode` adds the prefix. `TcpFrameSerializer` builds the `EVENT` frame by string concatenation, because the event is already serialized and `Json` can't hold raw JSON without parsing it again. `TcpFrame` is to the envelope what `SocketEvent` is to an app event, and its serializer and deserializer are private members of `TcpServer` / `TcpClient`, next to `m_socketEventDeserializer`: no module, handler or API sees them, and app code keeps calling `SendTo` / `Send` with its serialized event. They are transport, so they stay in `core` when the chat serializers move to `chat/protocol`. `DispatchTcpFrame` is a `switch` on the frame type (`EVENT` goes to `DispatchSocketEvent`, anything else is logged and dropped), so the read path reads one level at a time: `Read` → `DispatchTcpFrame` (by type) → `DispatchSocketEvent` (by name) → handler. The heartbeat adds a `PING` case on the server and a `PONG` case on the client.

**`TcpServer` / `TcpClient`, not "socket".** A socket doesn't say which protocol, and UDP is a socket too. These classes are TCP-specific: the `Framer` exists because TCP is a byte stream, and the write buffers handle partial `send()` on a stream. Qt (`QTcpServer`) and Unreal (`FTcpListener`) name theirs the same way, and a UDP transport (game-style) would sit next to them as `UdpServer` / `UdpClient`. They were first called `SocketServer` / `SocketClient`, and renamed before the heartbeat so its new `TcpFrameType` enum didn't need renaming later. The `socket/` folder, the `m_socket` file descriptor and the protocol types (`SocketEvent*`, `SocketEventName`, `SocketErrorCode`) keep their names: the protocol types are renamed by the protocol split.

**Length prefix framing, not a delimiter.** It is the usual choice for C++ servers and binary protocols, the size is known before reading, and it keeps working if JSON is ever replaced by a binary format, where a delimiter byte could appear inside the payload. `Framer` takes and returns `std::string` as a byte container (binary-safe when built with an explicit size), so a binary serializer would need no `Framer` change. `Framer` throws and the socket class logs and closes, so `Framer` needs no logger.

**Both sides drain the socket on every read.** Client sockets on the server are edge-triggered (`EPOLLET`), so epoll does not notify again for bytes left in the socket: `ReadClientSocket` reads until `EAGAIN`. The client does the same in `Read()`, called by its once-per-render-frame `Update()`, otherwise a large payload would take many render frames to arrive. All complete frames are extracted first, then dispatched in order.

**Both sides keep a write buffer, neither waits on `send()`.** A non-blocking `send()` can take only part of a frame, and dropping the rest would corrupt the framed stream. Each `Connection` keeps the unsent bytes in a `WriteBuffer`, the write-side counterpart of the `Framer`, shared by both TCP classes. `Append` adds a frame behind the bytes already waiting, and `Send` sends what fits and keeps the rest; it returns `false` only on a real error, with `errno` left for the caller, so each side keeps its own policy in `SendWriteBuffer`. It's named `Send` like every other method that pushes bytes out (`SendTo`, `SendAll`, `SendTcpFrame`), not `Flush`. On the server, client sockets are registered for `EPOLLOUT` too, and epoll reports when a full socket has room again. On the client, `Update()` retries once per render frame. The client does not block until the socket has room, since that would freeze the render loop. On macOS `send()` during a non-blocking connect returns `ENOTCONN`, so the client keeps the bytes and retries, the same as for `EAGAIN`. The server never closes inside `SendTo`, because `SendAll` loops over `m_connectionsMap`: on a send error it drops the buffer and lets epoll's `EPOLLERR` / `EPOLLHUP` close the socket. SIGPIPE is disabled (`MSG_NOSIGNAL` on Linux, `SO_NOSIGPIPE` on macOS) so a peer that is gone returns an error instead of killing the process.

**ImGui for the chat client, Slate for the dashboard.** Each app's audience decides its UI framework.
  - **The chat client is a customer app, so it stays light.** ImGui with GLFW is a small library that builds with the rest of the repo, while Slate would make every chat user depend on an Unreal Engine built from source. Immediate mode also suits a UI that is redrawn from state every frame (messages, badges, presence dots), with no widget tree to keep in sync.
  - **The dashboard is an internal operator tool.** Slate is Epic's own C++ UI framework, used for the Unreal Editor and tools such as Unreal Insights. Retained mode suits a dense tool with many screens, tables, charts and a zoomable timeline, and an engine dependency is acceptable for something only operators run.
  - **Two frameworks, on purpose.** A single product would normally use one UI stack. Here both apps share `core`, so the networking and protocol code is written once, and the project shows both UI paradigms: immediate and retained.

**Logic lives on the server, the client stays thin.** Rules and decisions such as validation, membership, paging, which conversations reopen, and what counts as unread are made on the server. The client keeps only its own UI state (loaded history, selection, scroll) and shows what the server sends. When it has to compare anything, it compares opaque values the server gave it and never applies a business rule.

**Code design follows the hot path.** The servers are layered (handler, service, repository, interfaces, views) because they are I/O-bound: a layer call costs nanoseconds to microseconds, while a network round trip is about a millisecond and a database call a fraction of one to a few. Game engines drop layers in their per-frame, per-entity loops, where cache misses dominate. Game backends, like this one, are layered services. The one CPU-bound hot path in the project, the load generator's simulation loop, is data-oriented instead (see "Planned: telemetry dashboard"). Layers are cheap but copies aren't, so the chat server's real cost is in serialization and fan-out, measured with the load generator before anything is optimised.

**JSON stays on the wire until measurements say otherwise.** Removing the extra copies in `Json::Set` needs no measuring: it is pure waste and changes no format. Replacing JSON with a binary format would touch every serializer and deserializer and make messages unreadable in logs, so it waits for numbers from a load run, taken after the copy fix: serialization's share of CPU on a chat server under load, and bytes per message. If binary wins, the switch is contained:
  - **No framing change.** The length-prefix framing was chosen so a binary format can replace JSON without touching `Framer`.
  - **Only the protocol libraries change.**
  - **The candidates:** MessagePack, FlatBuffers, a custom format like Unreal's own network serialization, or binary only for high-volume chat messages.

**The server is designed for several instances and threads, even before it has them.** Every check followed by a write is one repository method: one conditional statement in Postgres, and one critical section in memory once the repositories get a mutex. It is never two service calls, because another request could run in between. A repository method locks only its own data and never calls another repository while holding the lock, so locks are never nested. One stored value is preferred over two that must stay consistent. Server calls are kept few, because each one becomes a Postgres round trip: batch lookups instead of one per item, services don't build data they then throw away, and repository methods return what the caller needs rather than a bigger object for the caller to trim.

**Read position is a message position, not a message id.** (Full walkthrough with an example in "Read state" above.) Each message keeps its UUID as its identity and gets a `position`: a send-order number assigned by the repository (a counter in memory, a `seq` identity column in Postgres). It is opaque and only ever compared. Each user stores `lastReadMessagePosition` per conversation, `0` meaning nothing read. Marking as read is a compare-and-set (`AdvanceLastReadMessagePosition`) that only moves forward, so concurrent marks can never move it back, and a late or duplicate mark is a no-op that still answers `OK`. Unread counts are computed (messages after the position from other senders), never stored, and the server always sends back the full read state rather than letting the client reset its count. Read states carry `latestMessagePosition` and messages carry their `position`, so a live message that is already included in a read state is not counted twice. Storing an id would need its order looked up elsewhere, which turns the update into read, compare, then write, and that is a race once there are several threads or instances. Storing both an id and a position would create a pair that could disagree. This follows Slack's model, where `last_read` is a timestamp and therefore ordered.

**Stores are per build type.** A Debug and a Release build are different binaries with different baked-in constants, so they can't collide on one session file.

**JSON for the session file even though it holds one field.** Consistency with `SettingsStore`, whose one file holds several settings.

## Planned: telemetry dashboard

The repo gets three more apps: `telemetry/dashboard/`, a standalone telemetry dashboard for the chat servers built with Unreal Engine's Slate UI framework; `telemetry/server/`, the internal server it talks to; and `loadgen/`, which creates the traffic. They're planned, not started. The full plan is in `NEXT_STEPS.txt`.

**The minimum version.** The project could stop here and still tell its story (a distributed C++ backend, the toolkit reused inside Unreal, live numbers under real load):
  - **Chat server:** the heartbeat, the copy fix, no more `exit()`, Postgres and several instances.
  - **The telemetry server.**
  - **The Overview, Instances and Routes screens.**
  - **The command-line load generator.**
  - **A demo video.**

History, the load test screen and multiple agents, the other screens, admin login and a binary wire format are optional additions. The plan is reviewed after each step: keep it, add to it, or stop at the minimum.

**What comes first.** The dashboard is the last step. Client-only work can be parked to reach it sooner, but the server data it shows can't:
  - **Presence correctness.** Done: the presence fetch, the online dot and the connection heartbeat. A sleeping or frozen client now goes offline for everyone within about 90 s, so the online and connection counts are right.
  - **`constexpr` for fixed values (done).** Constants written in the code (configuration, limits) use UPPER_SNAKE_CASE and are `constexpr`, which the compiler enforces, rather than `const`, which only means "never reassigned". Runtime values that are never reassigned are `const` and camelCase. A `std::string` stays `const` (it can't be `constexpr` in C++17), and so would a value read from the environment, since it is only known at runtime. A constant lives in the function that uses it, or at the top of a `.cpp` when several functions share it or it is a service's limit.
  - **Fewer copies in serializers (done).** Each item is deep-copied about three times on its way to the wire, and per-message fan-out and serialization are the chat server's real hot path. `Json::Set` gets by-value overloads that move, and the serializers `std::move` into them in the same change. Built: `Json::Set` takes `Json` and `std::vector<Json>` by value and moves them in (the usual rule for a parameter the function stores, and what nlohmann itself does), and every serializer passes its Jsons with `std::move`, so an item goes item → array → payload → event without a deep copy.
  - **The TCP classes stop calling `exit()` (done).** The dashboard uses `TcpClient`, so a server that is down at launch would close the tool instead of showing "disconnected". Built: `TcpClient::Connect` and `TcpServer::Init` / `Listen` return `bool` and log the failure, and each `main.cpp` returns `EXIT_FAILURE` itself, so destructors run and loggers flush. `Close()` is safe to call twice. The socket helpers both classes share (`NO_SOCKET`, the no-SIGPIPE send flags, `SetSocketNonBlocking`, `DisableSocketSigPipe`) moved to `socket/Socket.h`. `TcpClient::IsConnected()` turns false once the socket closes: a refused connect shows up on the first read or send about one frame after launch, so an app can show "disconnected" and retry. The full chat reconnect (re-authenticate, reload the client's state) is parked: the dashboard doesn't need it.
  - **C++ patterns where a `bool` is the usual answer (done).** A synchronous call that can fail in an expected way returns its result, as Unreal's `FSocket::Bind` / `Listen` / `Connect` do; callbacks are for asynchronous APIs like Express or Socket.IO. A constructor that can't build a valid object throws instead (C++ Core Guidelines), as `LibsodiumEncryptionProvider` does, so the server's `main.cpp` body moved unchanged into `Run()` and `main` is `try { return Run(); }` with a `catch` that logs and returns `EXIT_FAILURE`: everything built so far is destroyed in order, and it's the safety net for any constructor that throws, including a Postgres connection later. `ServerApp` / `ClientApp` classes come later, when the graceful stop needs an object holding the server. `SessionStore::Save` stayed `void` (no caller would act on a `bool`); instead it now restricts permissions before writing the session id and detects a failed write. Handlers keep throwing `ExpectedException` on purpose: it's the NestJS exception-filter pattern, and `HandleErrors` turns each one into an `ERROR` event.
  - **Texture and GUI init results (done).** `Texture::Load` and `Gui::Init` returned `void` and failed silently on a missing image or font (the font case surfaced as an ImGui assert in the middle of a frame). They now return result enums, `Texture::LoadResult` and `Gui::InitResult`, marked `[[nodiscard]]`, with a `const` converter to text in the services' style. An enum is used when the function has no logger and the caller has to explain the failure; `bool` when there is one way to fail or the function logs the reason itself, as `TcpServer::Init` does. `Gui::Init` also checks the two ImGui backend results and undoes what it set up when one fails. A texture is checked before any GL call, so a failed load creates no texture. A texture manager (one load per file) and the GLFW cleanup on the client's failure paths come later with `ClientApp`.
  - **Consistency pass (done).** One complete, tool-driven sweep. Every method that can be `const` is, found with clang-tidy over all 140 files, and `.clang-tidy` now enforces it (`readability-make-member-function-const`). `[[nodiscard]]` is on every function whose result is the reason to call it (322, at function level): the lint's own `modernize-use-nodiscard` for const methods, plus service results, repositories, serializers, converters and the `bool` results. `Delete` is left out on purpose, since its result is extra information. Failure logs share one format ("Failed to X, reason"), and the session id is no longer logged. Each socket option is checked and logged with its `errno`, and a client socket that fails its options is closed on its own; a copy-paste had made it close the listening socket and stop the server. The build has zero warnings and `make lint` reports nothing for these checks.
  - **A write buffer class (done).** The write buffer logic was duplicated almost line for line in `TcpServer` and `TcpClient`. A `WriteBuffer` class in `core/socket`, the counterpart of `Framer` on the read side, now holds it. The server logs a send error and drops the buffer, and the client logs it and closes.
  - **Tabs everywhere (done).** `.clang-format` asked for tabs from the first commit, but most files used spaces. A script changed only the leading whitespace (`git diff -w` is empty): every indent is now a tab, comment bullets share one form, and the few indents that weren't on the grid were fixed. Unreal's coding standard uses tabs too.
  - **Const loggers and const references (done).** Logging never changes the `Logger` object: it writes to the console or, for `DebugLogger`, to the debug overlay. So `Error`, `Info` and `Warning` are `const`. `Log` now reads its level maps with `.at()`, because `operator[]` isn't `const`: it inserts a missing key. Every injected logger is now a `const Logger&`. The rule: a dependency is passed and stored as `const&` when the class only calls `const` methods on it (`const Logger&`, `const LocalDataDirectory&`). It is a plain `&` when the class changes it (`TcpClient&`, `SessionStore&`). `main.cpp` didn't change, because a non-const object can be passed to a `const&`. The same rule fixed a bug: the layers and `DebugOverlay` each stored a copy of `Gui` (`Gui m_gui = {}`) instead of a reference. So each kept its own `m_openModalIds`, and `AreAnyModalsOpen()` only saw the modals opened through that copy. Every layer and `DebugOverlay` now holds a `const Gui&`. `m_openModalIds` was then removed: `AreAnyModalsOpen` asks ImGui instead, so `OpenModal` and `CloseModal` became `const` too. `Init` is the only non-const `Gui` method left, because it sets the bold font. A clang-tidy run of `readability-make-member-function-const` over all 142 project files found no other method that could be `const`. The same session renamed folders that hold many classes of one kind to plural (`client/layers`, `core/serializers`, `core/deserializers`; see "Folder names"). It also moved the local data folder into `LocalDataDirectory`.
  - **Themes (in progress).** Dark, light and neon, with a switcher. A `ColorPalette` struct of raw colors named by what they are (`static constexpr Rgba INK_900`, scoped like `Gui::UNSET` and like Unreal's `FColor::Red`), and a `Theme` struct of roles named by what they're for (`surfaceColor`, `unreadColor`), each set to a palette color: the design-token approach used by Material and Slack. The three themes were designed from scratch rather than by regrouping the old colors. Dark is slate with a single indigo accent. Light is white panels on soft gray with the same indigo; its hover states get darker instead of lighter. Neon is near black with magenta buttons, cyan links, a yellow unread badge and an acid green online dot, and keeps the bright colors on small elements so text stays readable. They share 24 roles, which also merge colors that used to vary for the same purpose (hover rows, the selected row, text inputs). Every text color passes WCAG AA (4.5:1) against its background in every theme, and the presence dots meet the 3:1 target for non-text elements; two first picks failed the check and were replaced. `themes-preview.html` (with a PDF and PNG render) shows the splash, login, chat and search screens in each theme. `ColorPalette` is built: 52 colors in `client/include/themes/`. It stays in the client rather than `core/color` because every color exists for a client theme: the server draws nothing and the dashboard draws with Slate's own colors. `Rgba` and `Vector` stay in `core`, because they are generic types that `gui`'s public API takes. `Rgba::Clamp` became `static`, since it reads no member. Each theme is built by named assignment in a `constexpr` function and checked with `static_assert(DARK_THEME.IsComplete())`, so a forgotten color fails the build, and `constexpr` makes the themes read-only. Layers only use roles, so the 122 color literals become roles, and switching is instant because ImGui redraws every frame. A `ThemeSwitcher` shaped like `Navigation` (an enum of theme names, `AddTheme`, `SetTheme`, `GetCurrentTheme`) is built and saves the choice through `SettingsStore` (see Client). It doesn't touch `Gui`'s style: the two colors ImGui still took from its style, the scrollbar and the modal backdrop, became props like every other color. No layer reads the theme yet; that is the migration. Text styles (which text is bold, how big a title is) are a separate `TextStyles` set shared by every theme, since a theme only holds what differs between themes; a text takes its weight and size from `TextStyles` and its color from the current theme. Each text color is checked for contrast against its background in every theme. Before it, `Rgba` became `constexpr` so palette colors are computed at compile time, and the build got warning flags: `-Wall -Wextra` on our four targets only (vendor code keeps its own flags). They found 60 warnings, all fixed: four initializer lists out of declaration order (one, in `AuthModule`, built a handler before the service it uses), unnamed unused parameters, and 19 loggers not used yet, kept and marked `[[maybe_unused]]` because the Postgres repositories will log. The build is back to zero warnings with the checks on. The choice is stored like Slack: a local settings store first (the login screen is drawn before anyone is logged in, so the theme must be known locally), then in the Postgres step the server becomes the source of truth. It comes with the user's own data at login and a change is pushed to every device, the same path as marking messages read. The saved choice is a `ThemeName` (`DARK`, `LIGHT`, `NEON`), written as its name, not its number, so adding a theme can't change what an old settings file means. Its `NLOHMANN_JSON_SERIALIZE_ENUM` sits next to the enum, like the core enums sent over the socket: the macro is about JSON, and the settings file is JSON. An unknown name falls back to the first value, so `DARK` stays first.
  - **Postgres repositories for durable data:** users, sessions, conversations and messages. Counts work without them, but with in-memory repositories every route takes microseconds, so latency per route would show nothing. Postgres errors are planned three ways: a connection that fails at startup throws out of `RunServer()` and `main` exits with `EXIT_FAILURE`; a query that fails during a request goes to `HandleErrors` and the client gets `INTERNAL`; code that runs outside a request (the presence notifier on a disconnect) gets its own `try` / `catch`, because an exception there would escape the event loop and stop the server. A broken connection doesn't reconnect by itself, so the repositories use a small connection pool (size from configuration) that replaces a broken connection when it's handed out; borrowing returns an object that gives the connection back in its destructor. The pool is really there for threads: a libpqxx connection isn't thread-safe, so each worker thread borrows its own. It scales the app's use of the database, not the database itself: with several instances, each one's pool adds up against Postgres' connection limit, which PgBouncer solves at scale, and read replicas can come later as a second pool. Both wait until the load generator shows they're needed.
  - **A multi-instance server.** This means an instance id, an instance heartbeat, a shared presence check and targeted fan-out. An event is published only to the instances holding its recipients. The shared presence data tells which instances those are, and each instance listens on a channel named after its id, as Slack's gateway servers do. Presence, the instance heartbeat and these channels live in Redis, which is the split game backends use: durable data in Postgres, connection state in Redis.
    - **Presence:** a set of instance ids per user. One script adds or removes the instance and returns whether that was the first or the last.

      **Why a Lua script.** Each Redis command is atomic, but adding the instance and counting the set are two commands. If the same user connects on instances A and B at once, both can add and then both count 2, so nobody sends `USER_ONLINE` (on disconnect the same race loses or doubles `USER_OFFLINE`). Redis runs one script at a time with nothing in between, so the script reads, decides and writes in one round trip. `MULTI` / `EXEC` would be enough for a plain count, but it can't branch on a result, and "first or last among live instances" checks each member against the heartbeat sorted set so a crashed instance's leftover id doesn't count. `WATCH` with retries would work but costs extra round trips under contention. This read-decide-write case is what Redis added scripting for (2.6). The C++ code sends the script through redis-plus-plus: `script_load` once at startup, then `evalsha` by hash, loading again on `NOSCRIPT` after a Redis restart. On Redis 7+, Functions (`FUNCTION LOAD` / `FCALL`) are the cleaner form: still Lua, but stored by Redis so they survive restarts. Scripts stay short, because Redis serves no one else while one runs.
    - **Heartbeats:** a sorted set of instances scored by last heartbeat. Readers skip stale instances, so a crashed one stops counting without a cleanup job.
    - **Fan-out:** one pub/sub channel per instance.

    There's no separate message broker: Redis pub/sub is the bus between instances. Kafka is a log, not a router, so targeting one instance would need a topic per instance, which is heavy to create and delete as instances come and go. RabbitMQ can route to one instance, but here it would add a third server and do nothing Redis doesn't. It comes in only with a real need, such as offline notifications that must not be lost.

    Postgres was ruled out for this part for three reasons. Every connect and disconnect would be a durable write. LISTEN / NOTIFY payloads are capped at about 8 KB. And every notification goes through one shared queue.

    It comes first because it decides where the dashboard reads from: one server, or every instance. It also provides the per-instance panels: live instances, last heartbeat and connections per instance.

    **Redis at scale.** One Redis handles all four jobs at this project's scale by a wide margin. Presence, heartbeats and metrics are light; only routing lookups and publishes grow with messages. As a rough example, 10,000 messages per second is about 30,000 simple operations, against the roughly 100,000 per second one Redis commonly handles.
    - **The risks are elsewhere.** Redis is a single point of failure (fixed with a replica and Sentinel; presence rebuilds itself, pub/sub was never stored). One slow command blocks everything, so only cheap commands are used. Jobs can compete with each other.
    - **One connection setting per job** (`REDIS_PRESENCE_URL`, `REDIS_PUBSUB_URL`, `REDIS_METRICS_URL`), all pointing to the same server today, so moving a job to its own Redis is a config change. Pub/sub needs its own connection anyway, and Redis's numbered databases don't isolate load.
    - **Each job could leave Redis for a better-suited tool:**

      | Job | Fit today | Would move to |
      |---|---|---|
      | Presence + routing | the standard choice | stays, until dedicated presence servers at massive scale |
      | Pub/sub fan-out | good | NATS, when throughput is the limit |
      | Heartbeats | works | service discovery (Consul, etcd, Kubernetes) |
      | Metrics snapshots | weakest fit | a metrics pipeline (OpenTelemetry Collector + time-series database), first to go |

      All four stay in Redis for now: each is small at this scale, it keeps the stack to Postgres plus Redis, and each job sits behind an interface, so moving one is a local change. The growth path is one Redis, then a replica with Sentinel, then one Redis per job, then Redis Cluster with sharded pub/sub.

**What it is:**
  - **A standalone Slate program,** like the engine's own tool programs, not an editor plugin. It runs without the Unreal editor.
  - **A client of the telemetry server only.** It has its own `MetricsApi` and uses `core` for framing, JSON, socket events, `TcpClient` and the observer. It doesn't use `gui/`, which is ImGui (Slate replaces it), or `client/`. It never connects to a chat instance and has no access to Redis or any database.
  - **The telemetry server sits between chat and dashboard.** The chat side is for customers and the dashboard is internal, so they're kept apart:
    - **Separate identities.** Staff accounts never live in the customer user table, so a bug in customer auth can never grant admin.
    - **Separate load.** Metrics work never slows down chat data.
    - **Least privilege.** Each side has access only to its own data.

    It's built like the chat server: `core`'s `TcpServer` on its own port, the same protocol, and the same module pattern, with modules for admin auth, metrics and load tests. HTTP was rejected because it would mean a second protocol, and the dashboard would stop using `core`.
  - **Two databases.** The chat database (Postgres) holds users, sessions, conversations and messages. The telemetry database (Postgres with TimescaleDB) holds admin accounts, admin sessions, the metrics history and load test runs. Admins log in on a Slate login screen, built last; the first admin is seeded at telemetry server start.
  - **Redis as the metrics store.** Live metrics are "latest value wins" data, so they are stored by key, not queued. Each link uses the direction that fits it:
    - **Chat instances push.** Each instance keeps its counters in memory and writes an aggregate snapshot to Redis about once a second, next to its heartbeat. It never waits for anyone and never connects to the telemetry side.
    - **The telemetry server pulls.** About once a second it reads every live instance's snapshot: one consistent picture, and nothing lost if it restarts. It finds instances through the heartbeats, so it never needs their addresses. Commands for one instance go on that instance's Redis channel.
    - **Live data is pushed to the dashboard,** which subscribes once and gets totals plus a breakdown per instance. History is request and response, by time range.
    - **A crashed instance drops out** through the stale-heartbeat rule. The dashboard never depends on a chat instance staying up.
    - RabbitMQ would deliver snapshots as messages that the dashboard would have to reassemble. Kafka is a log built for storing and replaying events, not for keeping the latest value per instance. History has its own store, below.
  - **Metrics: our own pipeline, shaped like OpenTelemetry.** OpenTelemetry is the industry standard, and using it fully would mean its C++ SDK sending to an OpenTelemetry Collector, usually with Prometheus for history.

    | | Own pipeline (chosen) | Full OpenTelemetry |
    |---|---|---|
    | Transport | snapshots in Redis, pulled by the telemetry server | SDK sending to a Collector |
    | History | TimescaleDB | usually Prometheus |
    | New dependencies / services | none | a heavy SDK (Protobuf, gRPC or curl), the Collector and Prometheus |
    | Own work shown | counting, snapshots, aggregation, histogram merging, history, live push | mostly library calls and configuration |
    | Fit for Epic engine / tools roles | close: they build their own instrumentation (Unreal Insights has its own trace system) | weaker |
    | Standard | follows its data model and naming | is the standard, best for backend and infrastructure roles |

    The decision is our own pipeline, modelled on OpenTelemetry. It shows more of the systems work, fits how Epic's tools teams work, and keeps the standard's shape without its cost. It adds no new app:
    - **A small metrics library** in `telemetry/protocol`: `Counter`, `Gauge` and `Histogram`, each with a name and attributes (instance id, route), held in a registry that the chat server turns into its snapshot each second.
    - **Histograms with buckets** for p50 / p95 / p99. A histogram keeps how many measurements fell in each fixed range, not the measurements themselves, so the snapshot holds a few numbers however much traffic there was:

      | ≤1 ms | ≤5 ms | ≤10 ms | ≤50 ms | ≤100 ms | >100 ms |
      |---|---|---|---|---|---|
      | 700 | 200 | 60 | 30 | 8 | 2 |

      To read p95, add the counts from the fastest bucket until the total passes 95% (950 of 1000): 700, 900, 960. That happens in the ≤10 ms bucket, so p95 ≈ 10 ms. The result is an estimate, and finer buckets make it more precise. Every instance uses the same bucket edges, fixed in the metrics library, so the counts can be summed.
    - **Histogram merging in the telemetry server.** Percentiles can't be averaged across instances, so the bucket counts of every instance are summed first and the percentile is computed from the merged histogram, as OpenTelemetry and Prometheus do. For example:

      | | ≤1 ms | ≤5 ms | … | p95 |
      |---|---|---|---|---|
      | A (10,000 messages) | 7000 | 2600 | … | ≤5 ms |
      | B (10 messages) | 0 | 1 | … | >100 ms |
      | A + B | 7000 | 2601 | … | ≤5 ms |

      Averaging the two p95s would give about 50 ms, which is wrong because almost all traffic was fast. Summing the buckets weights each instance by its traffic.
    - **OpenTelemetry-style names** such as `chat.messages.sent` and `rpc.server.duration`.

    An OpenTelemetry exporter can be added later as an adapter in the telemetry server.
  - **History in TimescaleDB.** History is what makes the dashboard a tool rather than a monitor: pick a time range, zoom in on a spike, compare instances, measure before and after a change.
    - TimescaleDB is a Postgres extension, so it needs no new server. The telemetry server appends the snapshots it reads to a time-partitioned table in the telemetry database, with per-minute and per-hour rollups, compression and retention handled by Timescale.
    - Redis holds the live view and Timescale holds the history.
    - Prometheus was rejected: it is another server, it pulls from each instance while ours push, and Grafana would overlap the dashboard.
  - **A load generator, controlled from the dashboard.** Without traffic every chart is a flat line. Load-testing tools speak HTTP or WebSocket, not this protocol, so it's built in C++ on `core`. It starts N fake clients that log in, open conversations and send messages at a set rate, against several instances.
    - **An agent.** It connects to the telemetry server, registers, and waits for commands. Its fake users connect to the chat servers like ordinary clients.
    - **Why a separate program, not part of the telemetry server:**
      - **Honest measurements.** Generating load is heavy, and inside the telemetry server it would slow down the monitoring, so you couldn't tell whether the chat servers or the tool itself was struggling.
      - **Monitoring survives a broken test.** If a run crashes the generator, the telemetry server keeps running, which is exactly when it's needed.
      - **Scale and realism.** Several agents on several machines can add their load together, sending traffic across a real network.
      - **Clean production.** The telemetry server can run next to production; the load generator never does.

      The cost is one more program and a small agent link.
    - **A load test screen** sets users, message rate and ramp-up, starts, changes and stops runs, and has chaos buttons (mass disconnect, slow clients, stop an instance). The telemetry server checks the admin and relays commands. "Stop an instance" goes on that instance's Redis channel.
    - **Several agents** can register from several machines, and the load is split across them.
    - **Runs are recorded,** so every chart shows them as bands on its timeline and runs can be compared.
    - **Safety:** admin only, a hard cap on users and rate, and load test accounts only in a test setup.
    - **Built in two steps:** first from the command line with its settings in one config struct, then the same config sent by the telemetry server.
    - **A data-oriented simulation loop.** Thousands of full client objects would make the agent hit its limit before the servers do. Instead, one event loop holds every connection, the fake users are a contiguous array of small structs, and one schedule sorted by next send time means each tick touches only the users who are due. Its throughput, in sends per second per core, shows on the dashboard. The agent link, config and status stay in the usual layered style.
  - **Order inside the project.**
    1. The telemetry server, with its admin guard in place but open, listening on localhost only.
    2. The Overview, Instances and Routes screens.
    3. The load generator: command line first, then the load test screen.
    4. History with a zoomable timeline.
    5. Admin login.
  - **Login comes last.** Nothing needs protecting while the telemetry server runs on one machine and shows aggregate numbers.
    - Every dashboard route goes through a `RequireAdmin` middleware from the start, letting everything through at first, so adding auth means filling in one middleware.
    - Until then the server listens on localhost only.
    - The dashboard opens on Overview, and login later becomes a screen before it.
    - Login must be done before the load test screen controls anything beyond that one machine.
  - **Screens.** Version 1 is Overview, Instances and Routes. Load test comes with the load generator, and Errors, Connections and Storage come with history. Every screen shares one time range (live, 15 min, 1 h, 24 h or custom), with zoom and scrub on the charts.
    - **Overview:** headline numbers (instances, connections, signed-in users, messages and requests per second, error rate, p95 latency) and two charts with one line per instance.
    - **Instances:** status, heartbeat age, uptime, load and latency per instance.
    - **Routes:** calls per second, p50 / p95 / p99 latency and error rate per socket event.
    - **Errors:** counts by code over time, per route.
    - **Connections:** connects and disconnects, normal closes versus heartbeat timeouts, bytes in and out, the largest write buffer.
    - **Storage:** latency per repository method on Postgres and Redis, plus fan-out publishes and how many instances each event reaches.
    - **Load test:** registered agents, run settings, start and stop, chaos buttons and the agents' status.
  - **What the server measures, each in one place:** route timing and errors where routes are dispatched, transport counters in `TcpServer`, timing around repository calls, and fan-out counters.
  - **Aggregate data only.** Counts, rates and latencies. No message text, names or user ids ever reach the dashboard.

**How it runs and how it's shown:**
  - **One command locally.** A Docker Compose file starts Postgres with both databases, Redis, three chat-server instances, the telemetry server and a load agent. It begins with the Postgres and multi-instance work, where several services have to run together anyway.
  - **Configuration per environment.** Every program reads its ports, database and Redis addresses, listen address, load caps and whether load-test accounts are allowed from config or environment variables. Local and test are two config files; production is described here rather than run.
  - **A demo video.** Building the dashboard needs Unreal from source, so a two-minute recording shows it working: load ramping up, an instance killed, the slow route found, the timeline rewound. A packaged macOS build of the dashboard may come with it.
  - **No Kubernetes or cloud pipelines.** They would add a lot of work and show little about the C++.

**How it builds:**
  - **Unreal's build tool, driven from CMake.** Slate programs are built by UnrealBuildTool, not CMake, and it expects them inside the engine's `Engine/Source/Programs/`. A symlink makes `telemetry/dashboard/` appear there.
  - **An optional engine path.** `cmake .. -DUE_ROOT=/path/to/UnrealEngine` adds a `Dashboard` target. It recreates the symlink, builds `Core` first, then runs the engine's `Build.sh ChatDashboard`. The paths to `core` reach the dashboard's `Build.cs` as environment variables.
  - **Not part of the normal build.** It's not in `ALL`, so `make` doesn't wait on Unreal. Run `make Dashboard`. Without `UE_ROOT` the target doesn't exist and the rest of the repo builds without Unreal.
  - **The engine version is pinned by a check, not a submodule.** CMake reads the engine's `Build.version` and stops with an error if it isn't the supported version. The UnrealEngine repository is private, so a submodule would fail to clone for anyone without Epic access.
  - **An engine built from source.** The Epic Games Launcher's prebuilt engine can't build standalone programs. Only the `ChatDashboard` target is built, never the editor, which keeps the build much smaller than a full engine build.
  - **Set up the engine early.** The build itself is short; the setup around it is what takes time: GitHub access to Epic's repository, the clone, the dependency download and a full Xcode install. It runs in the background during the chat server work, and ends with building one of the engine's own programs to prove the toolchain works before any dashboard code exists.
  - **`core` in Unreal.** It's linked as a third-party module wrapping `libCore.a`. The module turns exceptions on (`bEnableExceptions = true`), because `core` throws and Unreal modules have exceptions off by default.

**Splitting `core` first:**
  - **One library per subfolder.** `core` stays a toolset, graphics included, and a GLFW `Window` class is coming. So it gets subfolders that each build their own library: `base` (`Core`, plain C++ plus nlohmann_json) and `graphics` (`CoreGraphics`: `Texture`, `Window`).
  - **The rule.** A file leaves `base` only if it needs a library `base` doesn't have. That's why `Layer`, `LayerStack` and the observer stay in `base`.
  - **Protocols leave `core`.** Today `core` mixes the generic toolkit with everything chat specific. With five apps, that would make the dashboard link chat models it must never use. So each protocol becomes its own library, outside `core` and next to the apps of its system (`chat/protocol/`, `telemetry/protocol/`), so dependencies only point one way: `core` ← each system's protocol ← its apps.
    - **`chat/protocol`** (`ChatProtocol`) takes the event names (renamed `ChatEventName`), the payload structs, serializers, deserializers, models, views and the chat JSON helpers.
    - **`telemetry/protocol`** (`TelemetryProtocol`) holds `TelemetryEventName`, the snapshot, the metrics views and the agent commands.
    - **`core` keeps the toolkit:** sockets, framing, `Json`, log, observer, utils and layers.
    - **Includes get the protocol name,** as in `"chat/models/User.h"`, since both protocols have `models/` and `views/`.
  - **TCP classes templated on the event enum.** `TcpServer<ChatEventName>` keeps today's compile-time safety: a chat route can't be registered on the telemetry server. Each enum declares `ERROR` first. `PING` / `PONG` aren't in any app enum: they are frame types of the transport envelope, see "The connection heartbeat lives in the TCP classes".
  - **Who links what:**

    | App | Links |
    |---|---|
    | chat-server | `Core`, `ChatProtocol`, `TelemetryProtocol` (writes snapshots) |
    | chat-client | `Core`, `CoreGraphics`, `ChatProtocol` |
    | telemetry-server | `Core`, `TelemetryProtocol` |
    | dashboard | `Core`, `TelemetryProtocol` |
    | load-generator | `Core`, `ChatProtocol`, `TelemetryProtocol` (agent link) |

    The dashboard contains no chat message or user model, so it can't decode chat data: "aggregate only" is enforced by the build.
  - **The repo is grouped by system at the same time, with one-word folders.** With two servers, a bare `server/` would be ambiguous:

    ```
    core/        toolkit (base, graphics)
    gui/         ImGui wrapper
    chat/        protocol/  server/  client/
    telemetry/   protocol/  server/  dashboard/
    loadgen/     load generator, uses both protocols
    ```

    - **Why grouped.** C++ has no official folder convention (Boost and Google use snake_case, Unreal and LLVM use PascalCase, and kebab-case is mostly a web habit). Grouping keeps every name one word, reads naturally (`chat/server`), and keeps each protocol with its system.
    - **CMake targets keep PascalCase** (`ChatServer`, `ChatProtocol`, `TelemetryServer`, `LoadGenerator`), and Unreal's PascalCase applies inside `telemetry/dashboard`.
    - **Done with `git mv` during the core split,** so the build files are reorganised once.
  - **Not decided yet.** Whether `PageView` stays in `core` (it's generic), and whether `SocketErrorCode` splits into transport codes and per-protocol codes like the event names.
  - **Not decided yet.** Whether `TcpServer`, which needs epoll-shim on macOS, gets its own `server` library.

## Product direction (if Chatwell is released)

Chatwell doesn't try to match Slack feature for feature: threads, bots and integrations would cost a lot of time and wouldn't set it apart. Its edge is that it's a native C++ app. Slack and Discord ship a bundled Chromium (Electron), while Chatwell draws with ImGui straight on the GPU, so it's small, starts fast and uses little CPU when idle. The target audience that makes this an advantage is **game teams**: a lightweight native chat, and later voice, that stays out of the way while the game or the editor is running. Nothing here is scheduled; the ideas are in `NEXT_STEPS.txt` under "PRODUCT DIRECTION".

- **Unreal Editor plugin (first pick).** The same protocol and server, with the chat as a dockable Slate panel inside the editor. No Electron app can do this. It reuses `chat/protocol`, the server and the Slate work from the dashboard.
- **Game-aware presence.** A status like "In Unreal Editor", "Playtesting build 412" or "Compiling", detected locally or pushed by the editor plugin. Notifications are held back while someone is in a full-screen game or a playtest.
- **Rich links to build and crash data.** A pasted crash report, build id or asset path becomes a card: callstack preview, build status, a button that opens the asset in the editor. The server decides what a link means and the client only draws the card (thin client).
- **Low-latency voice for playtests.** The parked UDP voice plan, plus push-to-talk that works while a game has focus and low enough CPU use not to hurt the frame rate.
- **Self-hosting as one binary.** Studios with unreleased projects often can't put their chat on someone else's cloud. A single server binary with Postgres, behind the repository interfaces that already exist, makes this easy.

## Known gaps

- The write buffers have no cap: a peer that never reads makes them grow without limit.
- Group conversations exist on the server (up to 9 users) but the client can only start one-on-one conversations, one search result at a time. If participants can ever leave, the client's sender lookup needs a null check (a former participant's old messages would point to a missing user).
- Expired and orphaned sessions are never deleted from the repository.
- The in-memory repositories have no locks (plain vectors). Each one needs a mutex before the server goes multithreaded.
- The client doesn't notice when the server drops it. The heartbeat closes silent connections on the server (a sleeping laptop goes offline within about 90 s), but a client that was dropped, or whose server restarted, has no "disconnected" state and doesn't reconnect. Parked: detect a dead connection (no `PONG` after a `PING`), reconnect with backoff, re-authenticate with the stored session and reload the client's state.
- Presence is per process: first and last socket are counted in one `TcpServer`'s `m_userClientSocketsMap`. With several instances it needs shared presence (the instances holding each user, the first/last check done atomically, instance heartbeats for crash cleanup, targeted cross-instance fan-out), planned in Redis. Postgres repositories come first, since in-memory data differs per instance.

See `NEXT_STEPS.txt`.
