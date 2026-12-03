
#include <iostream>
#include <string>

#include "network_common.hpp"

int main()
{
    if (!networkStartup())
    {
        std::cout << "Network startup failed\n";
        return 1;
    }

    socket_t sock = socket(AF_INET, SOCK_DGRAM, 0);

    if (sock == INVALID_SOCKET)
    {
        std::cout << "Socket creation failed\n";
        networkCleanup();
        return 1;
    }

    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(12345);
    serverAddress.sin_addr.s_addr = inet_addr("127.0.0.1");

    std::cout << "Connecting to server...\n";

    std::string join = "JOIN";

    sendto(sock, join.c_str(),
           static_cast<netsize_t>(join.size()), 0,
           reinterpret_cast<sockaddr*>(&serverAddress),
           sizeof(serverAddress));

    char buffer[256];

    while (true)
    {
        int bytes = recvfrom(
            sock, buffer, sizeof(buffer) - 1, 0,
            nullptr, nullptr
        );

        if (bytes <= 0)
            break;

        buffer[bytes] = '\0';
        std::string message(buffer);

        if (message.rfind("WAIT|", 0) == 0)
        {
            std::cout << message.substr(5) << '\n';
            continue;
        }

        if (message.rfind("REJECT|", 0) == 0)
        {
            std::cout << message.substr(7) << '\n';
            break;
        }

        if (message.rfind("ERROR|", 0) == 0)
        {
            std::cout << "Error: " << message.substr(6) << '\n';
            continue;
        }

        if (message.rfind("STATE|", 0) != 0)
            continue;

        std::string parts[6];
        size_t start = 0;
        bool valid = true;

        for (int i = 0; i < 5; i++)
        {
            size_t separator = message.find('|', start);

            if (separator == std::string::npos)
            {
                valid = false;
                break;
            }

            parts[i] = message.substr(start, separator - start);
            start = separator + 1;
        }

        if (!valid)
            continue;

        parts[5] = message.substr(start);

        if (parts[4].size() != 9)
            continue;

        int myPlayer = std::stoi(parts[1]);
        int turn = std::stoi(parts[2]);

        std::cout << "\nYou are player " << myPlayer
                  << " (" << (myPlayer == 1 ? 'X' : 'O') << ")\n\n";

        std::cout << " " << parts[4][0] << " | "
                  << parts[4][1] << " | " << parts[4][2] << '\n';

        std::cout << "---+---+---\n";

        std::cout << " " << parts[4][3] << " | "
                  << parts[4][4] << " | " << parts[4][5] << '\n';

        std::cout << "---+---+---\n";

        std::cout << " " << parts[4][6] << " | "
                  << parts[4][7] << " | " << parts[4][8] << '\n';

        std::cout << "\n" << parts[5] << '\n';

        if (parts[3] == "WIN" || parts[3] == "DRAW")
        {
            std::cout << "Game over!\n";
            break;
        }

        if (turn == myPlayer)
        {
            std::cout << "Your turn. Enter cell (1-9): ";

            std::string input;
            std::getline(std::cin, input);

            if (input == ".exit")
                break;

            std::string move = "MOVE " + input;

            sendto(sock, move.c_str(),
                   static_cast<netsize_t>(move.size()), 0,
                   reinterpret_cast<sockaddr*>(&serverAddress),
                   sizeof(serverAddress));
        }
        else
        {
            std::cout << "Waiting for opponent...\n";
        }
    }

    closeSocket(sock);
    networkCleanup();

    return 0;
}
