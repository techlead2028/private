
#include <iostream>
#include <winsock2.h>
#include <string>
#include <sstream>
#include <cmath>

#pragma comment(lib, "Ws2_32.lib")

using namespace std;

int main() {

    WSADATA wsa;
    SOCKET serverSocket, clientSocket;
    sockaddr_in serverAddr, clientAddr;
    int clientSize = sizeof(clientAddr);

    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed.\n";
        return 1;
    }

    // Create TCP socket
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket == INVALID_SOCKET) {
        cout << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    // Configure server address
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    // Bind socket
    if (bind(serverSocket, (sockaddr*)&serverAddr,
             sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Binding failed.\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    // Listen for clients
    listen(serverSocket, 5);

    cout << "Arithmetic Calculator Server Started\n";
    cout << "Waiting for client connection...\n";

    // Accept client
    clientSocket = accept(serverSocket,
                          (sockaddr*)&clientAddr,
                          &clientSize);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Client connection failed.\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Client connected successfully!\n";

    char buffer[1024];

    while (true) {

        memset(buffer, 0, sizeof(buffer));

        int bytesReceived = recv(clientSocket, buffer,
                                 sizeof(buffer) - 1, 0);

        if (bytesReceived <= 0) {
            cout << "Client disconnected.\n";
            break;
        }

        string request(buffer, bytesReceived);

        cout << "\nReceived: " << request << endl;

        if (request == "EXIT") {
            send(clientSocket, "BYE", 3, 0);
            break;
        }

        stringstream ss(request);

        double a, b, result = 0;
        char op;

        ss >> a >> op >> b;

        if (ss.fail()) {
            send(clientSocket, "Invalid input", 13, 0);
            continue;
        }

        switch (op) {

            case '+':
                result = a + b;
                break;

            case '-':
                result = a - b;
                break;

            case '*':
                result = a * b;
                break;

            case '/':
                if (b == 0) {
                    send(clientSocket, "Error: Division by zero", 23, 0);
                    continue;
                }
                result = a / b;
                break;

            case '%':
                if (b == 0 ||
                    a != floor(a) || b != floor(b)) {
                    send(clientSocket, "Invalid modulus operands", 24, 0);
                    continue;
                }
                result = fmod(a, b);
                break;

            default:
                send(clientSocket, "Invalid operator", 16, 0);
                continue;
        }

        string response = "Result: " + to_string(result);

        send(clientSocket, response.c_str(),
             response.length(), 0);

        cout << "Sent: " << response << endl;
    }

    closesocket(clientSocket);
    closesocket(serverSocket);

    WSACleanup();

    cout << "\nServer closed.\n";

    return 0;
}
