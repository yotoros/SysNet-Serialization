#pragma once

#ifndef NETWORK_POLLING_H
#define NETWORK_POLLING_H

#ifdef _WIN32

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif

#include <winsock2.h>
#include <ws2tcpip.h>

using pollfd_t = WSAPOLLFD;
using pollfd = WSAPOLLFD;

#ifndef POLLIN
#define POLLIN POLLRDNORM
#endif

#ifndef POLLNVAL
#define POLLNVAL 0x0004
#endif

inline int poll(pollfd_t* pfd, ULONG n, int timeout)
{
    return WSAPoll(pfd, n, timeout);
}

#else

#include <sys/poll.h>
using pollfd_t = struct pollfd;

#endif

#endif
