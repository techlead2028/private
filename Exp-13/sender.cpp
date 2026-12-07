
#include <iostream>
#include <fstream>
#include <string>
#include <cstring>
#include <cstdint>
#include <cstdio>
#include <vector>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <direct.h>

using namespace std;

#pragma pack(push, 1)
struct PacketHeader {
    uint8_t type;
    uint32_t seq;
    uint16_t size;
};
#pragma pack(pop)

const char* SERVER_IP = "127.0.0.1";

const int PORT = 5000;
const int CHUNK_SIZE = 1000;
const int MAX_RETRIES = 10;

bool sendReliable(
    SOCKET sock,
    sockaddr_in &server,
    uint8_t type,
    uint32_t seq,
    const char* data,
    uint16_t size
) {

    PacketHeader header;

    header.type = type;
    header.seq = seq;
    header.size = size;

    vector<char> packet(sizeof(header) + size);

    memcpy(packet.data(), &header, sizeof(header));

    if (size > 0) {
        memcpy(packet.data() + sizeof(header), data, size);
    }

    for (int attempt = 1; attempt <= MAX_RETRIES; attempt++) {

        sendto(
            sock,
            packet.data(),
            (int)packet.size(),
            0,
            (sockaddr*)&server,
            sizeof(server)
        );

        char ackBuffer[100];

        sockaddr_in from;
        int fromLen = sizeof(from);

        int bytes = recvfrom(
            sock,
            ackBuffer,
            sizeof(ackBuffer),
            0,
            (sockaddr*)&from,
            &fromLen
        );

        if (bytes >= (int)sizeof(PacketHeader)) {

            PacketHeader ack;

            memcpy(&ack, ackBuffer, sizeof(ack));

            if (bytes == (int)sizeof(PacketHeader) &&
                ack.type == 4 && ack.seq == seq) {
                return true;
            }
        }

        cout << "\nRetrying packet " << seq
             << " - Attempt " << attempt << "\n";
    }

    cout << "\nTransmission failed for packet "
         << seq << "\n";

    return false;
}

bool sendFile(
    SOCKET sock,
    sockaddr_in &server,
    const string &filepath
) {

    ifstream file(filepath.c_str(), ios::binary);

    if (!file.is_open()) {
        cout << "Cannot open file: " << filepath << "\n";
        return false;
    }

    file.seekg(0, ios::end);

    uint64_t fileSize = (uint64_t)file.tellg();

    file.seekg(0, ios::beg);

    size_t position = filepath.find_last_of("/\\");

    string filename = (position == string::npos)
                      ? filepath
                      : filepath.substr(position + 1);

    if (filename.empty() || filename.size() > 255) {
        cout << "Invalid filename!\n";
        return false;
    }

    cout << "\n====================================\n";
    cout << "Sending file: " << filename << "\n";
    cout << "File size: " << fileSize << " bytes\n";

    // Prepare metadata.
    uint16_t nameLength = (uint16_t)filename.size();

    vector<char> metadata(2 + nameLength + 8);

    memcpy(metadata.data(), &nameLength, 2);

    memcpy(metadata.data() + 2,
           filename.c_str(), nameLength);

    memcpy(metadata.data() + 2 + nameLength,
           &fileSize, 8);

    // Send metadata packet.
    if (!sendReliable(
        sock, server, 1, 0,
        metadata.data(), (uint16_t)metadata.size()
    )) {
        file.close();
        return false;
    }

    char buffer[CHUNK_SIZE];

    uint32_t seq = 1;

    while (true) {

        file.read(buffer, CHUNK_SIZE);

        streamsize bytesRead = file.gcount();

        if (bytesRead <= 0)
            break;

        bool success = sendReliable(
            sock,
            server,
            2,
            seq,
            buffer,
            (uint16_t)bytesRead
        );

        if (!success) {
            file.close();
            return false;
        }

        cout << "\rPackets sent: " << seq << flush;

        seq++;
    }

    file.close();

    cout << "\nSending completion packet...\n";

    // Send END packet.
    if (!sendReliable(
        sock, server, 3, seq, NULL, 0
    )) {
        return false;
    }

    cout << "Successfully sent: " << filename << "\n";

    return true;
}

int main() {
    cout << "====================================\n";
    cout << "           UDP FILE SENDER\n";
    cout << "====================================\n";

    WSADATA wsa;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed!\n";
        return 1;
    }

    SOCKET clientSocket = socket(
        AF_INET,
        SOCK_DGRAM,
        IPPROTO_UDP
    );

    if (clientSocket == INVALID_SOCKET) {
        cout << "Socket creation failed!\n";
        WSACleanup();
        return 1;
    }

    // Set acknowledgement timeout to 1 second.
    DWORD timeout = 1000;

    setsockopt(
        clientSocket,
        SOL_SOCKET,
        SO_RCVTIMEO,
        (const char*)&timeout,
        sizeof(timeout)
    );

    sockaddr_in server;

    memset(&server, 0, sizeof(server));

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);

    server.sin_addr.s_addr = inet_addr(SERVER_IP);

    if (server.sin_addr.s_addr == INADDR_NONE) {

        cout << "Invalid IP address!\n";

        closesocket(clientSocket);
        WSACleanup();

        return 1;
    }

    cout << "Receiver IP: " << SERVER_IP << "\n";
    cout << "Receiver Port: " << PORT << "\n";

    while (true) {
        cout << "\nChoose an option:\n";
        cout << "1. Enter file path to send\n";
        cout << "2. Exit\n";
        cout << "Choice: " << flush;

        string choice;
        getline(cin, choice);

        if (choice == "2")
            break;

        if (choice != "1") {
            cout << "Invalid choice. Enter 1 or 2.\n";
            continue;
        }

        cout << "Enter the file path to send: " << flush;

        string filepath;
        getline(cin, filepath);

        if (filepath.size() >= 2 &&
            filepath.front() == '"' &&
            filepath.back() == '"') {
            filepath = filepath.substr(1, filepath.size() - 2);
        }

        if (filepath.empty()) {
            cout << "\nNo file path entered.\n";
            continue;
        }

        ifstream check(filepath.c_str(), ios::binary);
        if (!check.is_open()) {
            cout << "\nFile not found: " << filepath << "\n";
            continue;
        }
        check.close();

        cout << "\n====================================\n";

        if (sendFile(clientSocket, server, filepath)) {
            cout << "\nFile sent successfully!\n";
        }
        else {
            cout << "\nFile could not be transferred.\n";
        }
    }

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
