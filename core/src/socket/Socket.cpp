#include "socket/Socket.h"

#include <fcntl.h>

bool SetSocketNonBlocking(int socket)
{
    const int flags = fcntl(socket, F_GETFL, 0);
    if (flags == -1)
    {
        return false;
    }

    const int setFlagsResult = fcntl(socket, F_SETFL, flags | O_NONBLOCK);

    return setFlagsResult != -1;
}

bool DisableSocketSigPipe(int socket)
{
    #ifdef SO_NOSIGPIPE
        const int noSigPipe = 1;
        const int setOptionResult = setsockopt(socket, SOL_SOCKET, SO_NOSIGPIPE, &noSigPipe, sizeof(noSigPipe));

        return setOptionResult != -1;
    #else
        return true;
    #endif
}
