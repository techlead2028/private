
#include <iostream>
#include <winsock2.h>
#include <cstring>
#include <string>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

int main() {

    WSADATA wsa;
    SOCKET clientSocket;
    sockaddr_in serverAddress;

    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed!" << endl;
        return 1;
    }

    // Create socket
    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Socket creation failed!" << endl;
        WSACleanup();
        return 1;
    }

    // Server configuration
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(8080);
    serverAddress.sin_addr.s_addr = inet_addr("127.0.0.1");

    // Connect
    if (connect(clientSocket, (sockaddr*)&serverAddress,
                sizeof(serverAddress)) == SOCKET_ERROR) {
        cout << "Connection failed!" << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to TCP Server!" << endl;
    cout << "Type 'exit' to stop communication." << endl;

    string message;
    char buffer[1024];

    while (true) {

        cout << "\nYou: ";
        getline(cin, message);

        // Send message
        int bytesSent = send(clientSocket, message.c_str(),
                             static_cast<int>(message.length()), 0);

        if (bytesSent == SOCKET_ERROR) {
            cout << "Message sending failed!" << endl;
            break;
        }

        // Exit condition
        if (message == "exit") {
            cout << "Closing connection..." << endl;
            break;
        }

        // Receive server response
        memset(buffer, 0, sizeof(buffer));

        int bytesReceived = recv(clientSocket, buffer,
                                 sizeof(buffer) - 1, 0);

        if (bytesReceived <= 0) {
            cout << "Server disconnected." << endl;
            break;
        }

        buffer[bytesReceived] = '\0';

        cout << "Server: " << buffer << endl;
    }

    // Cleanup
    closesocket(clientSocket);
    WSACleanup();

    cout << "Client closed." << endl;

    return 0;
}
