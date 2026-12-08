
// TFTP - Trivial FTP, описан в RFC 1350
// TFTP - бинарный, формат пакета:
//
// +--------------+--------------------------------+
// | OC (2 б. BE) |          DATA (514 б.)         |
// +--------------+--------------------------------+
//
// TFTP построен поверх протокола UDP и для него выделен основной порт 69.
// Команды посылаются вместе с данными:
// 0x0001 = RRQ (Read Request) - запрос на чтение (получение файла с удаленного ресурса)
// 0x0002 = WRQ (Write Request) - запрос на запись (передача файла на удаленный ресурс)
// 0x0003 = DATA - отправляемые данные файла
// 0x0004 = ACK (Acknowledged) - подтверждение получения данных
// 0x0005 = ERROR - пакет данных, хранящий ошибочное сообщение
//
// В зависимости от OC (operational code/opcode) формат данных в пакете меняется
// 1) Для RRQ/WRQ:
// +--------------+-----------------+----+-----------------+----+
// | OC (2 б. BE) | PATH (C-string) | \0 | MODE (C-string) | \0 | ...
// +--------------+-----------------+----+-----------------+----+
// 2) Для ERROR:
// +--------------+------------------+----+
// | OC (2 б. BE) | ERROR (C-string) | \0 |
// +--------------+------------------+----+
// 3) Для DATA:
// +--------------+--------------+---------------------------+
// | OC (2 б. BE) | PN (2 б. BE) | BYTES (512 б. или меньше) |
// +--------------+--------------+---------------------------+
//
// Здесь:
// PN (Packet Number) - номер пакета (число от 1 до 65535)
// BYTES: если пакет имеет размер меньше 512 байт (0-511), то файл кончился
// Вопрос? Каков максимальный размер может быть для переданного файла?
// 2^9 байт * 2^16 байт = 2^25 байт = 32 Мбайт
//
// 4) Для ACK
// +--------------+--------------+
// | OC (2 б. BE) | PN (2 б. BE) |
// +--------------+--------------+
//
// FTP - File Transfer (Transmission) Protocol (1971 г.), описан в RFC 959
// FTP - текстовый.
// FTP построен поверх протокола TCP.
// 1) Порт команд (порт TCP = 21, все в netascii)
//    - PWD/CWD    - показать и сменить директорию
//    - RETR/STOR  - получить и загрузить файл
//    - DELE       - удалить файл
//    - RNFR/RNTO  - переименовать файл
//    - ...
// 2) Порт данных (порт TCP = 20)

#include <network_common.hpp>
#include <polling.hpp>

#include <iostream>
#include <cstring>
#include <string>
#include <cstdint>
#include <cerrno>
#include <fstream>
#include <filesystem>

namespace TftpCode
{

using Type = uint16_t;

enum : Type
{
    RRQ = 0x0001,
    WRQ = 0x0002,
    DATA = 0x0003,
    ACK = 0x0004,
    TFTP_ERROR = 0x0005,
};

} // namespace TftpCode

#pragma pack(push, 1)
struct TftpPacket
{
    TftpCode::Type opcode;
    union
    {
        struct
        {
            uint16_t pnum;
            char filedata[512];
        } block;
        char data[514];
    };
};
#pragma pack(pop)

int main()
{
    Startup();

    // Создаем файловый дескриптор сокета:
    // - AF_INET означает "Address Family - internet IPv4"
    // - SOCK_STREAM - это потоковый сокет, для взаимодействия по сети будет использоваться
    //                 протокол транспортного уровня TCP (выполняется контроль передачи)
    // - 0 - протокол выбирается автоматически, однако можно указать что-либо конкретное
    socket_t sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock == INVALID_SOCKET)
    {
        std::cerr << "Error creating socket: " << std::strerror( errno ) << std::endl;
        return 1;
    }

    // Задаем адрес сервера, по которому будет закреплен сокет
    // Например, 127.0.0.1:12345
    // По хорошему, этот адрес должен быть не петлей, но для теста сойдет
    std::string address = "127.0.0.1";
    short port = 6969;

    // Этими действиями мы преобразуем адрес к нужному внутреннему представлению
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    // Обратите внимание на функцию htons - она расшифровывается как
    // Host TO Network Short - перевести порядок следования байт в числе типа short из хостового в сетевой
    // Сетевой порядок следования байт - это Big Endian, а на хосте с архитектурой x86 - Little Endian.
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;

    // Закрепляем сокет сервера за переданным адресом
    int rv = bind(sock, reinterpret_cast< sockaddr* >( &addr ), sizeof(sockaddr_in));
    if (rv == -1)
    {
        std::cerr << "Error binding socket: " << std::strerror( errno ) << std::endl;
        close(sock); // При любой ошибке и дальше нужно сначала закрыть сокет, а потом выйти
        return 1;
    }

    std::cout << "Started listening connections on " << address << ":" << port << std::endl;

#if defined(_WIN32) || defined(WIN32)
    pollfd_t pfd{ .fd = sock, .events = POLLRDNORM, .revents = 0 };
#else
    pollfd_t pfd{ .fd = sock, .events = POLLIN, .revents = 0 };
#endif

    TftpPacket packet{};
    while (poll(&pfd, 1, -1) > 0)
    {
        sockaddr_in clientAddress{};
        socklen_t clientLength = sizeof(sockaddr_in);

        // Принимаем данные с клиента с помощью recv
        // В Unix для тех же целей можно использовать read()
        ssize_t bytes = recvfrom(sock, reinterpret_cast<char*>(&packet), static_cast<netsize_t>(sizeof(packet)), 0,
                                 reinterpret_cast<sockaddr*>(&clientAddress), &clientLength);
        if (bytes <= 0)
        {
            break;
        }

        // Читаем операционный код
        packet.opcode = ntohs(packet.opcode);
        using namespace TftpCode;
        switch (packet.opcode)
        {
        // Обрабатываем запрос на получение файла
        case RRQ:
            {
                // Достаем имя файла из пакета
                std::filesystem::path filePath = packet.data;
                if (filePath.is_absolute())
                {
                    std::cerr << "File path " << filePath << " is absolute, continue..." << std::endl;
                    continue;
                }

                filePath = std::filesystem::path( FILES_PATH ) / filePath;

                // Открываем файл в двоичном режиме
                std::ifstream file(filePath, std::ios::binary);
                if (!file.is_open())
                {
                    std::cerr << "File " << filePath << " is inaccessible or does not exist!" << std::endl;
                    continue;
                }

                // Пока файл не кончился, отправляем пакеты DATA с последовательными номерами
                uint16_t pnum = 0;
                while (!file.eof())
                {
                    packet.opcode = htons(DATA);
                    packet.block.pnum = htons(++pnum);
                    file.read(packet.block.filedata, sizeof(packet.block.filedata));

                    size_t plen = sizeof(packet.opcode) + sizeof(packet.block.pnum) + file.gcount();
                    bytes = sendto(sock, reinterpret_cast<const char*>(&packet), plen, 0,
                                   reinterpret_cast<sockaddr*>(&clientAddress), sizeof(clientAddress));
                    if (bytes < static_cast<ssize_t>(plen))
                    {
                        if (bytes == -1)
                        {
                            std::cerr << "Error occurred: " << std::strerror(errno) << std::endl;
                        }
                        else
                        {
                            std::cerr << "Packet sent incompletely." << std::endl;
                        }
                        break;
                    }

                    // Обрабатываем ответ ACK на DATA (на самом деле, просто получаем, никак не обрабатывая, для простоты)
                    bytes = recvfrom(sock, reinterpret_cast<char*>(&packet), static_cast<netsize_t>(sizeof(packet)), 0, nullptr, nullptr);
                    if (ntohs(packet.opcode) == TFTP_ERROR)
                    {
                        std::cerr << "Error occurred: " << packet.data << std::endl;
                        break;
                    }
                }

                std::cout << "File " << filePath << " successfully transfered!" << std::endl;
            }
            break;
        // Обрабатываем запрос на отправку
        case WRQ:
            {
                // Получаем имя файла из запроса
                std::string request(packet.data, static_cast<size_t>(bytes - 2));
                size_t separator = request.find('\0');

                if (separator == std::string::npos || separator == 0)
                {
                    std::cerr << "Incorrect WRQ request!" << std::endl;
                    break;
                }

                std::string filename = request.substr(0, separator);
                std::filesystem::path requestedPath(filename);

                if (requestedPath.is_absolute() || requestedPath.has_parent_path() ||
                    filename == "." || filename == "..")
                {
                    std::cerr << "Incorrect filename!" << std::endl;
                    break;
                }

                // Создаем директорию для файлов
                std::filesystem::path directory(FILES_PATH);
                std::filesystem::create_directories(directory);

                // Если файл существует, добавляем номер к имени
                std::filesystem::path filePath = directory / requestedPath;
                int index = 1;

                while (std::filesystem::exists(filePath))
                {
                    std::string newName = requestedPath.stem().string() + "_" +
                        std::to_string(index++) + requestedPath.extension().string();
                    filePath = directory / newName;
                }

                // Открываем файл для записи
                std::ofstream file(filePath, std::ios::binary);
                if (!file.is_open())
                {
                    std::cerr << "Cannot create file!" << std::endl;
                    break;
                }

                // Отправляем ACK с номером 0
                TftpPacket response{};
                response.opcode = htons(ACK);
                response.block.pnum = htons(0);

                bytes = sendto(sock, reinterpret_cast<const char*>(&response), 4, 0,
                               reinterpret_cast<sockaddr*>(&clientAddress), sizeof(clientAddress));

                if (bytes != 4)
                {
                    file.close();
                    std::filesystem::remove(filePath);
                    break;
                }

                // Принимаем DATA и подтверждаем каждый пакет
                uint16_t expectedPacket = 1;
                bool transferComplete = false;

                while (true)
                {
                    sockaddr_in senderAddress{};
                    socklen_t senderLength = sizeof(senderAddress);

                    bytes = recvfrom(sock, reinterpret_cast<char*>(&packet), sizeof(packet), 0,
                                     reinterpret_cast<sockaddr*>(&senderAddress), &senderLength);

                    if (bytes < 4)
                        break;

                    if (senderAddress.sin_addr.s_addr != clientAddress.sin_addr.s_addr ||
                        senderAddress.sin_port != clientAddress.sin_port)
                        continue;

                    packet.opcode = ntohs(packet.opcode);

                    if (packet.opcode == TFTP_ERROR)
                    {
                        std::cerr << "Client reported an error!" << std::endl;
                        break;
                    }

                    if (packet.opcode != DATA)
                        break;

                    uint16_t receivedPacket = ntohs(packet.block.pnum);

                    if (receivedPacket != expectedPacket)
                    {
                        std::cerr << "Incorrect packet number!" << std::endl;
                        break;
                    }

                    size_t dataSize = static_cast<size_t>(bytes) - 4;

                    if (dataSize > 512)
                        break;

                    file.write(packet.block.filedata, static_cast<std::streamsize>(dataSize));

                    if (!file.good())
                    {
                        std::cerr << "Error writing file!" << std::endl;
                        break;
                    }

                    // Отправляем ACK с номером полученного пакета
                    response.opcode = htons(ACK);
                    response.block.pnum = htons(receivedPacket);

                    bytes = sendto(sock, reinterpret_cast<const char*>(&response), 4, 0,
                                   reinterpret_cast<sockaddr*>(&clientAddress), sizeof(clientAddress));

                    if (bytes != 4)
                        break;

                    // Пакет меньше 512 байт означает конец файла
                    if (dataSize < 512)
                    {
                        transferComplete = true;
                        break;
                    }

                    if (expectedPacket == 65535)
                        break;

                    ++expectedPacket;
                }

                file.close();

                if (transferComplete)
                {
                    std::cout << "File successfully received: " << filePath << std::endl;
                }
                else
                {
                    std::cerr << "File transfer interrupted!" << std::endl;
                    std::filesystem::remove(filePath);
                }
            }
            break;
        // Остальное не обрабатываем
        default:
            std::cerr << std::hex << "Incorrect opcode = 0x" << packet.opcode << std::endl;
            break;
        }
    }

    // Закрываем сокет, вместе с ним соединение
    close(sock);

    Cleanup();
    return 0;
}
