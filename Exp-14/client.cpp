#include <iostream>
#include <string>
#include <winsock2.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

const char* SERVER_IP = "127.0.0.1";
const unsigned short TCP_PORT = 5000;
const unsigned short UDP_PORT = 6000;
const int MAX_MESSAGE_SIZE = 1023;

bool sendAll(SOCKET socketValue, const char* data, int length)
{
    int sent = 0;

    while (sent < length)
    {
        int result = send(socketValue, data + sent, length - sent, 0);
        if (result == SOCKET_ERROR || result == 0)
            return false;
        sent += result;
    }

    return true;
}

bool sendTcpMessage(const string& message)
{
    SOCKET tcpSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (tcpSocket == INVALID_SOCKET)
    {
        cerr << "TCP socket creation failed: " << WSAGetLastError() << "\n";
        return false;
    }

    sockaddr_in serverAddress = {};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(TCP_PORT);
    serverAddress.sin_addr.s_addr = inet_addr(SERVER_IP);

    if (connect(tcpSocket, (sockaddr*)&serverAddress,
                sizeof(serverAddress)) == SOCKET_ERROR)
    {
        cerr << "TCP connection failed. Start the server first.\n";
        closesocket(tcpSocket);
        return false;
    }

    if (!sendAll(tcpSocket, message.c_str(), (int)message.size()))
    {
        cerr << "TCP send failed: " << WSAGetLastError() << "\n";
        closesocket(tcpSocket);
        return false;
    }

    char response[1024] = {};
    int received = recv(tcpSocket, response, sizeof(response) - 1, 0);
    if (received == SOCKET_ERROR)
    {
        cerr << "TCP receive failed: " << WSAGetLastError() << "\n";
        closesocket(tcpSocket);
        return false;
    }

    if (received == 0)
    {
        cerr << "TCP server closed the connection unexpectedly.\n";
        closesocket(tcpSocket);
        return false;
    }

    cout << "TCP Server Response: " << response << "\n";
    closesocket(tcpSocket);
    return true;
}

bool sendUdpMessage(const string& message)
{
    SOCKET udpSocket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (udpSocket == INVALID_SOCKET)
    {
        cerr << "UDP socket creation failed: " << WSAGetLastError() << "\n";
        return false;
    }

    sockaddr_in serverAddress = {};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(UDP_PORT);
    serverAddress.sin_addr.s_addr = inet_addr(SERVER_IP);

    if (sendto(udpSocket, message.c_str(), (int)message.size(), 0,
               (sockaddr*)&serverAddress, sizeof(serverAddress)) == SOCKET_ERROR)
    {
        cerr << "UDP send failed: " << WSAGetLastError() << "\n";
        closesocket(udpSocket);
        return false;
    }

    char response[1024] = {};
    sockaddr_in responseAddress = {};
    int addressSize = sizeof(responseAddress);

    int received = recvfrom(udpSocket, response, sizeof(response) - 1, 0,
                            (sockaddr*)&responseAddress, &addressSize);
    if (received == SOCKET_ERROR)
    {
        cerr << "UDP response receive failed: " << WSAGetLastError() << "\n";
        closesocket(udpSocket);
        return false;
    }

    cout << "UDP Server Response: " << response << "\n";
    closesocket(udpSocket);
    return true;
}

int main()
{
    WSADATA wsaData = {};
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    {
        cerr << "WSAStartup failed.\n";
        return 1;
    }

    while (true)
    {
        cout << "\nChoose an option:\n";
        cout << "1. Send message\n";
        cout << "2. Exit\n";
        cout << "Choice: " << flush;

        string choice;
        if (!getline(cin, choice) || choice == "2")
            break;

        if (choice != "1")
        {
            cout << "Invalid choice. Enter 1 or 2.\n";
            continue;
        }

        cout << "Enter message: " << flush;
        string message;
        if (!getline(cin, message))
            break;

        if (message.empty())
        {
            cout << "Message cannot be empty.\n";
            continue;
        }

        if (message.size() > (size_t)MAX_MESSAGE_SIZE)
        {
            cout << "Message must contain at most "
                 << MAX_MESSAGE_SIZE << " bytes.\n";
            continue;
        }

        cout << "\nSending message over TCP...\n";
        sendTcpMessage(message);

        cout << "Sending message over UDP...\n";
        sendUdpMessage(message);
    }

    WSACleanup();
    cout << "Client exited.\n";
    return 0;
}
