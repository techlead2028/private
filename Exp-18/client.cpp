#include <iostream>
#include <winsock2.h>
#include <string>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

volatile long running = 1;
CRITICAL_SECTION printCriticalSection;

DWORD WINAPI receiveMessages(LPVOID socketParameter)
{
    SOCKET clientSocket = (SOCKET)(uintptr_t)socketParameter;
    char buffer[1024];

    while (InterlockedCompareExchange(&running, 1, 1) == 1)
    {
        sockaddr_in serverAddr = {};
        int serverSize = sizeof(serverAddr);

        int bytes = recvfrom(clientSocket, buffer, sizeof(buffer) - 1, 0,
                             (sockaddr*)&serverAddr, &serverSize);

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

        if (bytes == 0)
            break;

        buffer[bytes] = '\0';
        EnterCriticalSection(&printCriticalSection);
        cout << "\nServer: " << buffer << endl;
        LeaveCriticalSection(&printCriticalSection);
    }

    InterlockedExchange(&running, 0);
    return 0;
}

void sendMessages(SOCKET clientSocket, sockaddr_in serverAddr)
{
    string message;

    EnterCriticalSection(&printCriticalSection);
    cout << "You: " << flush;
    LeaveCriticalSection(&printCriticalSection);

    while (InterlockedCompareExchange(&running, 1, 1) == 1 &&
           getline(cin, message))
    {
        if (message == "/quit")
        {
            InterlockedExchange(&running, 0);
            break;
        }

        int sent = sendto(clientSocket, message.c_str(), (int)message.length(),
                          0, (sockaddr*)&serverAddr, sizeof(serverAddr));

        if (sent == SOCKET_ERROR)
        {
            cerr << "\nMessage sending failed: " << WSAGetLastError() << "\n";
            InterlockedExchange(&running, 0);
            break;
        }

        EnterCriticalSection(&printCriticalSection);
        cout << "You: " << flush;
        LeaveCriticalSection(&printCriticalSection);
    }

    InterlockedExchange(&running, 0);
}

int main()
{
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
    {
        cerr << "Winsock initialization failed.\n";
        return 1;
    }

    InitializeCriticalSection(&printCriticalSection);

    SOCKET clientSocket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (clientSocket == INVALID_SOCKET)
    {
        cerr << "Socket creation failed: " << WSAGetLastError() << "\n";
        DeleteCriticalSection(&printCriticalSection);
        WSACleanup();
        return 1;
    }

    sockaddr_in localAddr = {};
    localAddr.sin_family = AF_INET;
    localAddr.sin_port = htons(0);
    localAddr.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(clientSocket, (sockaddr*)&localAddr, sizeof(localAddr)) == SOCKET_ERROR)
    {
        cerr << "Client bind failed: " << WSAGetLastError() << "\n";
        closesocket(clientSocket);
        DeleteCriticalSection(&printCriticalSection);
        WSACleanup();
        return 1;
    }

    int timeout = 500;
    if (setsockopt(clientSocket, SOL_SOCKET, SO_RCVTIMEO,
                   (const char*)&timeout, sizeof(timeout)) == SOCKET_ERROR)
    {
        cerr << "Could not set receive timeout: " << WSAGetLastError() << "\n";
    }

    sockaddr_in serverAddr = {};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(54000);
    serverAddr.sin_addr.s_addr = inet_addr("127.0.0.1");

    cout << "UDP Client started." << endl;

    HANDLE receiver = CreateThread(NULL, 0, receiveMessages,
                                   (LPVOID)(uintptr_t)clientSocket, 0, NULL);

    sendMessages(clientSocket, serverAddr);

    if (receiver != NULL)
    {
        WaitForSingleObject(receiver, INFINITE);
        CloseHandle(receiver);
    }

    closesocket(clientSocket);
    DeleteCriticalSection(&printCriticalSection);
    WSACleanup();

    cout << "UDP Client stopped.\n";
    return 0;
}
