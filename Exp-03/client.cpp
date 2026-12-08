
#include <iostream>
#include <winsock2.h>
#include <string>

using namespace std;

// Hamming (12,8) Encoding
string encodeHamming(unsigned char data) {

    int h[13] = {0};

    // Data bit positions
    int positions[] = {3, 5, 6, 7, 9, 10, 11, 12};

    // Insert 8 ASCII data bits
    for (int i = 0; i < 8; i++) {
        h[positions[i]] = (data >> (7 - i)) & 1;
    }

    // Calculate even parity bits
    h[1] = h[3] ^ h[5] ^ h[7] ^ h[9] ^ h[11];

    h[2] = h[3] ^ h[6] ^ h[7] ^ h[10] ^ h[11];

    h[4] = h[5] ^ h[6] ^ h[7] ^ h[12];

    h[8] = h[9] ^ h[10] ^ h[11] ^ h[12];

    // Generate 12-bit codeword
    string code;

    for (int i = 1; i <= 12; i++) {
        code += char('0' + h[i]);
    }

    return code;
}

int main() {

    WSADATA wsa;
    SOCKET clientSocket;
    sockaddr_in serverAddress;

    // Step 1: Initialize Winsock
    cout << "Initializing Winsock..." << endl;

    int result = WSAStartup(MAKEWORD(2, 2), &wsa);

    if (result != 0) {

        cout << "Winsock initialization failed!" << endl;
        cout << "Error Code: " << result << endl;

        return 1;
    }

    cout << "Winsock initialized successfully!" << endl;

    // Step 2: Create TCP socket
    clientSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (clientSocket == INVALID_SOCKET) {

        cout << "Socket creation failed!" << endl;

        cout << "Windows Socket Error Code: "
             << WSAGetLastError() << endl;

        WSACleanup();
        return 1;
    }

    cout << "TCP socket created successfully!" << endl;

    // Step 3: Configure server address
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(8080);

    serverAddress.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (serverAddress.sin_addr.s_addr == INADDR_NONE) {

        cout << "Invalid server IP address!" << endl;

        closesocket(clientSocket);
        WSACleanup();

        return 1;
    }

    // Step 4: Connect to server
    cout << "\nConnecting to server..." << endl;

    if (connect(clientSocket,
                (sockaddr*)&serverAddress,
                sizeof(serverAddress)) == SOCKET_ERROR) {

        cout << "Connection failed!" << endl;

        cout << "Windows Socket Error Code: "
             << WSAGetLastError() << endl;

        closesocket(clientSocket);
        WSACleanup();

        return 1;
    }

    cout << "Connected to server successfully!" << endl;

    // Step 5: Accept message
    string message;

    cout << "\nEnter message to transmit: ";
    getline(cin, message);

    if (message.empty()) {

        cout << "Message cannot be empty!" << endl;

        closesocket(clientSocket);
        WSACleanup();

        return 1;
    }

    // Step 6: Encode ASCII characters
    string encodedData;

    cout << "\n===== HAMMING ENCODING =====\n";

    for (unsigned char ch : message) {

        string code = encodeHamming(ch);

        cout << ch << " -> " << code << endl;

        encodedData += code + " ";
    }

    // Step 7: Introduce optional transmission error
    char choice;

    cout << "\nDo you want to introduce an error? (y/n): ";
    cin >> choice;

    if (choice == 'y' || choice == 'Y') {

        int position;

        cout << "Enter bit position to flip (1-12): ";
        cin >> position;

        if (position < 1 || position > 12) {

            cout << "Invalid error position!" << endl;

            closesocket(clientSocket);
            WSACleanup();

            return 1;
        }

        // Flip a bit in the first codeword
        encodedData[position - 1] =
            (encodedData[position - 1] == '0') ? '1' : '0';

        cout << "\nError introduced at position "
             << position << " of the first codeword."
             << endl;
    }

    // Step 8: Display encoded data
    cout << "\n===== TRANSMITTING DATA =====\n";

    cout << encodedData << endl;

    // Step 9: Send complete encoded data
    int totalSent = 0;

    while (totalSent < (int)encodedData.size()) {

        int sent = send(
            clientSocket,
            encodedData.c_str() + totalSent,
            (int)encodedData.size() - totalSent,
            0
        );

        if (sent == SOCKET_ERROR) {

            cout << "Data transmission failed!" << endl;

            cout << "Error Code: "
                 << WSAGetLastError() << endl;

            closesocket(clientSocket);
            WSACleanup();

            return 1;
        }

        totalSent += sent;
    }

    // Step 10: Finish transmission
    shutdown(clientSocket, SD_SEND);

    cout << "\nData transmitted successfully!" << endl;

    cout << "Total bytes sent: "
         << totalSent << endl;

    // Step 11: Close connection
    closesocket(clientSocket);

    WSACleanup();

    cout << "Client disconnected." << endl;

    return 0;
}
