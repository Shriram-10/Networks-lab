#include <iostream>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

#define BUFFER_SIZE 1024

int main() {
    int clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    struct sockaddr_in serverAddr;
    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8000);
    inet_pton(AF_INET, "0.0.0.0", &serverAddr.sin_addr);

    if (connect(clientSocket, (struct sockaddr *)&serverAddr, sizeof(serverAddr)) < 0) {
        perror("Connection failed.");
        exit(1);
    }

    std::string clientMsg = "Hi! This is the client running on an ephemeral port on loopback address!";
    send(clientSocket, clientMsg.c_str(), clientMsg.size(), 0);

    char buffer[BUFFER_SIZE] = {0};
    int bytes = recv(clientSocket, buffer, BUFFER_SIZE - 1, 0);

    if (bytes > 0) {
        buffer[bytes] = '\0';
        std::cout << "Message from the server : " << buffer << std::endl;
    }
    close(clientSocket); 
}
