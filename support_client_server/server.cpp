#include <iostream>
#include <string>
#include <sstream>
#include <iomanip>
#include <fstream>
#include <network_common.hpp>

int main()
{
    networkStartup();

    socket_t serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(12345);
    server.sin_addr.s_addr = INADDR_ANY;

    bind(serverSocket, (sockaddr*)&server, sizeof(server));
    listen(serverSocket, 5);

    std::cout << "Support server started!\n";

    while (true)
    {
        socket_t clientSocket = accept(serverSocket, nullptr, nullptr);

        std::string message;
        char symbol;

        while (recv(clientSocket, &symbol, 1, 0) > 0 && symbol != '\n')
            message += symbol;

        std::istringstream data(message);

        std::string name, problem;
        int priority;
        double hours;

        data >> std::quoted(name) >> std::quoted(problem)
             >> priority >> hours;

        std::cout << "\nNew request!\n";
        std::cout << "Name: " << name << '\n';
        std::cout << "Problem: " << problem << '\n';
        std::cout << "Priority: " << priority << '\n';
        std::cout << "Solution time: " << hours << " hours\n";

        std::ofstream file("requests.txt", std::ios::app);
        file << "Name: " << name << '\n';
        file << "Problem: " << problem << '\n';
        file << "Priority: " << priority << '\n';
        file << "Solution time: " << hours << " hours\n";
        file << "--------------------\n";

        closeSocket(clientSocket);
    }

    closeSocket(serverSocket);
    networkCleanup();
    return 0;
}
