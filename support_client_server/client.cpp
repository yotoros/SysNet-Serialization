#include <iostream>
#include <string>
#include <sstream>
#include <iomanip>
#include <network_common.hpp>

int main()
{
    networkStartup();

    std::string name, problem;
    int priority;
    double hours;

    std::cout << "Name: ";
    std::getline(std::cin, name);

    std::cout << "Problem: ";
    std::getline(std::cin, problem);

    std::cout << "Priority: ";
    std::cin >> priority;

    std::cout << "Solution time (hours): ";
    std::cin >> hours;

    std::ostringstream data;
    data << std::quoted(name) << " "
         << std::quoted(problem) << " "
         << priority << " " << hours << "\n";

    socket_t sock = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(12345);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    connect(sock, (sockaddr*)&server, sizeof(server));

    std::string message = data.str();
    send(sock, message.c_str(), static_cast<netsize_t>(message.size()), 0);

    std::cout << "Request sent!\n";

    closeSocket(sock);
    networkCleanup();
    return 0;
}
