
#include <iostream>
#include <string>
#include <vector>
#include <winsock2.h>

#pragma comment(lib, "Ws2_32.lib")

using namespace std;

const int WINDOW_SIZE = 4;
const int PORT = 9093;

int main() {

    WSADATA wsa;
    SOCKET receiverSocket;

    sockaddr_in receiverAddress, senderAddress;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed.\n";
        return 1;
    }

    receiverSocket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);

    if (receiverSocket == INVALID_SOCKET) {
        cout << "Socket creation failed: "
             << WSAGetLastError() << endl;
        WSACleanup();
        return 1;
    }

    receiverAddress.sin_family = AF_INET;
    receiverAddress.sin_port = htons(PORT);
    receiverAddress.sin_addr.s_addr = htonl(INADDR_ANY);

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
    cout << "    SELECTIVE REPEAT RECEIVER\n";
    cout << "====================================\n";
    cout << "Receiver started successfully.\n";
    cout << "Listening on port " << PORT << "...\n\n";

    int base = 0;

    vector<bool> received(1000, false);
    vector<string> buffer(1000);

    char packetBuffer[1024];

    while (true) {

        int senderLength = sizeof(senderAddress);

        int bytesReceived = recvfrom(
            receiverSocket,
            packetBuffer,
            sizeof(packetBuffer) - 1,
            0,
            (sockaddr*)&senderAddress,
            &senderLength
        );

        if (bytesReceived == SOCKET_ERROR) {
            cout << "Receive error: "
                 << WSAGetLastError() << endl;
            continue;
        }

        packetBuffer[bytesReceived] = '\0';

        string packet(packetBuffer);

        size_t first = packet.find('|');
        size_t second = packet.find('|',
                            first == string::npos ? 0 : first + 1);

        if (first == string::npos ||
            second == string::npos ||
            packet.substr(0, first) != "DATA") {

            cout << "Invalid DATA packet.\n";
            continue;
        }

        int sequence;

        try {
            sequence = stoi(packet.substr(
                first + 1, second - first - 1));
        }
        catch (...) {
            cout << "Invalid sequence number.\n";
            continue;
        }

        if (sequence < 0 || sequence >= 1000) {
            cout << "Sequence number out of range.\n";
            continue;
        }

        string message = packet.substr(second + 1);

        cout << "\nReceived DATA Frame: "
             << sequence << endl;

        // Check receiving window
        if (sequence >= base &&
            sequence < base + WINDOW_SIZE) {

            if (!received[sequence]) {

                received[sequence] = true;
                buffer[sequence] = message;

                cout << "Frame accepted and buffered.\n";
                cout << "Message: " << message << endl;

            } else {

                cout << "Duplicate frame received.\n";
            }

            // Send individual ACK
            string ack = "ACK|" + to_string(sequence);

            sendto(
                receiverSocket,
                ack.c_str(),
                (int)ack.length(),
                0,
                (sockaddr*)&senderAddress,
                senderLength
            );

            cout << "ACK " << sequence << " sent.\n";

            // Deliver consecutive buffered frames
            while (base < 1000 && received[base]) {

                cout << "Delivering Frame "
                     << base << " to application: "
                     << buffer[base] << endl;

                base++;
            }

        }
        else if (sequence < base) {

            cout << "Previously received frame.\n";
            cout << "Sending duplicate ACK.\n";

            string ack = "ACK|" + to_string(sequence);

            sendto(
                receiverSocket,
                ack.c_str(),
                (int)ack.length(),
                0,
                (sockaddr*)&senderAddress,
                senderLength
            );

        }
        else {

            cout << "Frame outside receiving window.\n";
            cout << "Frame rejected.\n";
        }

        cout << "Receiver Window Base: "
             << base << endl;

        cout << "------------------------------------\n";
    }

    closesocket(receiverSocket);
    WSACleanup();

    return 0;
}
