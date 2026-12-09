
#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

#pragma comment(lib, "Ws2_32.lib")

// CRC modulo-2 division
string crcDivision(string data, string generator) {

    int genLen = generator.length();
    string remainder = data;

    for (int i = 0; i <= (int)data.length() - genLen; i++) {

        if (remainder[i] == '1') {

            for (int j = 0; j < genLen; j++) {
                remainder[i + j] =
                    (remainder[i + j] == generator[j]) ? '0' : '1';
            }
        }
    }

    return remainder.substr(remainder.length() - genLen + 1);
}

// Generate CRC codeword
string generateCRC(string data, string generator) {

    string appendedData =
        data + string(generator.length() - 1, '0');

    string remainder = crcDivision(appendedData, generator);

    return data + remainder;
}

int main() {

    WSADATA wsa;
    SOCKET clientSocket;
    sockaddr_in serverAddress{};

    string data, generator;

    cout << "========== CRC SENDER ==========" << endl;

    cout << "Enter binary dataword: ";
    cin >> data;

    cout << "Enter generator polynomial: ";
    cin >> generator;

    // Validate dataword
    if (data.empty()) {
        cout << "Data cannot be empty!" << endl;
        return 1;
    }

    for (char bit : data) {
        if (bit != '0' && bit != '1') {
            cout << "Invalid binary data!" << endl;
            return 1;
        }
    }

    // Validate generator
    if (generator.length() < 2 ||
        generator[0] != '1' ||
        generator[generator.length() - 1] != '1') {
        cout << "Invalid generator polynomial!" << endl;
        return 1;
    }

    for (char bit : generator) {
        if (bit != '0' && bit != '1') {
            cout << "Invalid generator polynomial!" << endl;
            return 1;
        }
    }

    // Generate CRC
    string codeword = generateCRC(data, generator);

    cout << "\nOriginal Data: " << data << endl;
    cout << "Generator Polynomial: " << generator << endl;
    cout << "Generated CRC Codeword: " << codeword << endl;

    // Error simulation
    int choice;

    cout << "\n1. Send without error";
    cout << "\n2. Send with simulated error";
    cout << "\nEnter choice: ";
    cin >> choice;

    if (choice == 2) {

        int position;

        cout << "Enter bit position to corrupt (1 to "
             << codeword.length() << "): ";
        cin >> position;

        if (position < 1 || position > (int)codeword.length()) {
            cout << "Invalid position!" << endl;
            return 1;
        }

        codeword[position - 1] =
            (codeword[position - 1] == '0') ? '1' : '0';

        cout << "Corrupted Codeword: " << codeword << endl;
    }
    else if (choice != 1) {
        cout << "Invalid choice!" << endl;
        return 1;
    }

    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed!" << endl;
        return 1;
    }

    // Create TCP socket
    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Socket creation failed!" << endl;
        WSACleanup();
        return 1;
    }

    // Configure receiver address
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(8080);
    serverAddress.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    // Connect to receiver
    if (connect(clientSocket, (sockaddr*)&serverAddress,
                sizeof(serverAddress)) == SOCKET_ERROR) {

        cout << "Connection failed! Error: "
             << WSAGetLastError() << endl;

        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "\nConnected to receiver successfully!" << endl;

    // Send complete codeword
    int totalSent = 0;

    while (totalSent < (int)codeword.length()) {

        int sent = send(clientSocket,
                        codeword.c_str() + totalSent,
                        (int)codeword.length() - totalSent, 0);

        if (sent == SOCKET_ERROR || sent == 0) {
            cout << "Sending failed!" << endl;
            closesocket(clientSocket);
            WSACleanup();
            return 1;
        }

        totalSent += sent;
    }

    // Signal end of transmission
    shutdown(clientSocket, SD_SEND);

    cout << "CRC Codeword sent successfully!" << endl;

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
