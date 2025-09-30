#include <iostream>
#include <string>
#include <thread>
#include <map>
#include <vector>
#include <mutex>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>

using namespace std;

map<int, string> clients;               // fd -> username
map<string, vector<string>> chat_logs;  // username -> messages
mutex mtx;

void handle_client(int client_fd) {
    char buffer[1024];
    string username;

    // Receive username first
    int n = recv(client_fd, buffer, sizeof(buffer)-1, 0);
    if (n <= 0) { close(client_fd); return; }
    buffer[n] = '\0';
    username = string(buffer);

    {
        lock_guard<mutex> lock(mtx);
        clients[client_fd] = username;
        if(chat_logs.find(username) == chat_logs.end())
            chat_logs[username] = vector<string>();
    }

    cout << username << " connected.\n";

    while (true) {
        int n = recv(client_fd, buffer, sizeof(buffer)-1, 0);
        if (n <= 0) break;  // client disconnected
        buffer[n] = '\0';
        string msg(buffer);

        lock_guard<mutex> lock(mtx);
        chat_logs[username].push_back(msg);

        // Broadcast to all other clients
        for(auto &[fd, user] : clients) {
            if(fd != client_fd) {
                send(fd, msg.c_str(), msg.size(), 0);
            }
        }
    }

    lock_guard<mutex> lock(mtx);
    clients.erase(client_fd);
    cout << username << " disconnected.\n";
    close(client_fd);
}

int main() {
    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd < 0) { perror("socket"); return 1; }

    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(9001);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(listen_fd, (sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind"); return 1;
    }
    if (listen(listen_fd, 5) < 0) { perror("listen"); return 1; }

    cout << "Chat server listening on port 9001...\n";

    while (true) {
        sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        int client_fd = accept(listen_fd, (sockaddr*)&client_addr, &client_len);
        if (client_fd < 0) { perror("accept"); continue; }

        thread t(handle_client, client_fd);
        t.detach();  // each client runs in its own thread
    }

    close(listen_fd);
    return 0;
}
