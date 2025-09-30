// udp_array_server.cpp
#include <iostream>
#include <vector>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

constexpr int PORT = 54003;
constexpr size_t MAX_BUF = 65536;

int main() {
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) { perror("socket"); return 1; }

    sockaddr_in serv{}; serv.sin_family = AF_INET; serv.sin_port = htons(PORT); serv.sin_addr.s_addr = INADDR_ANY;
    if (bind(sock, (sockaddr*)&serv, sizeof(serv)) < 0) { perror("bind"); return 2; }

    std::cout << "UDP server listening on " << PORT << "\n";
    char buf[MAX_BUF];

    while (true) {
        sockaddr_in client{}; socklen_t clen = sizeof(client);
        ssize_t r = recvfrom(sock, buf, sizeof(buf), 0, (sockaddr*)&client, &clen);
        if (r <= 0) continue;

        size_t offset = 0;
        if (r < 4) continue; // malformed
        uint32_t n1_net; memcpy(&n1_net, buf + offset, 4); offset += 4;
        uint32_t n1 = ntohl(n1_net);

        if (offset + n1 * 4 + 4 > (size_t)r) continue; // malformed
        std::vector<int32_t> a1; a1.reserve(n1);
        bool bad = false;
        for (uint32_t i = 0; i < n1; ++i) {
            uint32_t x_net; memcpy(&x_net, buf + offset, 4); offset += 4;
            int32_t x = (int32_t)ntohl(x_net);
            if (x % 2 != 0) bad = true;
            a1.push_back(x);
        }
        // read n2
        if (offset + 4 > (size_t)r) continue;
        uint32_t n2_net; memcpy(&n2_net, buf + offset, 4); offset += 4;
        uint32_t n2 = ntohl(n2_net);
        if (offset + n2 * 4 > (size_t)r) continue;
        std::vector<int32_t> a2; a2.reserve(n2);
        for (uint32_t i = 0; i < n2; ++i) {
            uint32_t x_net; memcpy(&x_net, buf + offset, 4); offset += 4;
            int32_t x = (int32_t)ntohl(x_net);
            if (x % 2 != 0) bad = true;
            a2.push_back(x);
        }

        // If bad data (odd elements), do not reply (as problem requested)
        if (bad) {
            std::cout << "Received arrays with odd elements from " << inet_ntoa(client.sin_addr) << ", ignoring\n";
            continue;
        }

        int64_t sum1 = 0, sum2 = 0;
        for (auto v : a1) sum1 += v;
        for (auto v : a2) sum2 += v;

        // prepare response: two int32 (note: sums could exceed int32 for big arrays; keep small)
        int32_t out1 = (int32_t)sum1;
        int32_t out2 = (int32_t)sum2;
        uint32_t outbuf[2];
        outbuf[0] = htonl((uint32_t)out1);
        outbuf[1] = htonl((uint32_t)out2);

        ssize_t sent = sendto(sock, outbuf, sizeof(outbuf), 0, (sockaddr*)&client, clen);
        if (sent == (ssize_t)sizeof(outbuf)) {
            std::cout << "Replied with sums (" << out1 << ", " << out2 << ") to " << inet_ntoa(client.sin_addr) << "\n";
        } else {
            perror("sendto");
        }
    }
    close(sock);
    return 0;
}
