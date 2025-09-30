#include <iostream>
#include <thread>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>

using namespace std;

void recv_messages(int sock) {
    char buffer[1024];
    while (true) {
        int n = recv(sock, buffer, sizeof(buffer)-1, 0);
        if (n <= 0) break;
        buffer[n] = '\0';
        cout << "[Message] " << buffer << endl;
    }
}

int main() {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) { perror("socket"); return 1; }

    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(9001);
    inet_pton(AF_INET, "127.0.0.1", &server_addr.sin_addr);

    if (connect(sock, (sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("connect"); return 1;
    }

    string username;
    cout << "Enter username: ";
    getline(cin, username);
    send(sock, username.c_str(), username.size(), 0);

    thread t(recv_messages, sock);
    t.detach();

    while (true) {
        string msg;
        getline(cin, msg);
        if (msg.empty()) continue;
        send(sock, msg.c_str(), msg.size(), 0);
    }

    close(sock);
    return 0;
}
