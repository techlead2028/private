#include <iostream>
#include <winsock2.h>
#include <string>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

volatile long running = 1;
volatile long peerConnected = 0;
CRITICAL_SECTION peerCriticalSection;
CRITICAL_SECTION printCriticalSection;
sockaddr_in clientAddr = {};

DWORD WINAPI receiveMessages(LPVOID socketParameter)
{
    SOCKET serverSocket = (SOCKET)(uintptr_t)socketParameter;
    char buffer[1024];

    while (InterlockedCompareExchange(&running, 1, 1) == 1)
    {
        sockaddr_in senderAddr = {};
        int senderSize = sizeof(senderAddr);

        int bytes = recvfrom(serverSocket, buffer, sizeof(buffer) - 1, 0,
                             (sockaddr*)&senderAddr, &senderSize);

        if (bytes == SOCKET_ERROR)
        {
            int error = WSAGetLastError();
            if (error == WSAETIMEDOUT)
                continue;

            if (InterlockedCompareExchange(&running, 1, 1) == 1)
            {
                EnterCriticalSection(&printCriticalSection);
                cout << "\nReceive error: " << error << "\n";
                LeaveCriticalSection(&printCriticalSection);
            }
            break;
        }

        buffer[bytes] = '\0';

        EnterCriticalSection(&peerCriticalSection);
        clientAddr = senderAddr;
        LeaveCriticalSection(&peerCriticalSection);
        InterlockedExchange(&peerConnected, 1);

        EnterCriticalSection(&printCriticalSection);
        cout << "\nClient: " << buffer << endl;
        LeaveCriticalSection(&printCriticalSection);
    }

    InterlockedExchange(&running, 0);
    return 0;
}

void sendMessages(SOCKET serverSocket)
{
    string message;

    while (InterlockedCompareExchange(&running, 1, 1) == 1)
    {
        if (InterlockedCompareExchange(&peerConnected, 1, 1) == 0)
        {
            Sleep(200);
            continue;
        }

        EnterCriticalSection(&printCriticalSection);
        cout << "You: " << flush;
        LeaveCriticalSection(&printCriticalSection);

        if (!getline(cin, message))
        {
            InterlockedExchange(&running, 0);
            break;
        }

        if (message == "/quit")
        {
            InterlockedExchange(&running, 0);
            break;
        }

        sockaddr_in destination = {};
        EnterCriticalSection(&peerCriticalSection);
        destination = clientAddr;
        LeaveCriticalSection(&peerCriticalSection);

        int sent = sendto(serverSocket, message.c_str(), (int)message.length(),
                          0, (sockaddr*)&destination, sizeof(destination));

        if (sent == SOCKET_ERROR)
        {
            cerr << "\nMessage sending failed: " << WSAGetLastError() << "\n";
            InterlockedExchange(&running, 0);
            break;
        }
    }
}

int main()
{
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
    {
        cerr << "Winsock initialization failed.\n";
        return 1;
    }

    InitializeCriticalSection(&peerCriticalSection);
    InitializeCriticalSection(&printCriticalSection);

    SOCKET serverSocket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (serverSocket == INVALID_SOCKET)
    {
        cerr << "Socket creation failed: " << WSAGetLastError() << "\n";
        DeleteCriticalSection(&peerCriticalSection);
        DeleteCriticalSection(&printCriticalSection);
        WSACleanup();
        return 1;
    }

    int timeout = 500;
    if (setsockopt(serverSocket, SOL_SOCKET, SO_RCVTIMEO,
                   (const char*)&timeout, sizeof(timeout)) == SOCKET_ERROR)
    {
        cerr << "Could not set receive timeout: " << WSAGetLastError() << "\n";
    }

    sockaddr_in serverAddr = {};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(54000);
    serverAddr.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR)
    {
        cerr << "Bind failed: " << WSAGetLastError() << "\n";
        closesocket(serverSocket);
        DeleteCriticalSection(&peerCriticalSection);
        DeleteCriticalSection(&printCriticalSection);
        WSACleanup();
        return 1;
    }

    cout << "UDP Server started on port 54000." << endl;

    HANDLE receiver = CreateThread(NULL, 0, receiveMessages,
                                   (LPVOID)(uintptr_t)serverSocket, 0, NULL);

    sendMessages(serverSocket);

    if (receiver != NULL)
    {
        WaitForSingleObject(receiver, INFINITE);
        CloseHandle(receiver);
    }

    closesocket(serverSocket);
    DeleteCriticalSection(&peerCriticalSection);
    DeleteCriticalSection(&printCriticalSection);
    WSACleanup();

    cout << "UDP Server stopped.\n";
    return 0;
}
