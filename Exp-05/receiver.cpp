
#include <iostream>
#include <string>
#include <winsock2.h>

#pragma comment(lib, "Ws2_32.lib")

using namespace std;

int main() {

    WSADATA wsa;
    SOCKET receiverSocket;
    sockaddr_in receiverAddress, senderAddress;

    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed.\n";
        return 1;
    }

    // Create UDP socket
    receiverSocket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);

    if (receiverSocket == INVALID_SOCKET) {
        cout << "Socket creation failed: "
             << WSAGetLastError() << endl;
        WSACleanup();
        return 1;
    }

    // Configure receiver address
    receiverAddress.sin_family = AF_INET;
    receiverAddress.sin_port = htons(9091);
    receiverAddress.sin_addr.s_addr = htonl(INADDR_ANY);

    // Bind socket
    if (bind(receiverSocket,
             (sockaddr*)&receiverAddress,
             sizeof(receiverAddress)) == SOCKET_ERROR) {

        cout << "Bind failed: "
             << WSAGetLastError() << endl;

        closesocket(receiverSocket);
        WSACleanup();
        return 1;
    }

    cout << "====================================\n";
    cout << "       ONE BIT ARQ RECEIVER\n";
    cout << "====================================\n";
    cout << "Receiver started successfully.\n";
    cout << "IP Address: 127.0.0.1\n";
    cout << "Port: 9091\n";
    cout << "Waiting for DATA frames...\n\n";

    int expectedSequence = 0;
    char buffer[1024];

    while (true) {

        int senderLength = sizeof(senderAddress);

        int bytesReceived = recvfrom(
            receiverSocket,
            buffer,
            sizeof(buffer) - 1,
            0,
            (sockaddr*)&senderAddress,
            &senderLength
        );

        if (bytesReceived == SOCKET_ERROR) {
            cout << "Receive error: "
                 << WSAGetLastError() << endl;
            continue;
        }

        buffer[bytesReceived] = '\0';

        string packet(buffer);

        // Expected format: DATA|sequence|message
        size_t first = packet.find('|');
        size_t second = packet.find('|', first == string::npos
                                      ? 0 : first + 1);

        if (first == string::npos || second == string::npos ||
            packet.substr(0, first) != "DATA") {

            cout << "Invalid DATA packet received.\n";
            continue;
        }

        int sequence;

        try {
            sequence = stoi(packet.substr(first + 1,
                                          second - first - 1));
        }
        catch (...) {
            cout << "Invalid sequence number.\n";
            continue;
        }

        if (sequence != 0 && sequence != 1) {
            cout << "Invalid sequence number.\n";
            continue;
        }

        string message = packet.substr(second + 1);

        cout << "DATA frame received.\n";
        cout << "Sequence Number: " << sequence << endl;

        if (sequence == expectedSequence) {

            cout << "New frame accepted.\n";
            cout << "Message: " << message << endl;

            // Toggle expected sequence
            expectedSequence = 1 - expectedSequence;

        }
        else {

            cout << "Duplicate frame detected.\n";
            cout << "Data will not be delivered again.\n";
        }

        // Send ACK for the received sequence number.
        // For a duplicate, this is the previous ACK.
        string ack = "ACK|" + to_string(sequence);

        int sent = sendto(
            receiverSocket,
            ack.c_str(),
            (int)ack.length(),
            0,
            (sockaddr*)&senderAddress,
            senderLength
        );

        if (sent == SOCKET_ERROR) {
            cout << "ACK sending failed: "
                 << WSAGetLastError() << endl;
        }
        else {
            cout << "ACK " << sequence << " sent successfully.\n";
        }

        cout << "------------------------------------\n\n";
    }

    closesocket(receiverSocket);
    WSACleanup();

    return 0;
}
