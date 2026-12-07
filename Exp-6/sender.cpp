#include <iostream>
#include <string>
#include <vector>
#include <winsock2.h>
#pragma comment(lib, "Ws2_32.lib")
using namespace std;
const int WINDOW_SIZE = 4;
const int PORT = 9092;
const int TIMEOUT = 3000;
bool sendFrame(SOCKET sock,
               sockaddr_in &receiver,
               int sequence,
               const string &message) {
    string packet = "DATA|" +
                    to_string(sequence) + "|" +
                    message;
    int sent = sendto(
        sock,
        packet.c_str(),
        (int)packet.length(),
        0,
        (sockaddr*)&receiver,
        sizeof(receiver)
    );
    if (sent == SOCKET_ERROR) {
        cout << "Send failed: "
             << WSAGetLastError() << endl;
        return false;
    }
    cout << "Sent DATA Frame: " << sequence << endl;
    return true;
}
int main() {
    WSADATA wsa;
    SOCKET senderSocket;
    sockaddr_in receiverAddress;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed.\n";
        return 1;
    }
    senderSocket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (senderSocket == INVALID_SOCKET) {
        cout << "Socket creation failed: "
             << WSAGetLastError() << endl;
        WSACleanup();
        return 1;
    }
    receiverAddress.sin_family = AF_INET;
    receiverAddress.sin_port = htons(PORT);
    receiverAddress.sin_addr.s_addr = inet_addr("127.0.0.1");

    // Configure ACK timeout
    DWORD timeout = TIMEOUT;

    if (setsockopt(
        senderSocket,
        SOL_SOCKET,
        SO_RCVTIMEO,
        (char*)&timeout,
        sizeof(timeout)) == SOCKET_ERROR) {

        cout << "Timeout configuration failed.\n";

        closesocket(senderSocket);
        WSACleanup();
        return 1;
    }

    cout << "====================================\n";
    cout << "        GO-BACK-N ARQ SENDER\n";
    cout << "====================================\n";

    cout << "Sender started successfully.\n";
    cout << "Window Size: " << WINDOW_SIZE << endl;
    cout << "Receiver: 127.0.0.1:" << PORT << endl;
    cout << "Timeout: " << TIMEOUT << " ms\n\n";

    int totalFrames;

    cout << "Enter total number of frames: ";
    cin >> totalFrames;

    if (totalFrames <= 0) {
        cout << "Invalid number of frames.\n";
        closesocket(senderSocket);
        WSACleanup();
        return 1;
    }

    vector<string> messages(totalFrames);

    cin.ignore();

    for (int i = 0; i < totalFrames; i++) {

        cout << "Enter message for Frame "
             << i << ": ";

        getline(cin, messages[i]);
    }

    // Sliding window variables
    int base = 0;
    int nextSequence = 0;

    cout << "\nStarting Go-Back-N transmission...\n\n";

    while (base < totalFrames) {

        // Send frames within the current window
        while (nextSequence < base + WINDOW_SIZE &&
               nextSequence < totalFrames) {

            if (!sendFrame(
                senderSocket,
                receiverAddress,
                nextSequence,
                messages[nextSequence])) {

                closesocket(senderSocket);
                WSACleanup();
                return 1;
            }

            nextSequence++;
        }

        cout << "\nCurrent Window: ["
             << base << " - "
             << nextSequence - 1 << "]\n";

        cout << "Waiting for cumulative ACK...\n";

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

                cout << "\nACK TIMEOUT!\n";
                cout << "Go-Back-N retransmission started.\n";
                cout << "Retransmitting all unacknowledged frames:\n";

                // Retransmit every outstanding frame
                for (int i = base; i < nextSequence; i++) {

                    sendFrame(
                        senderSocket,
                        receiverAddress,
                        i,
                        messages[i]
                    );
                }

                cout << "\nRetransmission completed.\n\n";
            }
            else {

                cout << "ACK receive error: "
                     << error << endl;
            }

            continue;
        }

        ackBuffer[received] = '\0';

        string ack(ackBuffer);

        // Expected ACK format: ACK|nextExpectedSequence
        size_t separator = ack.find('|');

        if (separator == string::npos ||
            ack.substr(0, separator) != "ACK") {

            cout << "Invalid ACK received.\n";
            continue;
        }

        int ackNumber;

        try {
            ackNumber = stoi(ack.substr(separator + 1));
        }
        catch (...) {
            cout << "Invalid ACK number.\n";
            continue;
        }

        cout << "Received Cumulative ACK: "
             << ackNumber << endl;

        // ACK number indicates next expected frame
        if (ackNumber > base && ackNumber <= nextSequence) {

            base = ackNumber;

            cout << "Window updated successfully.\n";
            cout << "New Base: " << base << endl;

        }
        else if (ackNumber == base) {

            cout << "No new frames acknowledged.\n";
            cout << "Receiver is still expecting Frame "
                 << base << endl;

        }
        else {

            cout << "Duplicate or invalid ACK ignored.\n";
        }

        cout << "------------------------------------\n\n";
    }

    cout << "\n====================================\n";
    cout << "ALL FRAMES TRANSMITTED SUCCESSFULLY\n";
    cout << "====================================\n";

    closesocket(senderSocket);
    WSACleanup();

    return 0;
}
