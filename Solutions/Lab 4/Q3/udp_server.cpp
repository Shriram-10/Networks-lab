// echo_udp_server.cpp
#include <bits/stdc++.h>
#include <unistd.h>
#include <arpa/inet.h>
using namespace std;

string invert_case(const string &s) {
    string r = s;
    for (char &c : r) {
        if (isupper((unsigned char)c)) c = tolower(c);
        else if (islower((unsigned char)c)) c = toupper(c);
    }
    return r;
}

int main() {
    int port = 9501;
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in serv{}; serv.sin_family=AF_INET; serv.sin_port=htons(port); serv.sin_addr.s_addr=INADDR_ANY;
    bind(sock, (sockaddr*)&serv, sizeof(serv));
    printf("Echo UDP server on %d\n", port);
    char buf[4096];
    while (true) {
        sockaddr_in cli; socklen_t cl = sizeof(cli);
        ssize_t n = recvfrom(sock, buf, sizeof(buf)-1, 0, (sockaddr*)&cli, &cl);
        if (n <= 0) continue;
        buf[n] = '\0';
        char ipstr[INET_ADDRSTRLEN]; inet_ntop(AF_INET, &cli.sin_addr, ipstr, sizeof(ipstr));
        printf("Received from %s:%d\n", ipstr, ntohs(cli.sin_port));
        string out = invert_case(string(buf));
        sendto(sock, out.c_str(), out.size(), 0, (sockaddr*)&cli, cl);
    }
    close(sock);
    return 0;
}
