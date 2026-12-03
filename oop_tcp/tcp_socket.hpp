#pragma once
#include <string>
#include <network_common.hpp>

class TcpSocket
{
private:
    socket_t sock = INVALID_SOCKET;

public:
    TcpSocket() = default;
    explicit TcpSocket(socket_t value) : sock(value) {}

    ~TcpSocket()
    {
        if (sock != INVALID_SOCKET)
            closeSocket(sock);
    }

    TcpSocket(const TcpSocket&) = delete;
    TcpSocket& operator=(const TcpSocket&) = delete;

    TcpSocket(TcpSocket&& other) noexcept
    {
        sock = other.sock;
        other.sock = INVALID_SOCKET;
    }

    TcpSocket& operator=(TcpSocket&& other) noexcept
    {
        if (this != &other)
        {
            if (sock != INVALID_SOCKET)
                closeSocket(sock);
            sock = other.sock;
            other.sock = INVALID_SOCKET;
        }
        return *this;
    }

    bool connectTo(const std::string& ip, int port)
    {
        sock = socket(AF_INET, SOCK_STREAM, 0);
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_port = htons(port);
        address.sin_addr.s_addr = inet_addr(ip.c_str());
        return connect(sock, (sockaddr*)&address, sizeof(address)) != -1;
    }

    bool startServer(int port)
    {
        sock = socket(AF_INET, SOCK_STREAM, 0);
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_port = htons(port);
        address.sin_addr.s_addr = INADDR_ANY;
        if (bind(sock, (sockaddr*)&address, sizeof(address)) == -1)
            return false;
        return listen(sock, 5) != -1;
    }

    TcpSocket acceptClient()
    {
        return TcpSocket(accept(sock, nullptr, nullptr));
    }

    bool sendData(const std::string& data)
    {
        std::string message = data + "\n";
        int sent = 0;
        while (sent < (int)message.size())
        {
            int result = send(sock, message.c_str() + sent,
                (netsize_t)(message.size() - sent), 0);
            if (result <= 0) return false;
            sent += result;
        }
        return true;
    }

    std::string receiveData()
    {
        std::string message;
        char symbol;
        while (recv(sock, &symbol, 1, 0) > 0 && symbol != '\n')
            message += symbol;
        return message;
    }
};

class TcpClient : private TcpSocket
{
public:
    using TcpSocket::connectTo;
    using TcpSocket::sendData;
    using TcpSocket::receiveData;
};

class TcpServer : private TcpSocket
{
private:
    TcpSocket client;

public:
    using TcpSocket::startServer;

    void acceptConnection()
    {
        client = acceptClient();
    }

    bool sendData(const std::string& data)
    {
        return client.sendData(data);
    }

    std::string receiveData()
    {
        return client.receiveData();
    }
};
