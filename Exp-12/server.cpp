
#include <iostream>
#include <fstream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <algorithm>
#include <cstdint>

#pragma comment(lib, "Ws2_32.lib")

using namespace std;

#define PORT 8080
#define BUFFER_SIZE 4096

// Receive exact number of bytes
bool receiveAll(SOCKET clientSocket, char* buffer, int size) {

    int totalReceived = 0;

    while (totalReceived < size) {

        int bytesReceived = recv(
            clientSocket,
            buffer + totalReceived,
            size - totalReceived,
            0
        );

        if (bytesReceived <= 0)
            return false;

        totalReceived += bytesReceived;
    }

    return true;
}

// Receive audio or video file
bool receiveFile(SOCKET clientSocket) {

    char fileNameBuffer[256] = {};

    uint32_t nameLength;

    if (!receiveAll(clientSocket,
                    reinterpret_cast<char*>(&nameLength),
                    sizeof(nameLength))) {
        return false;
    }

    nameLength = ntohl(nameLength);

    if (nameLength == 0 || nameLength >= 256) {
        cout << "Invalid filename length.\n";
        return false;
    }

    if (!receiveAll(clientSocket, fileNameBuffer, nameLength))
        return false;

    string fileName(fileNameBuffer, nameLength);

    // Remove directory components
    size_t position = fileName.find_last_of("/\\");

    if (position != string::npos)
        fileName = fileName.substr(position + 1);

    if (fileName.empty() || fileName == "." || fileName == "..") {
        cout << "Invalid filename.\n";
        return false;
    }

    uint64_t networkFileSize;

    if (!receiveAll(clientSocket,
                    reinterpret_cast<char*>(&networkFileSize),
                    sizeof(networkFileSize))) {
        return false;
    }

    // Convert 64-bit file size from network byte order
    uint64_t fileSize = 0;

    for (int i = 0; i < 8; i++) {
        fileSize = (fileSize << 8) |
                   ((networkFileSize >> (i * 8)) & 0xFF);
    }

    // Store all received files in received folder
    string outputPath = "received/" + fileName;

    ofstream outputFile(outputPath, ios::binary);

    if (!outputFile) {
        cout << "Unable to create output file: "
             << outputPath << endl;
        return false;
    }

    char buffer[BUFFER_SIZE];

    uint64_t totalReceived = 0;

    cout << "\nReceiving file: " << fileName << endl;

    while (totalReceived < fileSize) {

        int chunkSize = static_cast<int>(
            min(static_cast<uint64_t>(BUFFER_SIZE),
                fileSize - totalReceived)
        );

        int bytesReceived = recv(
            clientSocket,
            buffer,
            chunkSize,
            0
        );

        if (bytesReceived <= 0) {

            cout << "Transfer interrupted.\n";

            outputFile.close();
            return false;
        }

        outputFile.write(buffer, bytesReceived);

        if (!outputFile) {
            cout << "File writing error.\n";
            outputFile.close();
            return false;
        }

        totalReceived += bytesReceived;
    }

    outputFile.close();

    cout << "\n====================================\n";
    cout << "       FILE RECEIVED SUCCESSFULLY\n";
    cout << "====================================\n";
    cout << "Filename : " << fileName << endl;
    cout << "File Size: " << fileSize << " bytes\n";
    cout << "Saved In : " << outputPath << endl;
    cout << "====================================\n";

    return true;
}

int main() {

    WSADATA wsaData;

    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        cout << "WSAStartup failed.\n";
        return 1;
    }

    SOCKET serverSocket = socket(
        AF_INET,
        SOCK_STREAM,
        IPPROTO_TCP
    );

    if (serverSocket == INVALID_SOCKET) {
        cout << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddress = {};

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);
    serverAddress.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (bind(serverSocket,
             reinterpret_cast<sockaddr*>(&serverAddress),
             sizeof(serverAddress)) == SOCKET_ERROR) {

        cout << "Bind failed: " << WSAGetLastError() << endl;

        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    if (listen(serverSocket, 5) == SOCKET_ERROR) {

        cout << "Listen failed.\n";

        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "====================================\n";
    cout << "       AUDIO / VIDEO FILE SERVER\n";
    cout << "====================================\n";
    cout << "Server listening on port " << PORT << endl;
    cout << "Storage folder: received/\n";
    cout << "Waiting for client connection...\n";

    SOCKET clientSocket = accept(
        serverSocket,
        nullptr,
        nullptr
    );

    if (clientSocket == INVALID_SOCKET) {

        cout << "Client connection failed.\n";
    }
    else {

        cout << "\nClient connected successfully!\n";

        while (true) {

            char choice;

            if (!receiveAll(clientSocket, &choice, 1)) {
                cout << "\nClient disconnected.\n";
                break;
            }

            if (choice == '1') {

                cout << "\nAudio file transfer selected.\n";

                if (!receiveFile(clientSocket))
                    break;
            }
            else if (choice == '2') {

                cout << "\nVideo file transfer selected.\n";

                if (!receiveFile(clientSocket))
                    break;
            }
            else if (choice == '3') {

                cout << "\nClient requested exit.\n";
                break;
            }
            else {

                cout << "\nInvalid client request.\n";
                break;
            }
        }

        closesocket(clientSocket);
    }

    closesocket(serverSocket);
    WSACleanup();

    cout << "\nServer stopped.\n";

    return 0;
}
