#include <network_common.hpp>
#include <polling.hpp>
#include <iostream>
#include <string>

int main()
{
    networkStartup();

    socket_t sock = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(12345);
    address.sin_addr.s_addr = inet_addr("127.0.0.1");

    std::string ip;
    std::cout << "Enter server IP: ";
    std::cin >> ip;
    std::cin.ignore();
    address.sin_addr.s_addr = inet_addr(ip.c_str());

    if (connect(sock, (sockaddr*)&address, sizeof(address)) < 0)
    {
        std::cout << "Connection failed\n";
        closeSocket(sock);
        networkCleanup();
        return 1;
    }

    std::string name;
    std::cout << "Enter your name: ";
    std::getline(std::cin, name);
    send(sock, name.c_str(), (int)name.size(), 0);

    std::cout << "Write messages (.exit to quit):\n";
    std::string line;
    char buffer[1024];

    while (std::getline(std::cin, line))
    {
        if (line == ".exit") break;

        line += "\n";
        send(sock, line.c_str(), (int)line.size(), 0);

        pollfd_t pfd{sock, POLLIN, 0};
        if (poll(&pfd, 1, 100) > 0 && (pfd.revents & POLLIN))
        {
            int bytes = recv(sock, buffer, sizeof(buffer), 0);
            if (bytes > 0)
            {
                std::cout.write(buffer, bytes);
                std::cout << std::endl;
            }
        }
    }

    closeSocket(sock);
    networkCleanup();
}
