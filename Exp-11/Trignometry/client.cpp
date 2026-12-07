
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
    serverAddr.sin_port = htons(8081);
    serverAddr.sin_addr.s_addr = inet_addr("127.0.0.1");

    // Connect to server
    if (connect(clientSocket, (sockaddr*)&serverAddr,
                sizeof(serverAddr)) == SOCKET_ERROR) {

        cout << "Connection failed. Start the server first.\n";

        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to Trigonometry Calculator Server!\n";

    while (true) {

        cout << "\n======= TRIGONOMETRY CALCULATOR =======\n";
        cout << "1. Sine (sin)\n";
        cout << "2. Cosine (cos)\n";
        cout << "3. Tangent (tan)\n";
        cout << "4. Cosecant (cosec)\n";
        cout << "5. Secant (sec)\n";
        cout << "6. Cotangent (cot)\n";
        cout << "7. Exit\n";

        int choice;

        cout << "\nEnter your choice: ";
        cin >> choice;

        if (choice == 7) {

            string request = "EXIT";

            send(clientSocket, request.c_str(),
                 request.length(), 0);

            char buffer[1024] = {0};

            int received = recv(clientSocket, buffer,
                                sizeof(buffer) - 1, 0);

            if (received > 0) {
                cout << "Server: " << string(buffer, received) << endl;
            }

            break;
        }

        string operation;

        switch (choice) {

            case 1: operation = "sin"; break;
            case 2: operation = "cos"; break;
            case 3: operation = "tan"; break;
            case 4: operation = "cosec"; break;
            case 5: operation = "sec"; break;
            case 6: operation = "cot"; break;

            default:
                cout << "Invalid choice! Try again.\n";
                continue;
        }

        double degree;

        cout << "Enter angle in degrees: ";
        cin >> degree;

        string request = operation + " " + to_string(degree);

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
