#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include <chrono>
#include <cstring>
#include <iostream>
#include <thread>

static const int PORT = 5000;
static const int N_ITERS = 10;

// читаем ровно len байт
bool recvAll(int sock, void* buf, size_t len) {
    char* p = static_cast<char*>(buf);
    size_t total = 0;
    while (total < len) {
        ssize_t n = recv(sock, p + total, len - total, 0);
        if (n <= 0) return false;
        total += static_cast<size_t>(n);
    }
    return true;
}

// пишем ровно len байт
bool sendAll(int sock, const void* buf, size_t len) {
    const char* p = static_cast<const char*>(buf);
    size_t total = 0;
    while (total < len) {
        ssize_t n = send(sock, p + total, len - total, 0);
        if (n <= 0) return false;
        total += static_cast<size_t>(n);
    }
    return true;
}

// логика сервера: инициирует ping, ждёт pong, несколько итераций
void run_server(int conn_fd) {
    std::cout << "[server] started\n";
    int32_t value = 0;

    for (int i = 0; i < N_ITERS; ++i) {
        value = i;

        // сервер "отдаёт мяч"
        std::cout << "[server] sending ball with value " << value << "\n";
        if (!sendAll(conn_fd, &value, sizeof(value))) {
            std::cerr << "[server] send error\n";
            break;
        }
        std::cout << "[server] ball sent, waiting for return...\n";

        int32_t reply = 0;

        // сервер "принимает мяч"
        if (!recvAll(conn_fd, &reply, sizeof(reply))) {
            std::cerr << "[server] recv error\n";
            break;
        }
        std::cout << "[server] received ball back with value " << reply << "\n";
    }

    std::cout << "[server] done\n";
}

// логика клиента: принимает, "работает" (sleep), отвечает
void run_client() {
    std::cout << "[client] started\n";

    int sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_fd < 0) {
        perror("socket");
        return;
    }

    sockaddr_in serv_addr{};
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);
    if (inet_pton(AF_INET, "127.0.0.1", &serv_addr.sin_addr) <= 0) {
        perror("inet_pton");
        close(sock_fd);
        return;
    }

    if (connect(sock_fd, reinterpret_cast<sockaddr*>(&serv_addr), sizeof(serv_addr)) < 0) {
        perror("connect");
        close(sock_fd);
        return;
    }

    std::cout << "[client] connected to 127.0.0.1:" << PORT << "\n";

    for (int i = 0; i < N_ITERS; ++i) {
        int32_t value = 0;

        // клиент принимает "мяч"
        if (!recvAll(sock_fd, &value, sizeof(value))) {
            std::cerr << "[client] recv error\n";
            break;
        }
        std::cout << "[client] received ball with value " << value << "\n";

        // симуляция полезной работы
        std::cout << "[client] processing the ball...\n";
        std::this_thread::sleep_for(std::chrono::milliseconds(200));

        ++value;  // "обработали" данные

        // клиент отдаёт "мяч" обратно
        std::cout << "[client] sending ball back with value " << value << "\n";
        if (!sendAll(sock_fd, &value, sizeof(value))) {
            std::cerr << "[client] send error\n";
            break;
        }
    }

    std::cout << "[client] done\n";
    close(sock_fd);
}

int main() {
    // создаём listening-сокет до fork, чтобы сервер точно был готов
    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd < 0) {
        perror("socket");
        return 1;
    }

    int opt = 1;
    if (setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("setsockopt");
        close(listen_fd);
        return 1;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);

    if (bind(listen_fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        perror("bind");
        close(listen_fd);
        return 1;
    }

    if (listen(listen_fd, 1) < 0) {
        perror("listen");
        close(listen_fd);
        return 1;
    }

    std::cout << "[main] listening on port " << PORT << "\n";

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        close(listen_fd);
        return 1;
    }

    if (pid == 0) {
        // дочерний процесс — клиент
        close(listen_fd);

        // небольшая пауза, чтобы родитель успел войти в accept
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        run_client();
        return 0;
    } else {
        // родительский процесс — сервер
        sockaddr_in client_addr{};
        socklen_t client_len = sizeof(client_addr);
        int conn_fd = accept(listen_fd, reinterpret_cast<sockaddr*>(&client_addr), &client_len);
        if (conn_fd < 0) {
            perror("accept");
            close(listen_fd);
            return 1;
        }

        std::cout << "[server] client connected\n";
        run_server(conn_fd);

        close(conn_fd);
        close(listen_fd);

        // ждём завершения клиента
        int status = 0;
        waitpid(pid, &status, 0);
        std::cout << "[main] child exited with status " << status << "\n";
    }

    return 0;
}
