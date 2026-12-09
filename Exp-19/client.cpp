#include <winsock2.h>
#include <windows.h>
#include <iostream>
#include <string>


#pragma comment(lib, "ws2_32.lib")
using namespace std;

const unsigned short LOCAL_PORT = 54001;
const unsigned short PEER_PORT = 54000;

SOCKET s;
sockaddr_in peer = {};
volatile LONG running = 1;

DWORD WINAPI receiveMessages(LPVOID) {
        char buffer[1024];
        while (InterlockedCompareExchange(&running, 1, 1)) {
            fd_set readSet;
            FD_ZERO(&readSet);
            FD_SET(s, &readSet);
            timeval timeout{0, 200000};
            int ready = select(0, &readSet, NULL, NULL, &timeout);
            if (ready == SOCKET_ERROR) {
                cerr << "Receive polling failed. Press Enter to exit.\n";
                InterlockedExchange(&running, 0);
                break;
            }
            if (ready == 0) continue;
            sockaddr_in from{};
            int fromLen = sizeof(from);
            int n = recvfrom(s, buffer, sizeof(buffer), 0,
                             (sockaddr*)&from, &fromLen);
            if (n == SOCKET_ERROR) {
                if (WSAGetLastError() == WSAEMSGSIZE) continue;
                cerr << "Receive failed. Press Enter to exit.\n";
                InterlockedExchange(&running, 0);
                break;
            }
            if (from.sin_port != peer.sin_port ||
                from.sin_addr.s_addr != peer.sin_addr.s_addr) continue;
            string msg(buffer, n);
            if (msg == "/quit") {
                cout << "\nPeer left. Press Enter to exit.\n";
                InterlockedExchange(&running, 0);
                break;
            }
            cout << "\nPeer: " << msg << "\nYou: " << flush;
        }
    return 0;
}

int main(int argc, char* argv[]) {
    const char* peerIP = argc > 1 ? argv[1] : "127.0.0.1";
    WSADATA wsa{};
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cerr << "Winsock initialization failed.\n";
        return 1;
    }
    s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == INVALID_SOCKET) {
        cerr << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }
    sockaddr_in local = {};
    local.sin_family = AF_INET;
    local.sin_port = htons(LOCAL_PORT);
    local.sin_addr.s_addr = htonl(INADDR_ANY);
    peer.sin_family = AF_INET;
    peer.sin_port = htons(PEER_PORT);
    peer.sin_addr.s_addr = inet_addr(peerIP);
    if (peer.sin_addr.s_addr == INADDR_NONE ||
        bind(s, (sockaddr*)&local, sizeof(local)) == SOCKET_ERROR) {
        cerr << "Invalid peer IP or bind failed: " << WSAGetLastError() << '\n';
        closesocket(s);
        WSACleanup();
        return 1;
    }


    cout << "UDP client listening on port " << LOCAL_PORT << '\n';
    cout << "Peer: " << peerIP << ':' << PEER_PORT << '\n';
    cout << "Type a message or /quit to exit.\n";

    HANDLE receiver = CreateThread(NULL, 0, receiveMessages, NULL, 0, NULL);
    if (!receiver) {
        cerr << "Thread creation failed.\n";
        closesocket(s);
        WSACleanup();
        return 1;
    }

    // Main thread: send messages independently of reception.
    string msg;
    while (InterlockedCompareExchange(&running, 1, 1)) {
        cout << "You: " << flush;
        if (!getline(cin, msg) || !InterlockedCompareExchange(&running, 1, 1)) break;
        if (msg.empty()) continue;
        if (msg.size() > 1024) {
            cout << "Use at most 1024 bytes per message.\n";
            continue;
        }
        int sent = sendto(s, msg.data(), (int)msg.size(), 0,
                          (sockaddr*)&peer, sizeof(peer));
        if (sent == SOCKET_ERROR)
            cerr << "Send failed: " << WSAGetLastError() << '\n';
        if (msg == "/quit") break;
    }
    InterlockedExchange(&running, 0);
    WaitForSingleObject(receiver, INFINITE);
    CloseHandle(receiver);
    closesocket(s);
    WSACleanup();
    cout << "Chat ended.\n";
    return 0;
}
