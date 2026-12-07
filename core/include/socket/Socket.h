#pragma once

#include <sys/socket.h>

/**
 * NOTES:
 *  - A socket here is the int the OS hands out (its file descriptor)
 *  - What socket() and accept() return on failure
 *  - Also marks a closed or unset socket
 */
constexpr int NO_SOCKET = -1;

/**
 * NOTES:
 * 	- Sending a peer that is gone must return an error instead of killing the process (SIGPIPE)
 * 	- Linux has MSG_NOSIGNAL per send()
 * 	- MacOS has SO_NOSIGPIPE per socket (see DisableSocketSigPipe())
 */
#ifdef MSG_NOSIGNAL
constexpr int SOCKET_SEND_FLAGS = MSG_NOSIGNAL;
#else
constexpr int SOCKET_SEND_FLAGS = 0;
#endif

// NOTE: Adds O_NONBLOCK to the flags already set (returns false when fcntl fails)
[[nodiscard]] bool SetSocketNonBlocking(int socket);
/**
 * NOTES:
 *  - MacOS only (SO_NOSIGPIPE)
 *  - Nothing to do on Linux where SOCKET_SEND_FLAGS covers it
 */
[[nodiscard]] bool DisableSocketSigPipe(int socket);