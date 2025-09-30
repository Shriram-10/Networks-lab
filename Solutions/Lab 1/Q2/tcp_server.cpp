// tcp_float_server.cpp
#include <iostream>
#include <cstring>
#include <cmath>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

constexpr int PORT = 54002;
constexpr int BACKLOG = 5;

void die(const char* msg) { perror(msg); exit(EXIT_FAILURE); }

float ntohf(uint32_t net) {
    uint32_t host = ntohl(net);
    float f;
    memcpy(&f, &host, sizeof(f));
    return f;
}
uint32_t htonf(float f) {
    uint32_t x;
    memcpy(&x, &f, sizeof(f));
    return htonl(x);
}

int main() {
    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd < 0) die("socket");

    int opt = 1;
    setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);

    if (bind(listen_fd, (sockaddr*)&addr, sizeof(addr)) < 0) die("bind");
    if (listen(listen_fd, BACKLOG) < 0) die("listen");

    std::cout << "Float server listening on " << PORT << "\n";

    int sock1=-1, sock2=-1;
    while (sock1 < 0 || sock2 < 0) {
        sockaddr_in peer; socklen_t plen = sizeof(peer);
        int c = accept(listen_fd, (sockaddr*)&peer, &plen);
        if (c < 0) { perror("accept"); continue; }
        char role;
        if (recv(c, &role, 1, 0) != 1) { close(c); continue; }
        if (role=='1' && sock1<0) sock1 = c;
        else if (role=='2' && sock2<0) sock2 = c;
        else { close(c); }
    }

    uint32_t netf;
    if (recv(sock1, &netf, sizeof(netf), MSG_WAITALL) != (ssize_t)sizeof(netf)) {
        std::cerr << "Failed to receive float from client1\n";
    } else {
        float recv_val = ntohf(netf);
        std::cout << "Server received: " << recv_val << "\n";
        float send_val = std::pow(recv_val, 1.5f); // recv^1.5
        std::cout << "Server sending: " << send_val << "\n";
        uint32_t out_net = htonf(send_val);
        if (send(sock2, &out_net, sizeof(out_net), 0) != (ssize_t)sizeof(out_net)) {
            std::cerr << "Failed to send float to client2\n";
        }
    }

    close(sock1); close(sock2); close(listen_fd);
    return 0;
}
