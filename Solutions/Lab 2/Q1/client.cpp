#include <iostream>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>

using namespace std;

int main() {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) { perror("socket"); return 1; }

    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(9000);
    inet_pton(AF_INET, "127.0.0.1", &server_addr.sin_addr);

    if (connect(sock, (sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("connect"); return 1;
    }

    while (true) {
        string expr;
        cout << "Enter expression: ";
        getline(cin, expr);

        if (expr.empty()) break;

        send(sock, expr.c_str(), expr.size(), 0);

        char buffer[1024];
        int n = recv(sock, buffer, sizeof(buffer)-1, 0);
        if (n <= 0) { cout << "Server disconnected\n"; break; }
        buffer[n] = '\0';
        cout << "Result: " << buffer << endl;
    }

    close(sock);
    return 0;
}
