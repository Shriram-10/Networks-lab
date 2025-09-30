// parity_router_server.cpp
#include <bits/stdc++.h>
#include <thread>
#include <mutex>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
using namespace std;
constexpr int PORT = 9200;

bool send_all(int fd, const void* data, size_t len) {
    const char* p=(const char*)data; size_t s=0;
    while(s<len){ ssize_t n=send(fd,p+s,len-s,0); if(n<=0) return false; s+=n;}
    return true;
}
bool recv_all(int fd, void* data, size_t len) {
    char* p=(char*)data; size_t r=0;
    while(r<len){ ssize_t n=recv(fd,p+r,len-r,0); if(n<=0) return false; r+=n;}
    return true;
}
bool send_msg(int fd, const string &s){
    uint32_t n=htonl((uint32_t)s.size()); if(!send_all(fd,&n,4)) return false; return send_all(fd,s.data(),s.size());
}
bool recv_msg(int fd, string &out){
    uint32_t n; if(!recv_all(fd,&n,4)) return false; n=ntohl(n); out.resize(n); return recv_all(fd,&out[0],n);
}

mutex mtx;
int fd_sender=-1, fd_error=-1, fd_receiver=-1;

void handle_client(int fd) {
    // first msg should identify role: SENDER, ERROR, RECEIVER
    string role;
    if (!recv_msg(fd, role)) { close(fd); return; }
    {
        lock_guard<mutex> L(mtx);
        if (role=="SENDER") fd_sender=fd;
        else if (role=="ERROR") fd_error=fd;
        else if (role=="RECEIVER") fd_receiver=fd;
        else { send_msg(fd,"ERR|UNKNOWN_ROLE"); close(fd); return; }
    }
    send_msg(fd,"OK|REGISTERED");

    // Relay loop: server will act as router only, waiting for packets from sender then forwarding
    while (true) {
        string msg;
        if (!recv_msg(fd, msg)) break;
        // if sender: forward to error client
        if (fd == fd_sender) {
            lock_guard<mutex> L(mtx);
            if (fd_error>0) send_msg(fd_error, msg);
            else if (fd_receiver>0) send_msg(fd_receiver, msg); // if no error client, forward directly
        } else if (fd == fd_error) {
            lock_guard<mutex> L(mtx);
            if (fd_receiver>0) send_msg(fd_receiver, msg);
        } else if (fd == fd_receiver) {
            // receiver reply should go back to sender
            lock_guard<mutex> L(mtx);
            if (fd_sender>0) send_msg(fd_sender, msg);
        }
    }

    // cleanup
    lock_guard<mutex> L(mtx);
    if (fd==fd_sender) fd_sender=-1;
    if (fd==fd_error) fd_error=-1;
    if (fd==fd_receiver) fd_receiver=-1;
    close(fd);
}

int main(){
    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    int opt=1; setsockopt(listen_fd,SOL_SOCKET,SO_REUSEADDR,&opt,sizeof(opt));
    sockaddr_in addr{}; addr.sin_family=AF_INET; addr.sin_port=htons(PORT); addr.sin_addr.s_addr=INADDR_ANY;
    bind(listen_fd,(sockaddr*)&addr,sizeof(addr)); listen(listen_fd,5);
    cout<<"Parity router on "<<PORT<<"\n";

    while (true) {
        sockaddr_in cli; socklen_t cl=sizeof(cli);
        int fd = accept(listen_fd,(sockaddr*)&cli,&cl);
        if (fd<0) continue;
        thread(handle_client, fd).detach();
    }
    close(listen_fd);
    return 0;
}
