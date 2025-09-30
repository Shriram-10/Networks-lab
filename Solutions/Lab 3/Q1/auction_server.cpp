// auction_server.cpp
#include <bits/stdc++.h>
#include <thread>
#include <mutex>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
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
    if (n > 10*1024*1024) return false;
    out.resize(n);
    return recv_all(fd, &out[0], n);
}

struct Item {
    int id;
    string name;
    double base_price;
    bool active = false;
    double highest_bid = 0.0;
    string highest_bidder;
    bool sold = false;
};

mutex mtx;
map<int,int> clients; // fd -> id (for simplicity)
int next_client_id = 1;

vector<Item> items;
int next_item_id = 1;

void client_thread(int fd) {
    int myid;
    { lock_guard<mutex> L(mtx); myid = next_client_id++; clients[fd] = myid; }
    send_msg(fd, "WELCOME|YourClientId:" + to_string(myid));

    string req;
    while (recv_msg(fd, req)) {
        // simple commands:
        // AUCTION_LIST|name|base_price
        // AUCTION_START|item_id|duration_seconds
        // BID|item_id|amount
        // MINE (to list items)
        vector<string> parts;
        string tmp; for (char c : req) { if (c=='|') { parts.push_back(tmp); tmp.clear(); } else tmp+=c; } parts.push_back(tmp);
        if (parts[0] == "AUCTION_LIST" && parts.size()>=3) {
            string name = parts[1]; double base = stod(parts[2]);
            Item it; it.id = next_item_id++; it.name = name; it.base_price = base; it.highest_bid = base;
            {
                lock_guard<mutex> L(mtx);
                items.push_back(it);
            }
            send_msg(fd, "OK|LISTED|" + to_string(it.id));
        } else if (parts[0] == "AUCTION_START" && parts.size()>=3) {
            int iid = stoi(parts[1]); int dur = stoi(parts[2]);
            bool found=false;
            {
                lock_guard<mutex> L(mtx);
                for (auto &it : items) if (it.id==iid && !it.active && !it.sold) { it.active=true; found=true; it.highest_bid = it.base_price; it.highest_bidder=""; break; }
            }
            if (!found) { send_msg(fd, "ERR|CANNOT_START"); continue; }
            send_msg(fd, "OK|AUCTION_STARTED|" + to_string(iid));
            // spawn auction manager thread
            thread([iid,dur](){
                auto deadline = chrono::steady_clock::now() + chrono::seconds(dur);
                int idle_secs = 0;
                while (chrono::steady_clock::now() < deadline) {
                    this_thread::sleep_for(chrono::seconds(1));
                }
                // finalize
                lock_guard<mutex> L(mtx);
                for (auto &it : items) if (it.id==iid) { it.active=false; it.sold=true; break; }
            }).detach();
        } else if (parts[0] == "BID" && parts.size()>=3) {
            int iid = stoi(parts[1]); double amt = stod(parts[2]);
            bool ok=false; string prev_bidder; double prev_amt=0;
            {
                lock_guard<mutex> L(mtx);
                for (auto &it : items) if (it.id==iid && it.active && !it.sold) {
                    if (amt > it.highest_bid) {
                        prev_bidder = it.highest_bidder; prev_amt = it.highest_bid;
                        it.highest_bid = amt; ok=true; it.highest_bidder = "Client"+to_string(clients[fd]);
                    }
                    break;
                }
            }
            if (ok) {
                send_msg(fd, "OK|BID_ACCEPTED");
                // Broadcast update to all clients
                lock_guard<mutex> L(mtx);
                for (auto &p : clients) {
                    int other_fd = p.first;
                    send_msg(other_fd, "UPDATE|BID|" + to_string(iid) + "|" + to_string(amt));
                }
            } else {
                send_msg(fd, "ERR|BID_TOO_LOW_OR_AUCTION_CLOSED");
            }
        } else if (parts[0] == "MINE") {
            // list items
            string out="ITEMS|";
            lock_guard<mutex> L(mtx);
            for (auto &it: items) out += to_string(it.id)+","+it.name+","+to_string(it.base_price)+","+(it.active?"A":"I") + ";" ;
            send_msg(fd, out);
        } else {
            send_msg(fd, "ERR|UNKNOWN_COMMAND");
        }
    }

    // cleanup
    close(fd);
    lock_guard<mutex> L(mtx);
    clients.erase(fd);
}

int main(){
    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    int opt=1; setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    sockaddr_in addr{}; addr.sin_family=AF_INET; addr.sin_port=htons(PORT); addr.sin_addr.s_addr=INADDR_ANY;
    bind(listen_fd, (sockaddr*)&addr, sizeof(addr));
    listen(listen_fd, 10);
    cout << "Auction server listening on " << PORT << endl;
    while (true) {
        sockaddr_in cli; socklen_t cl=sizeof(cli);
        int fd = accept(listen_fd, (sockaddr*)&cli, &cl);
        if (fd < 0) continue;
        thread(client_thread, fd).detach();
    }
    close(listen_fd);
    return 0;
}
