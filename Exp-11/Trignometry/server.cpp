
#include <iostream>
#include <winsock2.h>
#include <string>
#include <sstream>
#include <cmath>
#include <cstring>

#pragma comment(lib, "Ws2_32.lib")

using namespace std;

const double PI = 3.14159265358979323846;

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
    serverAddr.sin_port = htons(8081);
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

    cout << "Trigonometry Calculator Server Started\n";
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

        string operation;
        double degree;

        ss >> operation >> degree;

        if (ss.fail()) {
            string error = "Invalid input";
            send(clientSocket, error.c_str(), error.length(), 0);
            continue;
        }

        // Convert degrees into radians
        double radian = degree * PI / 180.0;

        double result = 0;
        bool valid = true;
        string response;

        if (operation == "sin") {
            result = sin(radian);
        }
        else if (operation == "cos") {
            result = cos(radian);
        }
        else if (operation == "tan") {

            if (fabs(cos(radian)) < 1e-10) {
                valid = false;
                response = "Error: Tangent is undefined at this angle";
            }
            else {
                result = tan(radian);
            }
        }
        else if (operation == "cosec") {

            if (fabs(sin(radian)) < 1e-10) {
                valid = false;
                response = "Error: Cosecant is undefined at this angle";
            }
            else {
                result = 1.0 / sin(radian);
            }
        }
        else if (operation == "sec") {

            if (fabs(cos(radian)) < 1e-10) {
                valid = false;
                response = "Error: Secant is undefined at this angle";
            }
            else {
                result = 1.0 / cos(radian);
            }
        }
        else if (operation == "cot") {

            if (fabs(sin(radian)) < 1e-10) {
                valid = false;
                response = "Error: Cotangent is undefined at this angle";
            }
            else {
                result = cos(radian) / sin(radian);
            }
        }
        else {
            valid = false;
            response = "Invalid operation";
        }

        if (valid) {
            response = "Result: " + to_string(result);
        }

        // Send result to client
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
