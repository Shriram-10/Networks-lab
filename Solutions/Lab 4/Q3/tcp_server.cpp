// echo_tcp_server.cpp
#include <bits/stdc++.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <thread>
using namespace std;

string invert_case(const string &s) {
    string r = s;
    for (char &c : r) {
        if (isupper((unsigned char)c)) c = tolower(c);
        else if (islower((unsigned char)c)) c = toupper(c);
    }
    return r;
}

void handle_client(int fd, sockaddr_in addr) {
    char addrstr[INET_ADDRSTRLEN]; inet_ntop(AF_INET, &addr.sin_addr, addrstr, sizeof(addrstr));
    printf("Client connected: %s:%d\n", addrstr, ntohs(addr.sin_port));
    char buf[2048];
    while (true) {
        ssize_t n = recv(fd, buf, sizeof(buf)-1, 0);
        if (n <= 0) break;
        buf[n] = '\0';
        string in(buf);
        string out = invert_case(in);
        send(fd, out.c_str(), out.size(), 0);
    }
    close(fd);
    printf("Client disconnected: %s:%d\n", addrstr, ntohs(addr.sin_port));
}

int main() {
    int port = 9500;
    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    int opt=1; setsockopt(listen_fd,SOL_SOCKET,SO_REUSEADDR,&opt,sizeof(opt));
    sockaddr_in serv{}; serv.sin_family=AF_INET; serv.sin_port=htons(port); serv.sin_addr.s_addr=INADDR_ANY;
    bind(listen_fd, (sockaddr*)&serv, sizeof(serv));
    listen(listen_fd, 10);
    printf("Echo TCP server on %d\n", port);
    while (true) {
        sockaddr_in cli; socklen_t cl = sizeof(cli);
        int fd = accept(listen_fd, (sockaddr*)&cli, &cl);
        if (fd < 0) continue;
        thread(handle_client, fd, cli).detach();
    }
    close(listen_fd);
    return 0;
}
