
#pragma once

#include <cstddef>

#ifdef _WIN32

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif

#include <winsock2.h>
#include <ws2tcpip.h>

using socket_t = SOCKET;
using netsize_t = int;
using address_length_t = int;

inline bool networkStartup()
{
    WSADATA data;
    return WSAStartup(MAKEWORD(2, 2), &data) == 0;
}

inline void networkCleanup()
{
    WSACleanup();
}

inline void closeSocket(socket_t sock)
{
    closesocket(sock);
}

#else

#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>

#define INVALID_SOCKET (-1)

using socket_t = int;
using netsize_t = size_t;
using address_length_t = socklen_t;

inline bool networkStartup()
{
    return true;
}

inline void networkCleanup()
{
}

inline void closeSocket(socket_t sock)
{
    close(sock);
}

#endif


