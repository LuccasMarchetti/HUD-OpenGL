#pragma once

#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <iostream>
#include <cstring>
#include <cstdint>
#include <fcntl.h>

#pragma pack(push, 1)
struct HudData {
    float roll = 0.0f;
    float pitch = 0.0f;
    float yaw = 0.0f;
    float airspeed = 0.0f;
    int altitude = 0;
    uint8_t alijamento = 0;
};
#pragma pack(pop)

class SocketConnection {
public:
    SocketConnection(const char* socket_path = "/tmp/hud.sock");
    ~SocketConnection();

    bool waitForClient();
    bool readHudData(HudData& data);
    void closeClient();
    bool isClientConnected() const;

private:
    int server_fd_;
    int client_fd_;
    std::string socket_path_;

    void setNonBlocking(int fd);
    void cleanup();
};