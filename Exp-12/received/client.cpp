
#include <iostream>
#include <fstream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <cstdint>
#include <algorithm>

#pragma comment(lib, "Ws2_32.lib")

using namespace std;

#define PORT 8080
#define BUFFER_SIZE 4096

bool sendAll(SOCKET sock, const char* data, int size) {
    int totalSent = 0;

    while (totalSent < size) {
        int bytesSent = send(sock, data + totalSent,
                             size - totalSent, 0);

        if (bytesSent <= 0)
            return false;

        totalSent += bytesSent;
    }

    return true;
}

void sendFile(SOCKET clientSocket, char choice) {

    string filePath;

    cout << "\nEnter complete file path: ";
    getline(cin, filePath);

    ifstream inputFile(filePath, ios::binary | ios::ate);

    if (!inputFile) {
        cout << "Error: Unable to open file.\n";
        return;
    }

    streampos fileSizePosition = inputFile.tellg();

    if (fileSizePosition < 0) {
        cout << "Unable to determine file size.\n";
        return;
    }

    uint64_t fileSize =
        static_cast<uint64_t>(fileSizePosition);

    inputFile.seekg(0, ios::beg);

    size_t position = filePath.find_last_of("/\\");

    string fileName = (position == string::npos)
        ? filePath
        : filePath.substr(position + 1);

    if (fileName.empty() || fileName.size() >= 256) {
        cout << "Invalid filename.\n";
        return;
    }

    uint32_t nameLength = htonl(
        static_cast<uint32_t>(fileName.size())
    );

    uint64_t networkFileSize = 0;

    for (int i = 0; i < 8; i++) {
        networkFileSize =
            (networkFileSize << 8) |
            ((fileSize >> (i * 8)) & 0xFF);
    }

    if (!sendAll(clientSocket, &choice, 1)) {
        cout << "Connection lost.\n";
        return;
    }

    if (!sendAll(clientSocket,
                 reinterpret_cast<char*>(&nameLength),
                 sizeof(nameLength))) {
        cout << "Failed to send filename length.\n";
        return;
    }

    if (!sendAll(clientSocket, fileName.c_str(),
                 static_cast<int>(fileName.size()))) {
        cout << "Failed to send filename.\n";
        return;
    }

    if (!sendAll(clientSocket,
                 reinterpret_cast<char*>(&networkFileSize),
                 sizeof(networkFileSize))) {
        cout << "Failed to send file size.\n";
        return;
    }

    char buffer[BUFFER_SIZE];

    uint64_t totalSent = 0;

    cout << "\nSending file: " << fileName << endl;

    while (totalSent < fileSize) {

        uint64_t remaining = fileSize - totalSent;

        int bytesToRead = static_cast<int>(
            min(static_cast<uint64_t>(BUFFER_SIZE), remaining)
        );

        inputFile.read(buffer, bytesToRead);

        streamsize bytesRead = inputFile.gcount();

        if (bytesRead != bytesToRead) {
            cout << "File read error. Transfer incomplete.\n";
            return;
        }

        if (!sendAll(clientSocket, buffer,
                     static_cast<int>(bytesRead))) {
            cout << "Connection lost during transfer.\n";
            return;
        }

        totalSent += static_cast<uint64_t>(bytesRead);
    }

    inputFile.close();

    cout << "\nFile sent successfully!\n";
    cout << "Filename: " << fileName << endl;
    cout << "Size: " << fileSize << " bytes\n";
}

int main() {

    WSADATA wsaData;

    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        cout << "WSAStartup failed.\n";
        return 1;
    }

    SOCKET clientSocket = socket(
        AF_INET, SOCK_STREAM, IPPROTO_TCP
    );

    if (clientSocket == INVALID_SOCKET) {
        cout << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddress = {};

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);

    // Windows-compatible IPv4 address conversion
    serverAddress.sin_addr.s_addr = inet_addr("127.0.0.1");

    cout << "Connecting to server...\n";

    if (connect(clientSocket,
                reinterpret_cast<sockaddr*>(&serverAddress),
                sizeof(serverAddress)) == SOCKET_ERROR) {

        cout << "Connection failed: "
             << WSAGetLastError() << endl;

        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "\nConnected to server successfully!\n";

    int choice;

    do {
        cout << "\n====================================\n";
        cout << "     AUDIO / VIDEO FILE TRANSFER\n";
        cout << "====================================\n";
        cout << "1. Send Audio File\n";
        cout << "2. Send Video File\n";
        cout << "3. Exit\n";
        cout << "====================================\n";
        cout << "Enter your choice: ";

        if (!(cin >> choice)) {
            cout << "Invalid input.\n";
            closesocket(clientSocket);
            WSACleanup();
            return 1;
        }

        cin.ignore(10000, '\n');

        switch (choice) {

            case 1:
                sendFile(clientSocket, '1');
                break;

            case 2:
                sendFile(clientSocket, '2');
                break;

            case 3: {
                char exitChoice = '3';
                sendAll(clientSocket, &exitChoice, 1);
                cout << "\nExiting client...\n";
                break;
            }

            default:
                cout << "\nInvalid choice! Select 1, 2 or 3.\n";
        }

    } while (choice != 3);

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
