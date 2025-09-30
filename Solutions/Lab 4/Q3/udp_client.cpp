// echo_udp_client.cpp
#include <bits/stdc++.h>
#include <unistd.h>
#include <arpa/inet.h>
using namespace std;
int main(int argc, char** argv) {
    if (argc < 3) { printf("Usage: %s <server-ip> <port>\n", argv[0]); return 1; }
    const char* ip = argv[1]; int port = atoi(argv[2]);
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in serv{}; serv.sin_family=AF_INET; serv.sin_port=htons(port);
    inet_pton(AF_INET, ip, &serv.sin_addr);
    string line;
    while (getline(cin, line)) {
        if (line.empty()) continue;
        sendto(sock, line.c_str(), line.size(), 0, (sockaddr*)&serv, sizeof(serv));
        char buf[4096]; sockaddr_in from; socklen_t fl = sizeof(from);
        ssize_t n = recvfrom(sock, buf, sizeof(buf)-1, 0, (sockaddr*)&from, &fl);
        if (n <= 0) { printf("no reply\n"); continue; }
        buf[n] = '\0'; printf("reply: %s\n", buf);
    }
    close(sock);
    return 0;
}
