
#include <iostream>
#include <string>
#include <vector>
#include <chrono>
#include <winsock2.h>

#pragma comment(lib, "Ws2_32.lib")

using namespace std;
using namespace chrono;

const int WINDOW_SIZE = 4;
const int PORT = 9093;
const int TIMEOUT = 3000;

// Send an individual DATA frame
bool sendFrame(
    SOCKET sock,
    sockaddr_in &receiver,
    int sequence,
    const string &message
) {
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
        cout << "Send error: "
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

    // Configure receiver
    receiverAddress.sin_family = AF_INET;
    receiverAddress.sin_port = htons(PORT);
    receiverAddress.sin_addr.s_addr = inet_addr("127.0.0.1");

    // Set ACK receive timeout
    DWORD timeout = 200;

    setsockopt(
        senderSocket,
        SOL_SOCKET,
        SO_RCVTIMEO,
        (char*)&timeout,
        sizeof(timeout)
    );

    cout << "====================================\n";
    cout << "     SELECTIVE REPEAT ARQ SENDER\n";
    cout << "====================================\n";

    cout << "Sender started successfully.\n";
    cout << "Window Size: " << WINDOW_SIZE << endl;
    cout << "Receiver: 127.0.0.1:" << PORT << endl;
    cout << "Frame Timeout: " << TIMEOUT << " ms\n\n";

    int totalFrames;

    cout << "Enter total number of frames: ";
    cin >> totalFrames;

    if (totalFrames <= 0 || totalFrames > 1000) {
        cout << "Invalid number of frames.\n";
        closesocket(senderSocket);
        WSACleanup();
        return 1;
    }

    vector<string> messages(totalFrames);
    vector<bool> acknowledged(totalFrames, false);
    vector<bool> sent(totalFrames, false);

    vector<steady_clock::time_point> sendTime(totalFrames);

    cin.ignore();

    for (int i = 0; i < totalFrames; i++) {
        cout << "Enter message for Frame " << i << ": ";
        getline(cin, messages[i]);
    }

    int base = 0;
    int nextSequence = 0;

    cout << "\nStarting Selective Repeat transmission...\n\n";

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

            sent[nextSequence] = true;
            sendTime[nextSequence] = steady_clock::now();

            nextSequence++;
        }

        // Receive ACK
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

        if (received != SOCKET_ERROR) {

            ackBuffer[received] = '\0';

            string ack(ackBuffer);

            size_t separator = ack.find('|');

            if (separator != string::npos &&
                ack.substr(0, separator) == "ACK") {

                try {
                    int ackNumber = stoi(ack.substr(separator + 1));

                    if (ackNumber >= base &&
                        ackNumber < nextSequence &&
                        !acknowledged[ackNumber]) {

                        acknowledged[ackNumber] = true;

                        cout << "\nACK received for Frame "
                             << ackNumber << endl;
                    }
                    else {
                        cout << "\nDuplicate or invalid ACK: "
                             << ack << endl;
                    }
                }
                catch (...) {
                    cout << "Invalid ACK number.\n";
                }
            }
        }

        // Check timeout for each unacknowledged frame
        auto currentTime = steady_clock::now();

        for (int i = base; i < nextSequence; i++) {

            auto elapsed = duration_cast<milliseconds>(
                currentTime - sendTime[i]
            ).count();

            if (sent[i] &&
                !acknowledged[i] &&
                elapsed >= TIMEOUT) {

                cout << "\nTIMEOUT for Frame "
                     << i << endl;

                cout << "Retransmitting only Frame "
                     << i << "...\n";

                if (sendFrame(
                    senderSocket,
                    receiverAddress,
                    i,
                    messages[i])) {

                    sendTime[i] = steady_clock::now();
                }
            }
        }

        // Slide the window
        while (base < totalFrames && acknowledged[base]) {
            base++;
        }

        cout << "Current Window Base: "
             << base << endl;
    }

    cout << "\n====================================\n";
    cout << "ALL FRAMES TRANSMITTED SUCCESSFULLY\n";
    cout << "SELECTIVE REPEAT COMPLETED\n";
    cout << "====================================\n";

    closesocket(senderSocket);
    WSACleanup();

    return 0;
}
