// auction_client.cpp
#include <bits/stdc++.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <sys/socket.h>
using namespace std;
constexpr int PORT = 9100;

bool send_all(int fd, const void* data, size_t len) {
    const char* p = (const char*)data; size_t sent = 0;
    while (sent < len) {
        ssize_t n = send(fd, p+sent, len-sent, 0);
        if (n <= 0) return false;
        sent += n;
    }
    return true;
}
bool recv_all(int fd, void* data, size_t len) {
    char* p = (char*)data; size_t recvd = 0;
    while (recvd < len) {
        ssize_t n = recv(fd, p+recvd, len-recvd, 0);
        if (n <= 0) return false;
        recvd += n;
    }
    return true;
}
bool send_msg(int fd, const string &s) {
    uint32_t n = htonl((uint32_t)s.size());
    if (!send_all(fd, &n, 4)) return false;
    return send_all(fd, s.data(), s.size());
}
bool recv_msg(int fd, string &out) {
    uint32_t n;
    if (!recv_all(fd, &n, 4)) return false;
    n = ntohl(n);
    out.resize(n);
    return recv_all(fd, &out[0], n);
}

int main(){
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in serv{}; serv.sin_family=AF_INET; serv.sin_port=htons(PORT);
    inet_pton(AF_INET, "127.0.0.1", &serv.sin_addr);
    if (connect(sock, (sockaddr*)&serv, sizeof(serv))<0) { perror("connect"); return 1; }

    thread reader([&](){
        string s;
        while (recv_msg(sock, s)) {
            cout << "[Server] " << s << "\n";
        }
    });
    reader.detach();

    cout << "Commands:\n LIST name base_price -> list item\n START id duration -> start auction\n BID id amount -> place bid\n MINE -> show items\n QUIT -> exit\n";
    string line;
    while (true) {
        getline(cin, line);
        if (line=="QUIT") break;
        if (!send_msg(sock, line)) break;
    }
    close(sock);
    return 0;
}
