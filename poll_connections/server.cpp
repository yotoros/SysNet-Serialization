#include <network_common.hpp>
#include <polling.hpp>
#include <iostream>
#include <vector>
#include <string>
#include <algorithm>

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

    std::vector<pollfd_t> sockets;
    sockets.push_back({server, POLLIN, 0});

    std::cout << "Polling server started on 127.0.0.1:12345\n";

    while (true)
    {
        int result = poll(sockets.data(), (unsigned long)sockets.size(), -1);
        if (result <= 0) continue;

        for (size_t i = 0; i < sockets.size();)
        {
            if (!(sockets[i].revents & (POLLIN | POLLHUP | POLLERR)))
            {
                ++i;
                continue;
            }

            if (i == 0)
            {
                sockaddr_in clientAddress{};
                address_length_t length = sizeof(clientAddress);
                socket_t client = accept(server, (sockaddr*)&clientAddress, &length);
                if (client != INVALID_SOCKET)
                {
                    char name[128]{};
                    int bytes = recv(client, name, sizeof(name), 0);
                    if (bytes > 0)
                    {
                        std::cout << std::string(name, bytes) << " connected\n";
                        sockets.push_back({client, POLLIN, 0});
                    }
                    else closeSocket(client);
                }
                ++i;
            }
            else
            {
                char buffer[1024];
                int bytes = recv(sockets[i].fd, buffer, sizeof(buffer), 0);

                if (bytes <= 0)
                {
                    closeSocket(sockets[i].fd);
                    sockets.erase(sockets.begin() + i);
                    continue;
                }

                std::cout.write(buffer, bytes);
                std::cout << std::endl;

                for (size_t j = 1; j < sockets.size(); ++j)
                    if (j != i)
                        send(sockets[j].fd, buffer, bytes, 0);

                ++i;
            }
        }
    }
}
