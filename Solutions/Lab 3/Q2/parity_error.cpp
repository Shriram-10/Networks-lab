// parity_error.cpp
#include <bits/stdc++.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <sys/socket.h>
using namespace std;
constexpr int PORT=9200;
bool send_all(int fd,const void* d,size_t l){ const char*p=(const char*)d; size_t s=0; while(s<l){ ssize_t n=send(fd,p+s,l-s,0); if(n<=0) return false; s+=n;} return true; }
bool recv_all(int fd,void* d,size_t l){ char*p=(char*)d; size_t r=0; while(r<l){ ssize_t n=recv(fd,p+r,l-r,0); if(n<=0) return false; r+=n;} return true; }
bool send_msg(int fd,const string&s){ uint32_t n=htonl((uint32_t)s.size()); if(!send_all(fd,&n,4)) return false; return send_all(fd,s.data(),s.size()); }
bool recv_msg(int fd,string &o){ uint32_t n; if(!recv_all(fd,&n,4)) return false; n=ntohl(n); o.resize(n); return recv_all(fd,&o[0],n); }

int main(){
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in serv{}; serv.sin_family=AF_INET; serv.sin_port=htons(PORT);
    inet_pton(AF_INET,"127.0.0.1",&serv.sin_addr);
    if (connect(sock,(sockaddr*)&serv,sizeof(serv))<0){ perror("connect"); return 1; }
    send_msg(sock,"ERROR");
    string r; recv_msg(sock,r); cout<<"Router: "<<r<<"\n";

    // wait for packet from router (from sender)
    string pkt;
    if (!recv_msg(sock,pkt)) { cerr<<"no pkt\n"; close(sock); return 1;}
    cout<<"Received packet: "<<pkt<<"\n";
    // flip one bit randomly with 50% prob
    random_device rd; mt19937 gen(rd()); uniform_int_distribution<int> bit(0,pkt.size()-1);
    bool flip = (uniform_int_distribution<int>(0,1)(gen) == 1);
    if (flip) {
        int idx = bit(gen);
        pkt[idx] = (pkt[idx]=='0')?'1':'0';
        cout<<"Flipped bit "<<idx<<"\n";
    } else cout<<"No flip\n";
    // forward
    send_msg(sock, pkt);
    close(sock);
    return 0;
}
