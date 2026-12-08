
#include <iostream>
#include <string>
#include <winsock2.h>

#pragma comment(lib, "Ws2_32.lib")

using namespace std;

int main() {

    WSADATA wsa;
    SOCKET senderSocket;
    sockaddr_in receiverAddress;

    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed.\n";
        return 1;
    }

    // Create UDP socket
    senderSocket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);

    if (senderSocket == INVALID_SOCKET) {
        cout << "Socket creation failed: "
             << WSAGetLastError() << endl;
        WSACleanup();
        return 1;
    }

    // Configure receiver address
    receiverAddress.sin_family = AF_INET;
    receiverAddress.sin_port = htons(9091);
    receiverAddress.sin_addr.s_addr = inet_addr("127.0.0.1");

    // Set ACK timeout to 3 seconds
    DWORD timeout = 3000;

    if (setsockopt(
        senderSocket,
        SOL_SOCKET,
        SO_RCVTIMEO,
        (char*)&timeout,
        sizeof(timeout)) == SOCKET_ERROR) {

        cout << "Timeout configuration failed: "
             << WSAGetLastError() << endl;

        closesocket(senderSocket);
        WSACleanup();
        return 1;
    }

    int sequenceNumber = 0;
    string message;

    cout << "====================================\n";
    cout << "        ONE BIT ARQ SENDER\n";
    cout << "====================================\n";

    cout << "Sender started successfully.\n";
    cout << "Destination: 127.0.0.1:9091\n";
    cout << "Timeout: 3 seconds\n\n";

    cout << "Enter 'exit' to stop.\n\n";

    while (true) {

        cout << "Enter message: ";
        getline(cin, message);

        if (message == "exit") {
            break;
        }

        // Create DATA packet
        string packet =
            "DATA|" + to_string(sequenceNumber) + "|" + message;

        bool acknowledged = false;

        int attempts = 0;

        while (!acknowledged) {

            attempts++;

            cout << "\nSending DATA Frame "
                 << sequenceNumber << endl;

            cout << "Attempt: " << attempts << endl;

            // Send DATA packet
            int sent = sendto(
                senderSocket,
                packet.c_str(),
                (int)packet.length(),
                0,
                (sockaddr*)&receiverAddress,
                sizeof(receiverAddress)
            );

            if (sent == SOCKET_ERROR) {

                cout << "DATA sending failed: "
                     << WSAGetLastError() << endl;

                continue;
            }

            cout << "DATA packet sent successfully.\n";
            cout << "Waiting for ACK...\n";

            char ackBuffer[1024];

            sockaddr_in ackAddress;
            int ackLength = sizeof(ackAddress);

            int received = recvfrom(
                senderSocket,
                ackBuffer,
                sizeof(ackBuffer) - 1,
                0,
                (sockaddr*)&ackAddress,
                &ackLength
            );

            if (received == SOCKET_ERROR) {

                int error = WSAGetLastError();

                if (error == WSAETIMEDOUT) {
                    cout << "ACK timeout!\n";
                    cout << "Retransmitting frame...\n";
                }
                else {
                    cout << "ACK receive error: "
                         << error << endl;
                }

                continue;
            }

            ackBuffer[received] = '\0';

            string ack(ackBuffer);

            string expectedACK =
                "ACK|" + to_string(sequenceNumber);

            if (ack == expectedACK) {

                cout << "ACK "
                     << sequenceNumber
                     << " received successfully.\n";

                acknowledged = true;

                // Toggle sequence number
                sequenceNumber = 1 - sequenceNumber;

            }
            else {

                cout << "Incorrect ACK received: "
                     << ack << endl;

                cout << "Retransmitting frame...\n";
            }
        }

        cout << "Frame transmission completed.\n";
        cout << "------------------------------------\n\n";
    }

    cout << "\nSender stopped.\n";

    closesocket(senderSocket);
    WSACleanup();

    return 0;
}
