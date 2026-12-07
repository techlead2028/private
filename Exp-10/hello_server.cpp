
#include <iostream>
#include <winsock2.h>
#include <cstring>
#include <string>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

int main() {

    WSADATA wsa;
    SOCKET serverSocket, clientSocket;
    sockaddr_in serverAddress, clientAddress;

    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed!" << endl;
        return 1;
    }

    // Create TCP socket
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket == INVALID_SOCKET) {
        cout << "Socket creation failed!" << endl;
        WSACleanup();
        return 1;
    }

    // Configure server
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(8080);
    serverAddress.sin_addr.s_addr = INADDR_ANY;

    // Bind
    if (bind(serverSocket, (sockaddr*)&serverAddress,
             sizeof(serverAddress)) == SOCKET_ERROR) {
        cout << "Bind failed!" << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    // Listen
    listen(serverSocket, 5);

    cout << "TCP Server started..." << endl;
    cout << "Waiting for client..." << endl;

    int clientSize = sizeof(clientAddress);

    // Accept connection
    clientSocket = accept(serverSocket,
                          (sockaddr*)&clientAddress,
                          &clientSize);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Connection failed!" << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Client connected!" << endl;

    // Continuous communication
    char buffer[1024];

    while (true) {

        memset(buffer, 0, sizeof(buffer));

        int bytesReceived = recv(clientSocket, buffer,
                                 sizeof(buffer) - 1, 0);

        if (bytesReceived <= 0) {
            cout << "Client disconnected." << endl;
            break;
        }

        buffer[bytesReceived] = '\0';

        string message(buffer);

        cout << "\nClient: " << message << endl;

        // Exit condition
        if (message == "exit") {
            cout << "Client requested to exit." << endl;
            break;
        }

        // Enter server response
        string reply;

        cout << "Enter reply: ";
        getline(cin, reply);

        int bytesSent = send(clientSocket, reply.c_str(),
                             static_cast<int>(reply.length()), 0);

        if (bytesSent == SOCKET_ERROR) {
            cout << "Sending failed!" << endl;
            break;
        }
    }

    cout << "\nClosing connection..." << endl;

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    cout << "Server closed." << endl;

    return 0;
}
