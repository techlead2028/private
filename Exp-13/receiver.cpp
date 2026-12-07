
#include <iostream>
#include <fstream>
#include <string>
#include <cstring>
#include <cstdint>
#include <cstdio>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <direct.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

#pragma pack(push, 1)
struct PacketHeader {
    uint8_t type;       // 1 = META, 2 = DATA, 3 = END, 4 = ACK
    uint32_t seq;
    uint16_t size;
};
#pragma pack(pop)

const int PORT = 5000;
const int BUFFER_SIZE = 1200;
const int MAX_FILES = 1;

void sendACK(SOCKET sock, const sockaddr_in& client,
             int clientLen, uint32_t seq) {
    PacketHeader ack{};
    ack.type = 4;
    ack.seq = seq;
    ack.size = 0;

    sendto(sock, (const char*)&ack, sizeof(ack), 0,
           (const sockaddr*)&client, clientLen);
}

int main() {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed\n";
        return 1;
    }

    SOCKET serverSocket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (serverSocket == INVALID_SOCKET) {
        cout << "Socket creation failed\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket, (sockaddr*)&server, sizeof(server)) == SOCKET_ERROR) {
        cout << "Bind failed. Port may already be in use.\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    _mkdir("received_files");

    cout << "====================================\n";
    cout << "          UDP FILE RECEIVER\n";
    cout << "====================================\n";
    cout << "Listening on port: " << PORT << "\n";
    cout << "Waiting for sender...\n\n";

    ofstream output;
    string filename;
    uint64_t expectedFileSize = 0;
    uint64_t receivedFileSize = 0;
    uint32_t expectedSeq = 0;
    uint32_t lastCompletedSeq = 0;
    bool active = false;
    bool hasCompletedFile = false;
    int completedFiles = 0;

    while (completedFiles < MAX_FILES) {
        char buffer[BUFFER_SIZE];
        sockaddr_in client{};
        int clientLen = sizeof(client);

        int bytes = recvfrom(serverSocket, buffer, BUFFER_SIZE, 0,
                             (sockaddr*)&client, &clientLen);
        if (bytes < (int)sizeof(PacketHeader))
            continue;

        PacketHeader header;
        memcpy(&header, buffer, sizeof(header));

        if (header.size > BUFFER_SIZE - (int)sizeof(PacketHeader) ||
            bytes != (int)sizeof(PacketHeader) + header.size)
            continue;

        if (header.type == 1) {
            if (header.seq != 0 || header.size < 10)
                continue;

            if (active && expectedSeq == 1) {
                sendACK(serverSocket, client, clientLen, 0);
                continue;
            }

            uint16_t nameLength;
            memcpy(&nameLength, buffer + sizeof(PacketHeader), 2);

            if (nameLength == 0 ||
                nameLength > 255 ||
                header.size != 2 + nameLength + 8)
                continue;

            char nameBuffer[256];
            memcpy(nameBuffer, buffer + sizeof(PacketHeader) + 2, nameLength);
            nameBuffer[nameLength] = '\0';
            filename = nameBuffer;

            size_t position = filename.find_last_of("/\\");
            if (position != string::npos)
                filename = filename.substr(position + 1);
            if (filename.empty())
                continue;

            memcpy(&expectedFileSize,
                   buffer + sizeof(PacketHeader) + 2 + nameLength, 8);
            if (expectedFileSize > 0 && header.size < 10)
                continue;

            receivedFileSize = 0;
            expectedSeq = 1;

            if (output.is_open())
                output.close();

            string outputPath = "received_files\\" + filename;
            output.open(outputPath.c_str(), ios::binary | ios::trunc);
            if (!output.is_open()) {
                cout << "Cannot create file: " << outputPath << "\n";
                expectedSeq = 0;
                continue;
            }

            active = true;
            cout << "\nReceiving: " << filename << "\n";
            cout << "Expected size: " << expectedFileSize << " bytes\n";
            sendACK(serverSocket, client, clientLen, 0);
        }
        else if (header.type == 2) {
            if (active && header.seq == expectedSeq - 1) {
                sendACK(serverSocket, client, clientLen, header.seq);
                continue;
            }

            if (!active || !output.is_open() || header.seq != expectedSeq)
                continue;

            if (receivedFileSize + header.size > expectedFileSize)
                continue;

            output.write(buffer + sizeof(PacketHeader), header.size);
            if (!output.good()) {
                cout << "\nFile writing error\n";
                output.close();
                active = false;
                expectedSeq = 0;
                continue;
            }

            receivedFileSize += header.size;
            expectedSeq++;
            sendACK(serverSocket, client, clientLen, header.seq);
            cout << "\rReceived bytes: " << receivedFileSize << flush;
        }
        else if (header.type == 3) {
            if (!active &&
                hasCompletedFile &&
                header.seq == lastCompletedSeq) {
                sendACK(serverSocket, client, clientLen, header.seq);
                continue;
            }

            if (!active || !output.is_open() || header.seq != expectedSeq)
                continue;

            output.close();

            if (receivedFileSize == expectedFileSize) {
                cout << "\n\nFile received successfully: " << filename << "\n";
                completedFiles++;
                lastCompletedSeq = header.seq;
                hasCompletedFile = true;
                cout << "Files completed: "
                     << completedFiles << "/" << MAX_FILES << "\n";
                cout << "------------------------------------\n";
            }
            else {
                cout << "\nFile size mismatch: " << filename << "\n";
                remove(("received_files\\" + filename).c_str());
            }

            sendACK(serverSocket, client, clientLen, header.seq);
            active = false;
            expectedSeq = 0;
        }
    }

    cout << "\nAll files received successfully!\n";
    cout << "Check the received_files folder.\n";

    if (output.is_open())
        output.close();
    closesocket(serverSocket);
    WSACleanup();
    return 0;
}
