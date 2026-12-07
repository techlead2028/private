
#include <iostream>
#include <winsock2.h>
#include <string>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

volatile long running = 1;
CRITICAL_SECTION printCriticalSection;

// Receive messages from client
DWORD WINAPI receiveMessages(LPVOID socketParameter)
{
    SOCKET clientSocket = (SOCKET)(uintptr_t)socketParameter;
    char buffer[1024];
    string pending;

    while (InterlockedCompareExchange(&running, 1, 1) == 1)
    {
        int bytes = recv(clientSocket, buffer, sizeof(buffer), 0);

        if (bytes <= 0)
        {
            InterlockedExchange(&running, 0);

            EnterCriticalSection(&printCriticalSection);
            cout << "\nClient disconnected.\n";
            LeaveCriticalSection(&printCriticalSection);
            break;
        }

        pending.append(buffer, bytes);

        size_t pos;

        while ((pos = pending.find('\n')) != string::npos)
        {
            string message = pending.substr(0, pos);
            pending.erase(0, pos + 1);

            EnterCriticalSection(&printCriticalSection);
            cout << "\nClient: " << message << endl;
            cout << "You: " << flush;
            LeaveCriticalSection(&printCriticalSection);
        }
    }

    return 0;
}

// Send messages to client
void sendMessages(SOCKET clientSocket)
{
    string message;

    cout << "You: " << flush;

    while (InterlockedCompareExchange(&running, 1, 1) == 1 &&
           getline(cin, message))
    {
        if (message == "/quit")
            break;

        message += "\n";

        int total = 0;

        while (total < (int)message.size())
        {
            int sent = send(clientSocket,
                message.c_str() + total,
                (int)message.size() - total, 0);

            if (sent == SOCKET_ERROR || sent == 0)
            {
                InterlockedExchange(&running, 0);
                break;
            }

            total += sent;
        }

        if (InterlockedCompareExchange(&running, 1, 1) == 0)
            break;

        cout << "You: " << flush;
    }
}

int main()
{
    WSADATA wsa;
    InitializeCriticalSection(&printCriticalSection);

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
    {
        cout << "Winsock initialization failed.\n";
        return 1;
    }

    // Create TCP socket
    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket == INVALID_SOCKET)
    {
        cout << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddr = {};

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(54000);
    serverAddr.sin_addr.s_addr = inet_addr("127.0.0.1");

    // Bind socket
    if (bind(serverSocket, (sockaddr*)&serverAddr,
             sizeof(serverAddr)) == SOCKET_ERROR)
    {
        cout << "Bind failed.\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    // Listen for clients
    if (listen(serverSocket, 5) == SOCKET_ERROR)
    {
        cout << "Listen failed.\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Server is waiting for a client...\n";

    // Accept client connection
    SOCKET clientSocket = accept(serverSocket, NULL, NULL);

    if (clientSocket == INVALID_SOCKET)
    {
        cout << "Accept failed.\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Client connected successfully!\n";
    cout << "Type /quit to exit the chat.\n\n";

    closesocket(serverSocket);

    // Separate receiving thread
    HANDLE receiver = CreateThread(NULL, 0, receiveMessages,
                                   (LPVOID)(uintptr_t)clientSocket, 0, NULL);

    // Main thread sends messages
    sendMessages(clientSocket);

    InterlockedExchange(&running, 0);

    // Stop receiving and close connection
    shutdown(clientSocket, SD_BOTH);

    if (receiver != NULL)
    {
        WaitForSingleObject(receiver, INFINITE);
        CloseHandle(receiver);
    }

    closesocket(clientSocket);
    DeleteCriticalSection(&printCriticalSection);
    WSACleanup();

    cout << "Server chat ended.\n";

    return 0;
}
