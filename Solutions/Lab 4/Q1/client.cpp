// math_client.cpp
#include <bits/stdc++.h>
#include <unistd.h>
#include <arpa/inet.h>
using namespace std;
int main(int argc, char** argv) {
    if (argc < 3) { printf("Usage: %s <server-ip> <port>\n", argv[0]); return 1; }
    const char* ip = argv[1];
    int port = atoi(argv[2]);
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in serv{}; serv.sin_family = AF_INET; serv.sin_port = htons(port);
    inet_pton(AF_INET, ip, &serv.sin_addr);
    if (connect(sock, (sockaddr*)&serv, sizeof(serv)) < 0) { perror("connect"); return 1; }
    printf("Connected to %s:%d\n", ip, port);
    string line;
    while (true) {
        printf("expr> "); fflush(stdout);
        if (!getline(cin, line)) break;
        if (line.empty()) continue;
        // send line
        string out = line + "\n";
        if (send(sock, out.c_str(), out.size(), 0) <= 0) break;
        // receive reply (read until newline)
        string resp;
        char c;
        while (true) {
            ssize_t r = recv(sock, &c, 1, 0);
            if (r<=0) { goto done; }
            if (c=='\n') break;
            resp.push_back(c);
        }
        printf("server: %s\n", resp.c_str());
    }
done:
    close(sock);
    return 0;
}
