#pragma once

#include <string>
#include <stdexcept>
#include <iostream>

#ifdef _WIN32
    #define NOMINMAX
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")
    using sock_t = SOCKET;
    #define INVALID_SOCKET_VAL INVALID_SOCKET
    #define SOCKET_ERROR_VAL SOCKET_ERROR
    #define CLOSESOCKET(s) closesocket(s)
    using ssize_t = int;  // Windows doesn't have ssize_t
#else
    #include <sys/types.h>
    #include <sys/socket.h>
    #include <arpa/inet.h>
    #include <netinet/in.h>
    #include <unistd.h>
    #include <netdb.h>
    using sock_t = int;
    #define INVALID_SOCKET_VAL -1
    #define SOCKET_ERROR_VAL -1
    #define CLOSESOCKET(s) close(s)
#endif

inline void socket_startup() {
#ifdef _WIN32
    WSADATA wsa{};
    if (WSAStartup(MAKEWORD(2,2), &wsa) != 0) {
        throw std::runtime_error("WSAStartup failed");
    }
#endif
}

inline void socket_cleanup() {
#ifdef _WIN32
    WSACleanup();
#endif
}

inline sock_t create_tcp_server(int port, int backlog = 1) {
    socket_startup();
    sock_t s = socket(AF_INET, SOCK_STREAM, 0);
    if (s == INVALID_SOCKET_VAL) {
        throw std::runtime_error("socket() failed");
    }

    int opt = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(static_cast<uint16_t>(port));

    if (bind(s, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR_VAL) {
        CLOSESOCKET(s);
        throw std::runtime_error("bind() failed");
    }
    if (listen(s, backlog) == SOCKET_ERROR_VAL) {
        CLOSESOCKET(s);
        throw std::runtime_error("listen() failed");
    }

    return s;
}

inline sock_t create_tcp_client(const std::string &host, int port) {
    socket_startup();
    sock_t s = socket(AF_INET, SOCK_STREAM, 0);
    if (s == INVALID_SOCKET_VAL) throw std::runtime_error("socket() failed (client)");

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(static_cast<uint16_t>(port));

    if (inet_pton(AF_INET, host.c_str(), &addr.sin_addr) <= 0) {
        addr.sin_addr.s_addr = INADDR_ANY;  // fallback
    }

    if (connect(s, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR_VAL) {
        CLOSESOCKET(s);
        throw std::runtime_error("connect() failed");
    }

    return s;
}

inline ssize_t send_all(sock_t s, const char* buf, size_t len) {
    size_t total = 0;
    while (total < len) {
#ifdef _WIN32
        int sent = send(s, buf + total, static_cast<int>(len - total), 0);
        if (sent == SOCKET_ERROR_VAL) return -1;
        total += sent;
#else
        ssize_t sent = ::send(s, buf + total, len - total, 0);
        if (sent == -1) return -1;
        total += static_cast<size_t>(sent);
#endif
    }
    return static_cast<ssize_t>(total);
}

inline ssize_t recv_some(sock_t s, char* buf, size_t len) {
#ifdef _WIN32
    return recv(s, buf, static_cast<int>(len), 0);
#else
    return recv(s, buf, len, 0);
#endif
} 

inline void close_socket(sock_t s) {
    if (s != INVALID_SOCKET_VAL) CLOSESOCKET(s);
}
