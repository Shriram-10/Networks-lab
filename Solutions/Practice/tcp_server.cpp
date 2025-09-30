#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <sys/types.h>
#define BUFFER_SIZE 1024

int main() {
    int listenSocket = socket(AF_INET, SOCK_STREAM, 0);

    struct sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(8000);
    
    bind(listenSocket, (struct sockaddr *)&serverAddr, sizeof(serverAddr));

    listen(listenSocket, 5);

    struct sockaddr_in clientAddr;
    memset(&serverAddr, 0, sizeof(serverAddr));
    socklen_t addrLen = sizeof(clientAddr);
    int clientHandleSocket = accept(listenSocket, (struct sockaddr *)&clientAddr, &addrLen);

    char buffer[BUFFER_SIZE] = {0};
    int bytes = recv(clientHandleSocket, buffer, BUFFER_SIZE - 1, 0);

    if (bytes > 0) {
        buffer[bytes] = '\0';
        std::cout << "Msg from client : " << buffer << std::endl;
    }

    std::string s = "Hi! This is server running on loopback on port 8000.";
    send(clientHandleSocket, s.c_str(), s.size(), 0);

    close(clientHandleSocket);
    close(listenSocket);
}