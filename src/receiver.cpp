#include <iostream>
#include <thread>
#include <string>
#include <vector>
#include <sstream>
#include <fstream>
#include <cstdint>
#include <cmath>

#include "net_utils.hpp"
#include "common.hpp"
#include "altitude_utils.h"

// Fix for Windows: ssize_t is not defined
#ifdef _WIN32
using ssize_t = int;
#endif

int main(int argc, char** argv) {
    if (argc < 2) { std::cout << "Usage: receiver <port> [--csv out.csv]\n"; return 1; }

    int port = std::stoi(argv[1]);
    std::string csv_file;
    if (argc >= 4 && std::string(argv[2]) == "--csv") csv_file = argv[3];

    try {
        sock_t server = create_tcp_server(port, 1);
        std::cout << "Receiver listening on port " << port << "\n";

        sockaddr_in client_addr{};
        socklen_t client_len = sizeof(client_addr);
        sock_t client = accept(server, (sockaddr*)&client_addr, &client_len);
        if (client == INVALID_SOCKET) { std::cerr << "accept failed\n"; return 2; }
        std::cout << "Accepted connection.\n";

        std::ofstream csv;
        if (!csv_file.empty()) { csv.open(csv_file); csv << "timestamp_ms,altitude\n"; }

        std::vector<double> values;
        size_t anomalies = 0;
        size_t total = 0;

        std::string buffer;
        buffer.reserve(1024);
        char recvbuf[512];

        while (true) {
            ssize_t r = recv_some(client, recvbuf, sizeof(recvbuf));
            if (r == 0) break;
            else if (r < 0) { std::cerr << "recv error\n"; break; }

            buffer.append(recvbuf, recvbuf + r);

            size_t pos;
            while ((pos = buffer.find('\n')) != std::string::npos) {
                std::string line = buffer.substr(0, pos);
                buffer.erase(0, pos + 1);

                uint64_t ts;
                char type;
                std::string valstr;
                if (!CommonUtils::parse_packet_text(line, ts, type, valstr)) {
                    std::cerr << "Invalid packet: " << line << "\n";
                    continue;
                }

                if (type == 'd') {
                    double v = 0.0;
                    try { v = std::stod(valstr); } catch(...) { continue; }
                    total++;
                    if (!values.empty()) {
                        double delta = std::abs(v - values.back());
                        if (delta > 100.0) { anomalies++; std::cout << "Anomaly detected: jump of " << delta << " ft at sample " << total << "\n"; }
                    }
                    values.push_back(v);
                    if (csv.is_open()) csv << ts << "," << v << "\n";
                } else {
                    std::cout << "Received type " << type << " (not processed)\n";
                }
            }
        }

        close_socket(client);
        close_socket(server);
        if (csv.is_open()) csv.close();

        std::cout << "Receiver summary:\n";
        std::cout << "  Total data points: " << total << "\n";
        std::cout << "  Anomalies detected: " << anomalies << "\n";

    } catch (const std::exception &ex) { std::cerr << "Exception: " << ex.what() << "\n"; return 2; }

    socket_cleanup();
    return 0;
}
