// checksum_sender.cpp
#include <bits/stdc++.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <sys/socket.h>
using namespace std;
constexpr int PORT=9300;
// send_all, recv_all, send_msg, recv_msg (same as earlier)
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
uint16_t compute_checksum(const vector<uint16_t>& words) {
    uint16_t s = ones_complement_sum(words);
    return ~s;
}

int main(){
    // connect to router and register SENDER
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in serv{}; serv.sin_family=AF_INET; serv.sin_port=htons(PORT);
    inet_pton(AF_INET,"127.0.0.1",&serv.sin_addr);
    if (connect(sock,(sockaddr*)&serv,sizeof(serv))<0){ perror("connect"); return 1; }
    send_msg(sock,"SENDER"); string r; recv_msg(sock,r); cout<<"Router: "<<r<<"\n";

    // Example: n 16-bit hex values
    vector<uint16_t> words = {0x1234, 0xABCD, 0x00FF};
    uint16_t checksum = compute_checksum(words);
    cout << "Checksum: 0x" << hex << (int)checksum << dec << "\n";
    // send message string as hex words then checksum e.g. "1234 abcd 00ff cksm"
    string payload;
    for (auto w: words) { char tmp[8]; sprintf(tmp, "%04X ", w); payload += tmp; }
    char tmp[8]; sprintf(tmp, "%04X", checksum); payload += tmp;
    send_msg(sock, payload);
    // wait for reply from receiver
    string reply; if (recv_msg(sock, reply)) cout<<"Receiver replied: "<<reply<<"\n"; else cout<<"No reply\n";
    close(sock);
    return 0;
}
