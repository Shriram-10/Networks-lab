// checksum_error.cpp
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

int main(){
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in serv{}; serv.sin_family=AF_INET; serv.sin_port=htons(PORT);
    inet_pton(AF_INET,"127.0.0.1",&serv.sin_addr);
    if (connect(sock,(sockaddr*)&serv,sizeof(serv))<0){ perror("connect"); return 1; }
    send_msg(sock,"ERROR"); string r; recv_msg(sock,r); cout<<"Router: "<<r<<"\n";
    string payload; if(!recv_msg(sock,payload)){ cerr<<"no payload\n"; close(sock); return 1;}
    cout<<"Received: "<<payload<<"\n";
    // randomly flip a character within the string representation
    random_device rd; mt19937 g(rd()); uniform_int_distribution<int> id(0,(int)payload.size()-1);
    if (uniform_int_distribution<int>(0,1)(g)==1) {
        int idx = id(g);
        payload[idx] = (payload[idx]=='0')?'1':(payload[idx]=='1'?'0':payload[idx]^0x1);
        cout<<"Corrupted at "<<idx<<"\n";
    } else cout<<"No corruption introduced\n";
    send_msg(sock, payload);
    close(sock);
    return 0;
}
