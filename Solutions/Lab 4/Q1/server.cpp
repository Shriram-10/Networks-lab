// math_server.cpp
#include <bits/stdc++.h>
#include <unistd.h>
#include <arpa/inet.h>
using namespace std;

string eval_expr(const string &s) {
    // parse simple binary expression: <num> <op> <num>, spaces optional
    // supports + - * /
    string t; for (char c : s) if (c!='\r' && c!='\n') t += c;
    // find operator (+ - * /) (the first non-digit and non-dot and non-space)
    size_t op_pos = string::npos;
    char op = 0;
    for (size_t i=0;i<t.size();++i){
        if ((t[i] == '+' || t[i]=='-' || t[i]=='*' || t[i]=='/') && !(i==0 && (t[i]=='+'||t[i]=='-'))) {
            op_pos = i; op = t[i]; break;
        }
    }
    if (op_pos==string::npos) return string("ERR|bad_expr");
    string a = t.substr(0, op_pos);
    string b = t.substr(op_pos+1);
    // trim
    auto trim = [](string &x){ size_t p = x.find_first_not_of(" \t"); if (p==string::npos) { x=""; return; } x = x.substr(p); size_t q = x.find_last_not_of(" \t"); x = x.substr(0,q+1);};
    trim(a); trim(b);
    try {
        double A = stod(a);
        double B = stod(b);
        double R = 0;
        if (op == '+') R = A + B;
        else if (op == '-') R = A - B;
        else if (op == '*') R = A * B;
        else if (op == '/') {
            if (B == 0.0) return string("ERR|div_by_zero");
            R = A / B;
        }
        ostringstream os; os<<R;
        return string("OK|") + os.str();
    } catch (...) {
        return string("ERR|parse");
    }
}

int main() {
    int port = 9400;
    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    int opt=1; setsockopt(listen_fd,SOL_SOCKET,SO_REUSEADDR,&opt,sizeof(opt));
    sockaddr_in addr{}; addr.sin_family = AF_INET; addr.sin_port = htons(port); addr.sin_addr.s_addr = INADDR_ANY;
    if (bind(listen_fd, (sockaddr*)&addr, sizeof(addr))<0) { perror("bind"); return 1; }
    if (listen(listen_fd, 8) < 0) { perror("listen"); return 1; }
    printf("Math server listening on %d\n", port);
    while (true) {
        sockaddr_in cli; socklen_t cl = sizeof(cli);
        int fd = accept(listen_fd, (sockaddr*)&cli, &cl);
        if (fd < 0) { perror("accept"); continue; }
        printf("Client connected: %s:%d\n", inet_ntoa(cli.sin_addr), ntohs(cli.sin_port));
        // handle iteratively in same thread
        char buf[1024];
        while (true) {
            ssize_t n = recv(fd, buf, sizeof(buf)-1, 0);
            if (n <= 0) break; // disconnect
            buf[n] = '\0';
            string req(buf);
            string res = eval_expr(req);
            // send plus newline
            string out = res + "\n";
            send(fd, out.c_str(), out.size(), 0);
        }
        close(fd);
        printf("Client disconnected\n");
    }
    close(listen_fd);
    return 0;
}
