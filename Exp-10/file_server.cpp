
#include <iostream>
#include <winsock2.h>
#include <fstream>
#include <string>
#include <cstdint>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <direct.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

bool receiveAll(SOCKET sock, char* buffer, int length) {
    int total = 0;

    while (total < length) {
        int received = recv(sock, buffer + total,
                            length - total, 0);

        if (received <= 0)
            return false;

        total += received;
    }

    return true;
}

bool sendAll(SOCKET sock, const char* data, int length) {
    int total = 0;

    while (total < length) {
        int sent = send(sock, data + total,
                        length - total, 0);

        if (sent <= 0)
            return false;

        total += sent;
    }

    return true;
}

bool receiveLine(SOCKET sock, string& line) {
    char ch;

    while (true) {
        if (!receiveAll(sock, &ch, 1))
            return false;

        if (ch == '\n')
            return true;

        if (line.size() >= 512)
            return false;

        line += ch;
    }
}

bool sendResponse(SOCKET sock, const string& response) {
    string message = response + "\n";
    return sendAll(sock, message.c_str(),
                   static_cast<int>(message.size()));
}

int main() {

    WSADATA wsa;
    SOCKET serverSocket, clientSocket;
    sockaddr_in serverAddress, clientAddress;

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

    // Configure server
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(8081);
    serverAddress.sin_addr.s_addr = INADDR_ANY;

    // Bind
    if (bind(serverSocket, (sockaddr*)&serverAddress,
             sizeof(serverAddress)) == SOCKET_ERROR) {
        cout << "Bind failed!" << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    // Listen
    if (listen(serverSocket, 5) == SOCKET_ERROR) {
        cout << "Listen failed!" << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "==================================" << endl;
    cout << "       TCP FILE SERVER            " << endl;
    cout << "==================================" << endl;
    cout << "Waiting for client..." << endl;

    int clientSize = sizeof(clientAddress);

    // Accept client
    clientSocket = accept(serverSocket,
                          (sockaddr*)&clientAddress,
                          &clientSize);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Connection failed!" << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Client connected successfully!" << endl;

    // Create destination folder
    _mkdir("received_files");

    // Continuous file transfer loop
    while (true) {

        string header;

        cout << "\nWaiting for next file..." << endl;

        if (!receiveLine(clientSocket, header)) {
            cout << "Client disconnected." << endl;
            break;
        }

        // Exit command
        if (header == "QUIT") {
            cout << "Client requested termination." << endl;
            break;
        }

        // Extract filename and size
        size_t separator = header.rfind(' ');

        if (separator == string::npos) {
            sendResponse(clientSocket, "ERROR: Invalid header");
            break;
        }

        string filename = header.substr(0, separator);
        string sizeText = header.substr(separator + 1);

        uint64_t fileSize = 0;

        try {
            size_t used = 0;
            fileSize = stoull(sizeText, &used);

            if (used != sizeText.size())
                throw invalid_argument("Invalid size");
        }
        catch (...) {
            sendResponse(clientSocket, "ERROR: Invalid file size");
            break;
        }

        // Remove any directory path
        size_t position = filename.find_last_of("/\\");

        if (position != string::npos)
            filename = filename.substr(position + 1);

        if (filename.empty() || filename == "." ||
            filename == ".." ||
            filename.find('\n') != string::npos ||
            filename.find('\r') != string::npos) {

            sendResponse(clientSocket, "ERROR: Invalid filename");
            break;
        }

        cout << "\nReceiving: " << filename << endl;
        cout << "File size: " << fileSize << " bytes" << endl;

        string outputPath = "received_files/" + filename;

        ofstream output(outputPath.c_str(), ios::binary);

        if (!output) {
            cout << "Cannot create file!" << endl;
            sendResponse(clientSocket, "ERROR: Cannot create file");
            break;
        }

        char buffer[4096];
        uint64_t totalReceived = 0;
        bool success = true;

        // Receive file data
        while (totalReceived < fileSize) {

            int chunkSize = static_cast<int>(
                min<uint64_t>(sizeof(buffer),
                              fileSize - totalReceived));

            int received = recv(clientSocket, buffer,
                                chunkSize, 0);

            if (received <= 0) {
                success = false;
                break;
            }

            output.write(buffer, received);

            if (!output) {
                success = false;
                break;
            }

            totalReceived += received;
        }

        output.close();

        if (success && totalReceived == fileSize) {

            cout << "File received successfully!" << endl;
            cout << "Saved at: " << outputPath << endl;

            if (!sendResponse(clientSocket, "OK: File received successfully")) {
                cout << "Confirmation sending failed!" << endl;
                break;
            }

        }
        else {

            cout << "File transfer failed!" << endl;
            remove(outputPath.c_str());
            sendResponse(clientSocket, "ERROR: File transfer failed");
            break;
        }
    }

    cout << "\nClosing connection..." << endl;

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    cout << "Server closed." << endl;

    return 0;
}
