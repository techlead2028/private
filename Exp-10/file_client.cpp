
#include <iostream>
#include <winsock2.h>
#include <fstream>
#include <string>
#include <cstdint>
#include <algorithm>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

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

bool sendFile(SOCKET sock, const string& filePath) {

    // Extract filename
    size_t position = filePath.find_last_of("/\\");

    string filename = (position == string::npos)
                    ? filePath
                    : filePath.substr(position + 1);

    if (filename.empty() || filename == "." ||
        filename == ".." ||
        filename.find('\n') != string::npos ||
        filename.find('\r') != string::npos) {

        cout << "Invalid filename!" << endl;
        return true;
    }

    // Open file
    ifstream input(filePath.c_str(), ios::binary);

    if (!input) {
        cout << "File not found or cannot be opened!" << endl;
        return true;
    }

    // Find file size
    input.seekg(0, ios::end);
    streamoff fileSize = input.tellg();
    input.seekg(0, ios::beg);

    if (fileSize < 0) {
        cout << "Unable to determine file size!" << endl;
        return true;
    }

    cout << "\nFile: " << filename << endl;
    cout << "Size: " << fileSize << " bytes" << endl;

    // Send file header
    string header = filename + " " +
                    to_string(static_cast<uint64_t>(fileSize)) + "\n";

    if (!sendAll(sock, header.c_str(),
                 static_cast<int>(header.size()))) {

        cout << "Header transmission failed!" << endl;
        return false;
    }

    // Send file data
    char buffer[4096];
    uint64_t totalSent = 0;
    bool success = true;

    while (totalSent < static_cast<uint64_t>(fileSize)) {

        uint64_t remaining =
            static_cast<uint64_t>(fileSize) - totalSent;

        int chunkSize = static_cast<int>(
            min<uint64_t>(sizeof(buffer), remaining));

        input.read(buffer, chunkSize);

        int bytesRead = static_cast<int>(input.gcount());

        if (bytesRead <= 0) {
            success = false;
            break;
        }

        if (!sendAll(sock, buffer, bytesRead)) {
            success = false;
            break;
        }

        totalSent += bytesRead;
    }

    input.close();

    if (!success || totalSent != static_cast<uint64_t>(fileSize)) {
        cout << "File sending failed!" << endl;
        return false;
    }

    // Receive server confirmation
    string response;

    if (!receiveLine(sock, response)) {
        cout << "Server confirmation not received!" << endl;
        return false;
    }

    cout << "\nServer: " << response << endl;

    if (response.find("OK:") == 0) {
        cout << "File transferred successfully!" << endl;
    }
    else {
        cout << "File transfer was rejected!" << endl;
    }

    return true;
}

int main() {

    WSADATA wsa;
    SOCKET clientSocket;
    sockaddr_in serverAddress;

    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed!" << endl;
        return 1;
    }

    // Create socket
    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Socket creation failed!" << endl;
        WSACleanup();
        return 1;
    }

    // Configure server
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(8081);
    serverAddress.sin_addr.s_addr = inet_addr("127.0.0.1");

    // Connect
    if (connect(clientSocket, (sockaddr*)&serverAddress,
                sizeof(serverAddress)) == SOCKET_ERROR) {

        cout << "Connection failed!" << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "\nConnected to TCP File Server!" << endl;

    int choice;

    // Main menu
    while (true) {

        cout << "\n==================================" << endl;
        cout << "       TCP FILE TRANSFER          " << endl;
        cout << "==================================" << endl;
        cout << "1. Send File" << endl;
        cout << "2. Exit" << endl;
        cout << "==================================" << endl;

        cout << "Enter your choice: ";

        if (!(cin >> choice)) {
            cout << "Invalid input!" << endl;
            break;
        }

        cin.ignore(10000, '\n');

        if (choice == 1) {

            string filePath;

            cout << "Enter file path: ";
            getline(cin, filePath);

            if (!sendFile(clientSocket, filePath)) {
                cout << "Connection lost. Exiting..." << endl;
                break;
            }
        }
        else if (choice == 2) {

            cout << "Closing connection..." << endl;

            string exitMessage = "QUIT\n";

            sendAll(clientSocket, exitMessage.c_str(),
                    static_cast<int>(exitMessage.size()));

            break;
        }
        else {
            cout << "Invalid choice! Please select 1 or 2." << endl;
        }
    }

    closesocket(clientSocket);
    WSACleanup();

    cout << "Client closed." << endl;

    return 0;
}
