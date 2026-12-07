#include <iostream>
#include <cstring>
#include <winsock2.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

const unsigned short TCP_PORT = 5000;
const unsigned short UDP_PORT = 6000;

int main()
{
    WSADATA wsaData = {};
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    {
        cerr << "WSAStartup failed.\n";
        return 1;
    }

    SOCKET tcpSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    SOCKET udpSocket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);

    if (tcpSocket == INVALID_SOCKET || udpSocket == INVALID_SOCKET)
    {
        cerr << "Socket creation failed: " << WSAGetLastError() << "\n";
        if (tcpSocket != INVALID_SOCKET)
            closesocket(tcpSocket);
        if (udpSocket != INVALID_SOCKET)
            closesocket(udpSocket);
        WSACleanup();
        return 1;
    }

    sockaddr_in tcpAddress = {};
    tcpAddress.sin_family = AF_INET;
    tcpAddress.sin_port = htons(TCP_PORT);
    tcpAddress.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(tcpSocket, (sockaddr*)&tcpAddress, sizeof(tcpAddress)) == SOCKET_ERROR)
    {
        cerr << "TCP bind failed. Port " << TCP_PORT
             << " may already be in use. Error: " << WSAGetLastError() << "\n";
        closesocket(tcpSocket);
        closesocket(udpSocket);
        WSACleanup();
        return 1;
    }

    if (listen(tcpSocket, SOMAXCONN) == SOCKET_ERROR)
    {
        cerr << "TCP listen failed: " << WSAGetLastError() << "\n";
        closesocket(tcpSocket);
        closesocket(udpSocket);
        WSACleanup();
        return 1;
    }

    sockaddr_in udpAddress = {};
    udpAddress.sin_family = AF_INET;
    udpAddress.sin_port = htons(UDP_PORT);
    udpAddress.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(udpSocket, (sockaddr*)&udpAddress, sizeof(udpAddress)) == SOCKET_ERROR)
    {
        cerr << "UDP bind failed. Port " << UDP_PORT
             << " may already be in use. Error: " << WSAGetLastError() << "\n";
        closesocket(tcpSocket);
        closesocket(udpSocket);
        WSACleanup();
        return 1;
    }

    cout << "TCP server listening on port " << TCP_PORT << "...\n";
    cout << "UDP server listening on port " << UDP_PORT << "...\n";

    while (true)
    {
        fd_set readableSockets;
        FD_ZERO(&readableSockets);
        FD_SET(tcpSocket, &readableSockets);
        FD_SET(udpSocket, &readableSockets);

        int ready = select(0, &readableSockets, NULL, NULL, NULL);
        if (ready == SOCKET_ERROR)
        {
            cerr << "select failed: " << WSAGetLastError() << "\n";
            break;
        }

        if (FD_ISSET(tcpSocket, &readableSockets))
        {
            sockaddr_in clientAddress = {};
            int clientAddressSize = sizeof(clientAddress);
            SOCKET clientSocket = accept(
                tcpSocket, (sockaddr*)&clientAddress, &clientAddressSize);

            if (clientSocket == INVALID_SOCKET)
            {
                cerr << "TCP accept failed: " << WSAGetLastError() << "\n";
            }
            else
            {
                char buffer[1024] = {};
                int received = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);

                if (received > 0)
                {
                    cout << "TCP Received: " << buffer << "\n";
                    const char response[] = "TCP Message Received";

                    int sent = send(clientSocket, response,
                                    (int)strlen(response), 0);
                    if (sent == SOCKET_ERROR)
                        cerr << "TCP response send failed: "
                             << WSAGetLastError() << "\n";
                }
                else if (received == SOCKET_ERROR)
                {
                    cerr << "TCP receive failed: " << WSAGetLastError() << "\n";
                }

                shutdown(clientSocket, SD_BOTH);
                closesocket(clientSocket);
            }
        }

        if (FD_ISSET(udpSocket, &readableSockets))
        {
            char buffer[1024] = {};
            sockaddr_in clientAddress = {};
            int clientAddressSize = sizeof(clientAddress);

            int received = recvfrom(
                udpSocket, buffer, sizeof(buffer) - 1, 0,
                (sockaddr*)&clientAddress, &clientAddressSize);

            if (received == SOCKET_ERROR)
            {
                cerr << "UDP receive failed: " << WSAGetLastError() << "\n";
            }
            else
            {
                buffer[received] = '\0';
                cout << "UDP Received: " << buffer << "\n";

                const char response[] = "UDP Message Received";
                int sent = sendto(udpSocket, response, (int)strlen(response), 0,
                                  (sockaddr*)&clientAddress, clientAddressSize);
                if (sent == SOCKET_ERROR)
                    cerr << "UDP response send failed: "
                         << WSAGetLastError() << "\n";
            }
        }
    }

    closesocket(tcpSocket);
    closesocket(udpSocket);
    WSACleanup();
    return 1;
}
