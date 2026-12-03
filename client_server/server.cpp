
#include <iostream>
#include <string>
#include <cstring>
#include <cstdlib>

#include "network_common.hpp"

bool sameAddress(const sockaddr_in& a, const sockaddr_in& b)
{
    return a.sin_addr.s_addr == b.sin_addr.s_addr &&
           a.sin_port == b.sin_port;
}

void sendMessage(socket_t sock, const sockaddr_in& address,
                 const std::string& message)
{
    sendto(sock, message.c_str(),
           static_cast<netsize_t>(message.size()), 0,
           reinterpret_cast<const sockaddr*>(&address),
           sizeof(address));
}

bool checkWin(const char board[9], char symbol)
{
    const int lines[8][3] = {
        {0, 1, 2}, {3, 4, 5}, {6, 7, 8},
        {0, 3, 6}, {1, 4, 7}, {2, 5, 8},
        {0, 4, 8}, {2, 4, 6}
    };

    for (const auto& line : lines)
    {
        if (board[line[0]] == symbol &&
            board[line[1]] == symbol &&
            board[line[2]] == symbol)
            return true;
    }

    return false;
}

void sendState(socket_t sock, const sockaddr_in players[2],
               const char board[9], int turn,
               const std::string& status,
               const std::string& info)
{
    for (int i = 0; i < 2; i++)
    {
        std::string message =
            "STATE|" + std::to_string(i + 1) + "|" +
            std::to_string(turn) + "|" + status + "|" +
            std::string(board, 9) + "|" + info;

        sendMessage(sock, players[i], message);
    }
}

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
    serverAddress.sin_addr.s_addr = INADDR_ANY;

    if (bind(sock, reinterpret_cast<sockaddr*>(&serverAddress),
             sizeof(serverAddress)) == -1)
    {
        std::cout << "Bind failed\n";
        closeSocket(sock);
        networkCleanup();
        return 1;
    }

    std::cout << "Server started on port 12345\n";
    std::cout << "Waiting for players...\n";

    sockaddr_in players[2]{};
    bool connected[2] = {false, false};

    char board[9] = {'1','2','3','4','5','6','7','8','9'};

    int turn = 1;
    bool gameOver = false;

    char buffer[256];

    while (!gameOver)
    {
        sockaddr_in sender{};
        address_length_t senderLength = sizeof(sender);

        int bytes = recvfrom(
            sock, buffer, sizeof(buffer) - 1, 0,
            reinterpret_cast<sockaddr*>(&sender),
            &senderLength
        );

        if (bytes <= 0)
            continue;

        buffer[bytes] = '\0';
        std::string message(buffer);

        int player = -1;

        for (int i = 0; i < 2; i++)
        {
            if (connected[i] && sameAddress(players[i], sender))
            {
                player = i;
                break;
            }
        }

        if (player == -1)
        {
            if (message != "JOIN")
                continue;

            if (!connected[0])
                player = 0;
            else if (!connected[1])
                player = 1;
            else
            {
                sendMessage(sock, sender, "REJECT|Server is full");
                continue;
            }

            players[player] = sender;
            connected[player] = true;

            std::cout << "Player " << player + 1 << " connected\n";

            if (player == 0)
            {
                sendMessage(sock, sender, "WAIT|Waiting for second player");
            }
            else
            {
                std::cout << "Game started!\n";
                sendState(sock, players, board, turn, "PLAY", "Game started");
            }

            continue;
        }

        if (!connected[0] || !connected[1])
            continue;

        if (message.size() != 6 ||
            message.substr(0, 5) != "MOVE " ||
            message[5] < '1' || message[5] > '9')
        {
            sendMessage(sock, sender, "ERROR|Enter a number from 1 to 9");
            continue;
        }

        int cell = message[5] - '0';

        if (player + 1 != turn)
        {
            sendMessage(sock, sender, "ERROR|It is not your turn");
            continue;
        }

        if (board[cell - 1] == 'X' || board[cell - 1] == 'O')
        {
            sendMessage(sock, sender, "ERROR|Cell is occupied");
            continue;
        }

        char symbol = (player == 0) ? 'X' : 'O';
        board[cell - 1] = symbol;

        std::string status = "PLAY";
        std::string info = "Game continues";

        if (checkWin(board, symbol))
        {
            status = "WIN";
            info = "Player " + std::to_string(player + 1) + " wins!";
            gameOver = true;
        }
        else
        {
            bool full = true;

            for (char c : board)
            {
                if (c != 'X' && c != 'O')
                    full = false;
            }

            if (full)
            {
                status = "DRAW";
                info = "Draw!";
                gameOver = true;
            }
        }

        if (!gameOver)
            turn = (turn == 1) ? 2 : 1;

        sendState(sock, players, board, turn, status, info);

        std::cout << "Player " << player + 1
                  << " moved to cell " << cell << '\n';
    }

    std::cout << "Game finished\n";

    closeSocket(sock);
    networkCleanup();

    return 0;
}
