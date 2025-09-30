// port_scanner.cpp
#include <bits/stdc++.h>
#include <fcntl.h>
#include <unistd.h>
#include <arpa/inet.h>
using namespace std;

bool is_port_open(const string &host, int port, int timeout_ms=200) {
    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) return false;
    // set non-blocking
    int flags = fcntl(s, F_GETFL, 0);
    fcntl(s, F_SETFL, flags | O_NONBLOCK);
    sockaddr_in serv{}; serv.sin_family = AF_INET; serv.sin_port = htons(port);
    inet_pton(AF_INET, host.c_str(), &serv.sin_addr);
    int rc = connect(s, (sockaddr*)&serv, sizeof(serv));
    if (rc == 0) { close(s); return true; } // immediate connect
    if (errno != EINPROGRESS) { close(s); return false; }
    fd_set wf; FD_ZERO(&wf); FD_SET(s, &wf);
    timeval tv; tv.tv_sec = timeout_ms/1000; tv.tv_usec = (timeout_ms%1000)*1000;
    int sel = select(s+1, nullptr, &wf, nullptr, &tv);
    if (sel > 0) {
        int err=0; socklen_t len = sizeof(err);
        getsockopt(s, SOL_SOCKET, SO_ERROR, &err, &len);
        close(s);
        return (err==0);
    }
    close(s);
    return false;
}

int main(int argc, char** argv) {
    string host = "127.0.0.1";
    int start = 1, end = 1026;
    if (argc >= 2) host = argv[1];
    if (argc >= 3) start = atoi(argv[2]);
    if (argc >= 4) end = atoi(argv[3]);
    printf("Scanning %s:%d-%d\n", host.c_str(), start, end);
    for (int p = start; p <= end; ++p) {
        if (is_port_open(host, p, 200)) {
            printf("%d OPEN\n", p);
        } else {
            //printf("%d closed\n", p);
        }
    }
    return 0;
}
