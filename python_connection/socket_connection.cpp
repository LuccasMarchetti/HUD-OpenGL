#include "socket_connection.hpp"

SocketConnection::SocketConnection(const char* socket_path)
    : server_fd_(-1), client_fd_(-1), socket_path_(socket_path) {
    server_fd_ = socket(AF_UNIX, SOCK_STREAM, 0);
    if (server_fd_ < 0) {
        std::cerr << "Erro ao criar socket\n";
        return;
    }

    sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    std::strncpy(addr.sun_path, socket_path_.c_str(), sizeof(addr.sun_path) - 1);
    unlink(socket_path_.c_str());
    if (bind(server_fd_, (sockaddr*)&addr, sizeof(addr)) < 0) {
        std::cerr << "Erro ao fazer bind\n";
        cleanup();
        return;
    }
    listen(server_fd_, 1);
}

SocketConnection::~SocketConnection() {
    cleanup();
}

bool SocketConnection::waitForClient() {
    std::cout << "Aguardando conexão do Python...\n";
    client_fd_ = accept(server_fd_, nullptr, nullptr);
    if (client_fd_ < 0) {
        std::cerr << "Erro ao aceitar conexão\n";
        return false;
    }
    std::cout << "Conexão estabelecida!\n";
    setNonBlocking(client_fd_);
    return true;
}

bool SocketConnection::readHudData(HudData& data) {
    if (client_fd_ < 0) return false;
    std::cout << "Lendo dados do socket...\n";

    fd_set readfds;
    FD_ZERO(&readfds);
    FD_SET(client_fd_, &readfds);
    struct timeval timeout;
    timeout.tv_sec = 0;
    timeout.tv_usec = 0; // 0ms

    int ready = select(client_fd_ + 1, &readfds, nullptr, nullptr, &timeout);
    if (ready > 0 && FD_ISSET(client_fd_, &readfds)) {
        std::cout << "Dados prontos para leitura...\n";
        ssize_t n = read(client_fd_, &data, sizeof(data));
        std::cout << "Bytes lidos: " << n << std::endl;
        std::cout << "Dados: roll=" << data.roll << " pitch=" << data.pitch << " yaw=" << data.yaw
                  << " airspeed=" << data.airspeed << " altitude=" << data.altitude
                  << " alijamento=" << static_cast<int>(data.alijamento) << std::endl;
        if (n == sizeof(data)) {
            return true;
        }
    }
    return false;
}

void SocketConnection::closeClient() {
    if (client_fd_ >= 0) {
        close(client_fd_);
        client_fd_ = -1;
    }
}

bool SocketConnection::isClientConnected() const {
    return client_fd_ >= 0;
}

void SocketConnection::setNonBlocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

void SocketConnection::cleanup() {
    closeClient();
    if (server_fd_ >= 0) {
        close(server_fd_);
        server_fd_ = -1;
    }
    unlink(socket_path_.c_str());
}