
#include <iostream>
#include <winsock2.h>
#include <string>
#include <sstream>

using namespace std;

#pragma comment(lib, "Ws2_32.lib")

// Function to decode Hamming (12,8)
unsigned char decodeHamming(string code) {

    int h[13] = {0};

    // Store received bits at positions 1 to 12
    for (int i = 1; i <= 12; i++) {
        h[i] = code[i - 1] - '0';
    }

    // Calculate syndrome bits using even parity
    int s1 = h[1] ^ h[3] ^ h[5] ^
             h[7] ^ h[9] ^ h[11];

    int s2 = h[2] ^ h[3] ^ h[6] ^
             h[7] ^ h[10] ^ h[11];

    int s4 = h[4] ^ h[5] ^ h[6] ^
             h[7] ^ h[12];

    int s8 = h[8] ^ h[9] ^ h[10] ^
             h[11] ^ h[12];

    int errorPosition = s1 + (2 * s2) +
                        (4 * s4) + (8 * s8);

    cout << "\nReceived Hamming Code: " << code << endl;

    cout << "Syndrome: "
         << s8 << s4 << s2 << s1 << endl;

    // Error detection and correction
    if (errorPosition == 0) {

        cout << "No error detected!" << endl;

    }
    else if (errorPosition <= 12) {

        cout << "Error detected at position: "
             << errorPosition << endl;

        // Flip the incorrect bit
        h[errorPosition] ^= 1;

        cout << "Error corrected successfully!" << endl;

    }
    else {

        cout << "Invalid syndrome!" << endl;
    }

    // Extract original 8 data bits
    int positions[] = {
        3, 5, 6, 7, 9, 10, 11, 12
    };

    unsigned char data = 0;

    for (int i = 0; i < 8; i++) {

        data = (data << 1) | h[positions[i]];

    }

    cout << "Corrected Hamming Code: ";

    for (int i = 1; i <= 12; i++) {
        cout << h[i];
    }

    cout << endl;

    return data;
}

int main() {

    WSADATA wsa;
    SOCKET serverSocket, clientSocket;

    sockaddr_in serverAddress;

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

    // Configure server address
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(8080);
    serverAddress.sin_addr.s_addr = INADDR_ANY;

    // Bind socket
    if (bind(serverSocket,
             (sockaddr*)&serverAddress,
             sizeof(serverAddress)) == SOCKET_ERROR) {

        cout << "Bind failed! Error: "
             << WSAGetLastError() << endl;

        closesocket(serverSocket);
        WSACleanup();

        return 1;
    }

    // Listen for connections
    if (listen(serverSocket, 1) == SOCKET_ERROR) {

        cout << "Listen failed!" << endl;

        closesocket(serverSocket);
        WSACleanup();

        return 1;
    }

    cout << "====================================" << endl;
    cout << "     HAMMING CODE TCP SERVER       " << endl;
    cout << "====================================" << endl;

    cout << "Server listening on port 8080..." << endl;

    // Accept client connection
    clientSocket = accept(serverSocket, NULL, NULL);

    if (clientSocket == INVALID_SOCKET) {

        cout << "Client connection failed!" << endl;

        closesocket(serverSocket);
        WSACleanup();

        return 1;
    }

    cout << "\nClient connected successfully!" << endl;

    // Receive complete TCP data stream
    string receivedData;

    char buffer[4096];

    int bytesReceived;

    while (true) {

        bytesReceived = recv(
            clientSocket,
            buffer,
            sizeof(buffer),
            0
        );

        if (bytesReceived > 0) {

            receivedData.append(buffer, bytesReceived);

        }
        else if (bytesReceived == 0) {

            // Client finished sending data
            break;

        }
        else {

            cout << "Receive failed! Error: "
                 << WSAGetLastError() << endl;

            break;
        }
    }

    cout << "\n====================================" << endl;
    cout << "       RECEIVED DATA                " << endl;
    cout << "====================================" << endl;

    cout << "Encoded data received:" << endl;
    cout << receivedData << endl;

    // Decode received Hamming codewords
    stringstream ss(receivedData);

    string code;

    string message;

    int count = 0;

    cout << "\n====================================" << endl;
    cout << "      ERROR DETECTION & CORRECTION  " << endl;
    cout << "====================================" << endl;

    while (ss >> code) {

        // Validate codeword length
        if (code.length() != 12) {

            cout << "\nInvalid Hamming code length!" << endl;
            continue;
        }

        // Validate binary input
        bool valid = true;

        for (char bit : code) {

            if (bit != '0' && bit != '1') {

                valid = false;
                break;
            }
        }

        if (!valid) {

            cout << "Invalid binary codeword!" << endl;
            continue;
        }

        // Decode and recover character
        unsigned char decoded = decodeHamming(code);

        message += static_cast<char>(decoded);

        count++;
    }

    cout << "\n====================================" << endl;
    cout << "          FINAL RESULT              " << endl;
    cout << "====================================" << endl;

    cout << "Total characters received: "
         << count << endl;

    cout << "Recovered ASCII Message: "
         << message << endl;

    cout << "\nData reception completed!" << endl;

    // Close sockets
    closesocket(clientSocket);
    closesocket(serverSocket);

    // Cleanup Winsock
    WSACleanup();

    return 0;
}
