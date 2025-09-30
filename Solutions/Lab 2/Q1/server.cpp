#include <iostream>
#include <string>
#include <stack>
#include <cstring>
#include <cstdlib>
#include <unistd.h>
#include <arpa/inet.h>

using namespace std;

// Simple postfix evaluator (for single-digit operators)
int evaluate(const string &expr) {
    stack<int> st;
    for (size_t i = 0; i < expr.size(); i++) {
        if (isdigit(expr[i])) {
            int num = 0;
            while (i < expr.size() && isdigit(expr[i])) {
                num = num*10 + (expr[i]-'0');
                i++;
            }
            i--; // adjust index after number
            st.push(num);
        } else if (expr[i]=='+' || expr[i]=='-' || expr[i]=='*' || expr[i]=='/') {
            if (st.size()<2) return 0; // invalid expression
            int b = st.top(); st.pop();
            int a = st.top(); st.pop();
            switch(expr[i]){
                case '+': st.push(a+b); break;
                case '-': st.push(a-b); break;
                case '*': st.push(a*b); break;
                case '/': st.push(a/b); break;
            }
        }
    }
    return st.empty()?0:st.top();
}

int main() {
    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd < 0) { perror("socket"); return 1; }

    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(9000);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(listen_fd, (sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind"); return 1;
    }

    if (listen(listen_fd, 5) < 0) { perror("listen"); return 1; }

    cout << "Server listening on port 9000..." << endl;

    while (true) {
        sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        int client_fd = accept(listen_fd, (sockaddr*)&client_addr, &client_len);
        if (client_fd < 0) { perror("accept"); continue; }

        char buffer[1024];
        int n = recv(client_fd, buffer, sizeof(buffer)-1, 0);
        if (n <= 0) { close(client_fd); continue; }
        buffer[n] = '\0';

        string expr(buffer);
        int result = evaluate(expr);
        string res_str = to_string(result);

        send(client_fd, res_str.c_str(), res_str.size(), 0);
        close(client_fd);
    }

    close(listen_fd);
    return 0;
}
