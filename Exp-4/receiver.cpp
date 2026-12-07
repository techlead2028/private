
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

int main() {

    WSADATA wsa;
    SOCKET serverSocket, clientSocket;
    sockaddr_in serverAddress{};

    string generator = "100000111";

    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed!" << endl;
        return 1;
    }

    // Create socket
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket == INVALID_SOCKET) {
        cout << "Socket creation failed!" << endl;
        WSACleanup();
        return 1;
    }

    // Configure server address
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(8080);
    serverAddress.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    // Bind socket
    if (bind(serverSocket, (sockaddr*)&serverAddress,
             sizeof(serverAddress)) == SOCKET_ERROR) {

        cout << "Binding failed! Error: " << WSAGetLastError() << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    // Listen for connection
    if (listen(serverSocket, 1) == SOCKET_ERROR) {
        cout << "Listen failed!" << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Receiver is waiting for sender..." << endl;

    // Accept sender connection
    clientSocket = accept(serverSocket, NULL, NULL);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Connection failed!" << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Sender connected successfully!" << endl;

    // Receive complete message
    string receivedData;
    char buffer[1024];
    int bytesReceived;

    while ((bytesReceived = recv(clientSocket, buffer,
                                  sizeof(buffer), 0)) > 0) {
        receivedData.append(buffer, bytesReceived);
    }

    if (bytesReceived == SOCKET_ERROR) {
        cout << "Receiving failed! Error: "
             << WSAGetLastError() << endl;
    }
    else if (receivedData.empty()) {
        cout << "No data received!" << endl;
    }
    else {

        cout << "\nReceived CRC Codeword: "
             << receivedData << endl;

        // Validate binary input and minimum length
        bool valid = receivedData.length() >= generator.length() - 1;

        for (char bit : receivedData) {
            if (bit != '0' && bit != '1') {
                valid = false;
                break;
            }
        }

        if (!valid) {
            cout << "Invalid CRC frame received!" << endl;
        }
        else {

            string remainder = crcDivision(receivedData, generator);

            cout << "CRC Remainder: " << remainder << endl;

            if (remainder == string(generator.length() - 1, '0')) {
                cout << "\nNo error detected. Data accepted." << endl;
            }
            else {
                cout << "\nTransmission error detected!" << endl;
                cout << "Data rejected. Retransmission required." << endl;
            }
        }
    }

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
