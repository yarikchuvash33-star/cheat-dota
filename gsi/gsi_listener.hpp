#pragma once
#include <winsock2.h>
#include <ws2tcpip.h>
#include <string>
#include <functional>
#include <thread>
#include <vector>

#pragma comment(lib, "ws2_32.lib")

class GsiListener {
public:
    using Handler = std::function<void(const std::string&)>;

    bool Start(int port, Handler handler) {
        WSADATA wsa{};
        if (WSAStartup(MAKEWORD(2,2), &wsa) != 0) return false;
        sock_ = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (sock_ == INVALID_SOCKET) return false;

        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        addr.sin_port = htons(static_cast<u_short>(port));
        if (bind(sock_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR) return false;
        if (listen(sock_, SOMAXCONN) == SOCKET_ERROR) return false;

        handler_ = std::move(handler);
        running_ = true;
        thread_ = std::thread([this]{ Loop(); });
        return true;
    }

    void Stop() {
        running_ = false;
        if (sock_ != INVALID_SOCKET) { closesocket(sock_); sock_ = INVALID_SOCKET; }
        if (thread_.joinable()) thread_.join();
        WSACleanup();
    }

private:
    void Loop() {
        while (running_) {
            SOCKET client = accept(sock_, nullptr, nullptr);
            if (client == INVALID_SOCKET) continue;
            
            std::string request;
            char buf[4096];
            int n = 0;
            
            // ИСПРАВЛЕНО: Читаем HTTP-запрос в цикле, пока не найдем конец заголовков
            while ((n = recv(client, buf, sizeof(buf), 0)) > 0) {
                request.append(buf, n);
                // Ищем конец заголовков (двойной перенос строки)
                if (request.find("\r\n\r\n") != std::string::npos) {
                    break;
                }
            }

            if (!request.empty() && handler_) {
                // Находим начало JSON-тела (после заголовков)
                auto pos = request.find("\r\n\r\n");
                if (pos != std::string::npos) {
                    handler_(request.substr(pos + 4));
                }
            }

            const char* ok = "HTTP/1.1 200 OK\r\nContent-Length: 0\r\n\r\n";
            send(client, ok, static_cast<int>(strlen(ok)), 0);
            closesocket(client);
        }
    }

    SOCKET sock_ = INVALID_SOCKET;
    bool running_ = false;
    std::thread thread_;
    Handler handler_;
};
