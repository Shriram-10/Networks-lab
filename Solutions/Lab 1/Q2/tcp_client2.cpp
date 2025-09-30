// tcp_float_client2.cpp
#include <iostream>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

constexpr int PORT = 54002;

float ntohf(uint32_t net) {
    uint32_t host = ntohl(net);
    float f; memcpy(&f, &host, sizeof(f)); return f;
}

int main(int argc, char** argv) {
    const char* server_ip = "127.0.0.1";
    if (argc >= 2) server_ip = argv[1];

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) { perror("socket"); return 1; }
    sockaddr_in serv{}; serv.sin_family = AF_INET; serv.sin_port = htons(PORT);
    if (inet_pton(AF_INET, server_ip, &serv.sin_addr) <= 0) { perror("inet_pton"); return 2; }
    if (connect(sock, (sockaddr*)&serv, sizeof(serv)) < 0) { perror("connect"); return 3; }

    if (send(sock, "2", 1, 0) != 1) { perror("send role"); close(sock); return 4; }

    uint32_t netf;
    ssize_t r = recv(sock, &netf, sizeof(netf), MSG_WAITALL);
    if (r == (ssize_t)sizeof(netf)) {
        float got = ntohf(netf);
        std::cout << "Client2 received float: " << got << "\n";
    } else {
        std::cerr << "Client2 failed to receive float\n";
    }

    close(sock);
    return 0;
}
