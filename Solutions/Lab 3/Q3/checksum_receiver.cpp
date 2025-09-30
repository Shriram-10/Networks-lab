// checksum_receiver.cpp
#include <bits/stdc++.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <sys/socket.h>
using namespace std;
constexpr int PORT=9300;
bool send_all(int fd,const void* d,size_t l){ const char*p=(const char*)d; size_t s=0; while(s<l){ ssize_t n=send(fd,p+s,l-s,0); if(n<=0) return false; s+=n;} return true; }
bool recv_all(int fd,void* d,size_t l){ char*p=(char*)d; size_t r=0; while(r<l){ ssize_t n=recv(fd,p+r,l-r,0); if(n<=0) return false; r+=n;} return true; }
bool send_msg(int fd,const string&s){ uint32_t n=htonl((uint32_t)s.size()); if(!send_all(fd,&n,4)) return false; return send_all(fd,s.data(),s.size()); }
bool recv_msg(int fd,string &o){ uint32_t n; if(!recv_all(fd,&n,4)) return false; n=ntohl(n); o.resize(n); return recv_all(fd,&o[0],n); }

uint16_t ones_complement_sum(const vector<uint16_t>& words) {
    uint32_t sum = 0;
    for (auto w : words) sum += w;
    while (sum >> 16) sum = (sum & 0xFFFF) + (sum >> 16);
    return (uint16_t)sum;
}

int main(){
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in serv{}; serv.sin_family=AF_INET; serv.sin_port=htons(PORT);
    inet_pton(AF_INET,"127.0.0.1",&serv.sin_addr);
    if (connect(sock,(sockaddr*)&serv,sizeof(serv))<0){ perror("connect"); return 1; }
    send_msg(sock,"RECEIVER"); string r; recv_msg(sock,r); cout<<"Router: "<<r<<"\n";
    string payload; if(!recv_msg(sock,payload)){ cerr<<"no payload\n"; close(sock); return 1; }
    cout<<"Received payload: "<<payload<<"\n";
    // parse hex words separated by spaces
    stringstream ss(payload);
    vector<uint16_t> words;
    string tok;
    while (ss >> tok) {
        uint16_t v = (uint16_t)strtol(tok.c_str(), nullptr, 16);
        words.push_back(v);
    }
    if (words.empty()) { send_msg(sock, "ERROR"); close(sock); return 0;}
    // last word is checksum
    uint16_t checksum = words.back(); words.pop_back();
    // compute sum of message + checksum
    vector<uint16_t> all = words; all.push_back(checksum);
    uint16_t s = ones_complement_sum(all);
    bool ok = (s == 0xFFFF); // in ones complement, sum including checksum should be all 1s
    send_msg(sock, ok ? "NO_ERROR" : "ERROR");
    cout << "Validation: " << (ok ? "NO_ERROR" : "ERROR") << "\n";
    close(sock);
    return 0;
}
