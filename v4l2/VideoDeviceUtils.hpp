#pragma once

#include <string>
#include <vector>
#include <cstdint>

struct DeviceConfig {
    std::string path;
    std::string name;
    uint32_t width = 0;
    uint32_t height = 0;
    double fps = 0.0;
};

/// Lista os dispositivos de vídeo disponíveis (/dev/videoX)
std::vector<std::string> listVideoDevices();

/// Obtém o nome amigável do dispositivo (ex.: "USB Camera")
std::string getDeviceName(const std::string& devicePath);

/// Encontra a configuração (resolução e framerate) que permite o maior FPS no dispositivo
DeviceConfig getMaxFpsConfig(const std::string& devicePath);

/// Busca entre todos os dispositivos aquele que tem o maior FPS possível em qualquer resolução
DeviceConfig findOverallMaxFpsConfig();
