
#include <iostream>
#include <winsock2.h>
#include <string>
#include <cstring>

#pragma comment(lib, "Ws2_32.lib")

using namespace std;

int main() {

    WSADATA wsa;
    SOCKET clientSocket;
    sockaddr_in serverAddr;

    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed.\n";
        return 1;
    }

    // Create TCP socket
    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    // Configure server address
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    serverAddr.sin_addr.s_addr = inet_addr("127.0.0.1");

    // Connect to server
    if (connect(clientSocket, (sockaddr*)&serverAddr,
                sizeof(serverAddr)) == SOCKET_ERROR) {

        cout << "Connection failed. Start the server first.\n";

        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to Arithmetic Calculator Server!\n";

    while (true) {

        cout << "\n========== ARITHMETIC CALCULATOR ==========\n";
        cout << "1. Addition (+)\n";
        cout << "2. Subtraction (-)\n";
        cout << "3. Multiplication (*)\n";
        cout << "4. Division (/)\n";
        cout << "5. Modulus (%)\n";
        cout << "6. Exit\n";

        int choice;
        cout << "\nEnter your choice: ";
        cin >> choice;

        if (choice == 6) {
            string request = "EXIT";

            send(clientSocket, request.c_str(),
                 request.length(), 0);

            char buffer[1024] = {0};
            int received = recv(clientSocket, buffer,
                                sizeof(buffer) - 1, 0);

            if (received > 0) {
                cout << "\nServer: " << string(buffer, received) << endl;
            }

            break;
        }

        char op;

        switch (choice) {
            case 1: op = '+'; break;
            case 2: op = '-'; break;
            case 3: op = '*'; break;
            case 4: op = '/'; break;
            case 5: op = '%'; break;

            default:
                cout << "Invalid choice! Try again.\n";
                continue;
        }

        double a, b;

        cout << "Enter first number: ";
        cin >> a;

        cout << "Enter second number: ";
        cin >> b;

        string request = to_string(a) + " " + op + " " + to_string(b);

        // Send request to server
        send(clientSocket, request.c_str(),
             request.length(), 0);

        // Receive server response
        char buffer[1024] = {0};

        int received = recv(clientSocket, buffer,
                            sizeof(buffer) - 1, 0);

        if (received <= 0) {
            cout << "Server disconnected.\n";
            break;
        }

        cout << "\nServer Response: "
             << string(buffer, received) << endl;
    }

    closesocket(clientSocket);
    WSACleanup();

    cout << "\nClient disconnected.\n";

    return 0;
}
