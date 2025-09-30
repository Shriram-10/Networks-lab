// tcp_char_server.cpp
#include <iostream>
#include <cstring>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

constexpr int PORT = 54000;
constexpr int BACKLOG = 5;

void die(const char *msg) {
    perror(msg);
    exit(EXIT_FAILURE);
}

int main() {
    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd < 0) die("socket");

    int opt = 1;
    if (setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) die("setsockopt");

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);

    if (bind(listen_fd, (sockaddr*)&addr, sizeof(addr)) < 0) die("bind");
    if (listen(listen_fd, BACKLOG) < 0) die("listen");

    std::cout << "Server listening on port " << PORT << "\nWaiting for two clients (send role '1' or '2')...\n";

    int sock1 = -1, sock2 = -1;
    while (sock1 < 0 || sock2 < 0) {
        sockaddr_in peer{};
        socklen_t plen = sizeof(peer);
        int c = accept(listen_fd, (sockaddr*)&peer, &plen);
        if (c < 0) {
            perror("accept");
            continue;
        }

        char role = 0;
        ssize_t r = recv(c, &role, 1, 0);
        if (r != 1) {
            std::cerr << "Failed to read role from a connecting client\n";
            close(c);
            continue;
        }

        if (role == '1' && sock1 < 0) {
            sock1 = c;
            std::cout << "Client1 connected from " << inet_ntoa(peer.sin_addr) << ":" << ntohs(peer.sin_port) << "\n";
        } else if (role == '2' && sock2 < 0) {
            sock2 = c;
            std::cout << "Client2 connected from " << inet_ntoa(peer.sin_addr) << ":" << ntohs(peer.sin_port) << "\n";
        } else {
            // duplicate or unknown role -> close
            std::cerr << "Unknown/duplicate role or role slot taken; closing connection\n";
            close(c);
        }
    }

    // Read 1 char from client1
    char ch = 0;
    ssize_t rr = recv(sock1, &ch, 1, 0);
    if (rr != 1) {
        std::cerr << "Failed to receive char from client1\n";
    } else {
        std::cout << "Server received char from client1: '" << ch << "'\n";
        char out = ch;
        if (ch >= 'a' && ch <= 'z') {
            out = (ch == 'z') ? 'a' : ch + 1;
        } else if (ch >= 'A' && ch <= 'Z') {
            out = (ch == 'Z') ? 'A' : ch + 1;
        } else {
            // non-letter: just pass through (or you can choose to modify)
            out = ch;
        }
        // send to client2
        ssize_t s = send(sock2, &out, 1, 0);
        if (s != 1) std::cerr << "Failed to send to client2\n";
        else std::cout << "Server sent char to client2: '" << out << "'\n";
    }

    close(sock1);
    close(sock2);
    close(listen_fd);
    std::cout << "Server exiting.\n";
    return 0;
}
