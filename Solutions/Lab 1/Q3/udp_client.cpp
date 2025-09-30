// udp_array_client.cpp
#include <iostream>
#include <vector>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/select.h>

constexpr int PORT = 54003;
constexpr int MAX_RETRIES = 5;
constexpr int TIMEOUT_SEC = 2;

int main(int argc, char** argv) {
    const char* server_ip = "127.0.0.1";
    if (argc >= 2) server_ip = argv[1];

    // Example arrays (only even numbers) — you can read these from argv if you want
    std::vector<int32_t> a1 = {2, 4, 6};
    std::vector<int32_t> a2 = {10, 20, 30};

    // Build datagram
    std::vector<uint8_t> buf;
    auto push_u32 = [&](uint32_t x) {
        uint32_t n = htonl(x);
        uint8_t* p = (uint8_t*)&n;
        buf.insert(buf.end(), p, p+4);
    };
    auto push_i32 = [&](int32_t x) {
        uint32_t n = htonl((uint32_t)x);
        uint8_t* p = (uint8_t*)&n;
        buf.insert(buf.end(), p, p+4);
    };

    push_u32((uint32_t)a1.size());
    for (auto v : a1) push_i32(v);
    push_u32((uint32_t)a2.size());
    for (auto v : a2) push_i32(v);

    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) { perror("socket"); return 1; }

    sockaddr_in serv{}; serv.sin_family = AF_INET; serv.sin_port = htons(PORT);
    if (inet_pton(AF_INET, server_ip, &serv.sin_addr) <= 0) { perror("inet_pton"); return 2; }

    int retries = 0;
    while (retries < MAX_RETRIES) {
        ssize_t sent = sendto(sock, buf.data(), buf.size(), 0, (sockaddr*)&serv, sizeof(serv));
        if (sent < 0) { perror("sendto"); close(sock); return 3; }
        std::cout << "Sent datagram to server (attempt " << (retries+1) << ")\n";

        // wait for reply with timeout
        fd_set fds;
        FD_ZERO(&fds); FD_SET(sock, &fds);
        timeval tv{}; tv.tv_sec = TIMEOUT_SEC; tv.tv_usec = 0;
        int sel = select(sock+1, &fds, nullptr, nullptr, &tv);
        if (sel > 0 && FD_ISSET(sock, &fds)) {
            uint8_t rbuf[8];
            sockaddr_in from{}; socklen_t fl = sizeof(from);
            ssize_t r = recvfrom(sock, rbuf, sizeof(rbuf), 0, (sockaddr*)&from, &fl);
            if (r == 8) {
                uint32_t s1_net, s2_net;
                memcpy(&s1_net, rbuf, 4);
                memcpy(&s2_net, rbuf+4, 4);
                int32_t s1 = (int32_t)ntohl(s1_net);
                int32_t s2 = (int32_t)ntohl(s2_net);
                std::cout << "Received sums: " << s1 << ", " << s2 << "\n";
                close(sock);
                return 0;
            } else {
                std::cerr << "Malformed reply\n";
            }
        } else if (sel == 0) {
            std::cout << "Timeout waiting for server reply — will retransmit\n";
            ++retries;
            continue;
        } else {
            perror("select");
            close(sock);
            return 4;
        }
    }

    std::cerr << "No reply after " << MAX_RETRIES << " attempts, giving up\n";
    close(sock);
    return 5;
}
