// parity_receiver.cpp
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

vector<int> compute_parity(const string &pkt) {
    int total = pkt.size();
    int r = 0; while ((1<<r) <= total) r++;
    vector<int> parity_positions;
    for (int i=0;i<r;i++) parity_positions.push_back(1<<i);
    vector<int> results;
    for (int p : parity_positions) {
        int parity = 0;
        for (int j=1;j<=total;j++) {
            if (j & p) parity ^= (pkt[j-1]-'0');
        }
        results.push_back(parity);
    }
    return results;
}

int main(){
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in serv{}; serv.sin_family=AF_INET; serv.sin_port=htons(PORT);
    inet_pton(AF_INET,"127.0.0.1",&serv.sin_addr);
    if (connect(sock,(sockaddr*)&serv,sizeof(serv))<0){ perror("connect"); return 1; }
    send_msg(sock,"RECEIVER");
    string r; recv_msg(sock,r); cout<<"Router: "<<r<<"\n";

    string pkt;
    if (!recv_msg(sock, pkt)) { cerr<<"no pkt\n"; close(sock); return 1; }
    cout<<"Receiver got pkt: "<<pkt<<"\n";
    vector<int> parity = compute_parity(pkt);
    // recompute parity and see if all zeros for syndrome
    // For Hamming, if syndrome all zero -> no error
    bool error=false;
    for (int v : parity) if (v!=0) error=true;
    string resp = error ? "ERROR" : "NO_ERROR";
    send_msg(sock, resp);
    cout<<"Sent back: "<<resp<<"\n";
    close(sock);
    return 0;
}
