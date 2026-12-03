#include <iostream>
#include "tcp_socket.hpp"

int main()
{
    networkStartup();

    TcpServer server;

    server.startServer(12345);
    std::cout << "Server started\n";

    while (true)
    {
        server.acceptConnection();

        std::string message = server.receiveData();
        std::cout << "Client: " << message << '\n';

        server.sendData("Message received!");

    }

    networkCleanup();
    return 0;
}
