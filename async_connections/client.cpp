#include <network_common.hpp>
#include <iostream>
#include <string>
#include <thread>
#include <atomic>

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

    std::atomic_bool running = true;

    std::thread receiver([&]()
    {
        char buffer[1024];
        while (running)
        {
            int bytes = recv(sock, buffer, sizeof(buffer), 0);
            if (bytes <= 0) break;
            std::cout << "\n";
            std::cout.write(buffer, bytes);
            std::cout << "\n";
        }
        running = false;
    });

    std::cout << "Write messages (.exit to quit):\n";
    std::string line;
    while (running && std::getline(std::cin, line))
    {
        if (line == ".exit") break;
        line += "\n";
        if (send(sock, line.c_str(), (int)line.size(), 0) <= 0) break;
    }

    running = false;
    shutdown(sock, SD_BOTH);
    receiver.join();
    closeSocket(sock);
    networkCleanup();
}
