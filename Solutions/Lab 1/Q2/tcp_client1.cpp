// tcp_float_client1.cpp
#include <iostream>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

constexpr int PORT = 54002;

uint32_t htonf(float f) {
    uint32_t x;
    memcpy(&x, &f, sizeof(f));
    return htonl(x);
}

int main(int argc, char** argv) {
    const char* server_ip = "127.0.0.1";
    float value = 2.0f;
    if (argc >= 2) server_ip = argv[1];
    if (argc >= 3) value = std::stof(argv[2]);

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) { perror("socket"); return 1; }
    sockaddr_in serv{}; serv.sin_family = AF_INET; serv.sin_port = htons(PORT);
    if (inet_pton(AF_INET, server_ip, &serv.sin_addr) <= 0) { perror("inet_pton"); return 2; }
    if (connect(sock, (sockaddr*)&serv, sizeof(serv)) < 0) { perror("connect"); return 3; }

    if (send(sock, "1", 1, 0) != 1) { perror("send role"); close(sock); return 4; }

    uint32_t net = htonf(value);
    if (send(sock, &net, sizeof(net), 0) != (ssize_t)sizeof(net)) {
        perror("send float"); close(sock); return 5;
    }
    std::cout << "Client1 sent float: " << value << "\n";
    close(sock);
    return 0;
}
