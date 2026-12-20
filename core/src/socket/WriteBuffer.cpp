#include "socket/WriteBuffer.h"

#include "socket/Socket.h"

#include <cerrno>
#include <cstddef>
#include <sys/socket.h>

// **********
// * PUBLIC *
// **********
void WriteBuffer::Append(const std::string& bytes)
{
	m_bytes += bytes;
}

void WriteBuffer::Clear()
{
	m_bytes.clear();
}

bool WriteBuffer::IsEmpty() const
{
	return m_bytes.empty();
}

bool WriteBuffer::Send(int socket)
{
	// NOTE: How many bytes of write buffer have been sent so far
	std::size_t sentSize = 0;
	while (sentSize < m_bytes.size())
	{
		// NOTE: SOCKET_SEND_FLAGS so sending to a client that is gone returns an error instead of killing the server (SIGPIPE)
		const std::size_t size = m_bytes.size() - sentSize;
		const ssize_t sendResult = send(socket, m_bytes.data() + sentSize, size, SOCKET_SEND_FLAGS);

		// Sends the rest of the bytes that did not go out
		if (sendResult > 0)
		{
			sentSize += sendResult;
			continue;
		}

		// Tries again because it was interrupted by a signal before sending anything
		if (sendResult == -1 && errno == EINTR)
		{
			continue;
		}

		/**
		 * NOTES:
		 * 	- Socket is full (EAGAIN) or still connecting (ENOTCONN on MacOS, EAGAIN on Linux)
		 * 	- The rest waits here and the next Send() tries again (server: onEPOLLOUT, client: next frame)
		 */
		if (sendResult == -1 && (errno == EAGAIN || errno == EWOULDBLOCK || errno == ENOTCONN))
		{
			break;
		}

		/**
		 * NOTES:
		 * 	- Real error so the peer is gone (EPIPE, ECONNRESET)
		 * 	- Nothing erased (the caller decides)
		 */
		return false;
	}

	// NOTE: Removes what was sent in one erase just like ExtractFrames() from Framer
	m_bytes.erase(0, sentSize);

	return true;
}
