#include <network_common.hpp>
#include <iostream>
#include <string>
#include <vector>
#include <thread>
#include <mutex>
#include <algorithm>

std::vector<socket_t> clients;
std::mutex clientsMutex;
std::mutex outputMutex;

void HandleClient(socket_t client, std::string name)
{
    char buffer[1024];

    while (true)
    {
        int bytes = recv(client, buffer, sizeof(buffer), 0);
        if (bytes <= 0) break;

        {
            std::lock_guard<std::mutex> lock(outputMutex);
            std::cout << name << ": ";
            std::cout.write(buffer, bytes);
            std::cout << std::endl;
        }

        std::lock_guard<std::mutex> lock(clientsMutex);
        for (socket_t other : clients)
        {
            if (other != client)
                send(other, buffer, bytes, 0);
        }
    }

    {
        std::lock_guard<std::mutex> lock(clientsMutex);
        clients.erase(std::remove(clients.begin(), clients.end(), client), clients.end());
    }

    closeSocket(client);
}

int main()
{
    networkStartup();

    socket_t server = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(12345);
    address.sin_addr.s_addr = inet_addr("127.0.0.1");

    bind(server, (sockaddr*)&address, sizeof(address));
    listen(server, SOMAXCONN);

    std::cout << "Server started on 127.0.0.1:12345\n";

    while (true)
    {
        sockaddr_in clientAddress{};
        address_length_t length = sizeof(clientAddress);
        socket_t client = accept(server, (sockaddr*)&clientAddress, &length);
        if (client == INVALID_SOCKET) continue;

        char nameBuffer[128]{};
        int bytes = recv(client, nameBuffer, sizeof(nameBuffer), 0);
        if (bytes <= 0)
        {
            closeSocket(client);
            continue;
        }

        std::string name(nameBuffer, bytes);

        {
            std::lock_guard<std::mutex> lock(clientsMutex);
            clients.push_back(client);
        }

        std::cout << name << " connected\n";
        std::thread(HandleClient, client, name).detach();
    }

    closeSocket(server);
    networkCleanup();
}
