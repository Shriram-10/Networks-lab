// echo_tcp_client.cpp
#include <bits/stdc++.h>
#include <unistd.h>
#include <arpa/inet.h>
using namespace std;
int main(int argc, char** argv) {
    if (argc < 3) { printf("Usage: %s <server-ip> <port>\n", argv[0]); return 1; }
    const char* ip = argv[1]; int port = atoi(argv[2]);
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in serv{}; serv.sin_family=AF_INET; serv.sin_port=htons(port);
    inet_pton(AF_INET, ip, &serv.sin_addr);
    if (connect(sock,(sockaddr*)&serv,sizeof(serv))<0) { perror("connect"); return 1; }
    string line;
    while (true) {
        if (!getline(cin, line)) break;
        if (line.empty()) continue;
        if (send(sock, line.c_str(), line.size(), 0) <= 0) break;
        char buf[4096]; ssize_t n = recv(sock, buf, sizeof(buf)-1, 0);
        if (n <= 0) break;
        buf[n] = '\0'; printf("server: %s\n", buf);
    }
    close(sock);
    return 0;
}
