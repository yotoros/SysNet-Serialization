#include <iostream>
#include "tcp_socket.hpp"

int main()
{
    networkStartup();

    TcpClient client;

    client.connectTo("127.0.0.1", 12345);

    std::string message;
    std::cout << "Enter message: ";
    std::getline(std::cin, message);

    client.sendData(message);

    std::cout << "Server: " << client.receiveData() << '\n';

    networkCleanup();
    return 0;
}
