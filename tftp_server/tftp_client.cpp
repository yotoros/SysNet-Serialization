
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <fstream>
#include <string>
#include <cstdint>

#pragma comment(lib, "ws2_32.lib")

int main()
{
    std::string filename;

    std::cout << "Enter filename: ";
    std::cin >> filename;

    std::ifstream file(filename, std::ios::binary);

    if (!file)
    {
        std::cout << "Cannot open file\n";
        return 1;
    }

    WSADATA wsa{};
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
        return 1;

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);

    if (sock == INVALID_SOCKET)
    {
        WSACleanup();
        return 1;
    }

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(6969);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    std::string request;
    request.push_back(0);
    request.push_back(2);
    request += filename;
    request.push_back(0);
    request += "octet";
    request.push_back(0);

    sendto(sock, request.data(), static_cast<int>(request.size()), 0,
        reinterpret_cast<sockaddr*>(&server), sizeof(server));

    char response[516];
    int serverSize = sizeof(server);

    int received = recvfrom(sock, response, sizeof(response), 0,
        reinterpret_cast<sockaddr*>(&server), &serverSize);

    if (received != 4 || response[1] != 4 || response[2] != 0 || response[3] != 0)
    {
        std::cout << "ACK 0 was not received\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    std::cout << "ACK 0 received\n";

    uint16_t block = 1;
    char data[516];

    while (true)
    {
        file.read(data + 4, 512);
        int count = static_cast<int>(file.gcount());

        data[0] = 0;
        data[1] = 3;
        data[2] = static_cast<char>(block >> 8);
        data[3] = static_cast<char>(block & 255);

        sendto(sock, data, count + 4, 0,
            reinterpret_cast<sockaddr*>(&server), sizeof(server));

        received = recvfrom(sock, response, sizeof(response), 0,
            reinterpret_cast<sockaddr*>(&server), &serverSize);

        if (received != 4 || response[1] != 4 ||
            static_cast<unsigned char>(response[2]) != (block >> 8) ||
            static_cast<unsigned char>(response[3]) != (block & 255))
        {
            std::cout << "Incorrect ACK\n";
            break;
        }

        std::cout << "ACK " << block << " received\n";

        if (count < 512)
        {
            std::cout << "File sent successfully!\n";
            break;
        }

        ++block;
    }

    file.close();
    closesocket(sock);
    WSACleanup();

    return 0;
}
