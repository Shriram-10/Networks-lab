// parity_sender.cpp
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

// compute hamming parity bits for m-bit message, return packet string of '0'/'1'
string make_hamming(const vector<int>& data_bits) {
    int m = data_bits.size();
    int r = 0;
    while ((1<<r) < m + r + 1) r++;
    int total = m + r;
    vector<int> code(total+1, 0); // 1-based
    // place data bits into non-power-of-two positions
    int dbi = 0;
    for (int i=1;i<=total;i++){
        if ((i & (i-1)) == 0) continue; // parity pos
        code[i] = data_bits[dbi++];
    }
    // compute parity bits
    for (int i=0;i<r;i++){
        int ppos = (1<<i);
        int parity = 0;
        for (int j=1;j<=total;j++){
            if (j & ppos) parity ^= code[j];
        }
        code[ppos] = parity;
    }
    string out;
    for (int i=1;i<=total;i++) out.push_back(code[i]?'1':'0');
    return out;
}

int main(){
    // connect to router and register as SENDER
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in serv{}; serv.sin_family=AF_INET; serv.sin_port=htons(PORT);
    inet_pton(AF_INET,"127.0.0.1",&serv.sin_addr);
    if (connect(sock,(sockaddr*)&serv,sizeof(serv))<0){ perror("connect"); return 1; }
    // register
    send_msg(sock,"SENDER");
    string r; recv_msg(sock,r); cout<<"Router: "<<r<<"\n";

    // Example: message length 5, value 10101
    vector<int> bits = {1,0,1,0,1};
    string packet = make_hamming(bits);
    cout<<"Built packet: "<<packet<<"\n";
    send_msg(sock, packet);

    // wait for ack from receiver (via router)
    string reply;
    if (recv_msg(sock, reply)) {
        cout << "Reply from receiver: " << reply << "\n";
    } else {
        cout << "No reply\n";
    }
    close(sock);
    return 0;
}
