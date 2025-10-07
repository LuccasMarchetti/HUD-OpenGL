#include "VideoDeviceUtils.hpp"
#include <iostream>
#include <filesystem>
#include <fcntl.h>
#include <unistd.h>
#include <linux/videodev2.h>
#include <sys/ioctl.h>
#include <cstring>
#include <errno.h>

namespace fs = std::filesystem;

std::vector<std::string> listVideoDevices() {
    std::vector<std::string> devices;
    std::string path = "/dev";

    for (const auto& entry : fs::directory_iterator(path)) {
        std::string filename = entry.path().filename();
        if (filename.rfind("video", 0) == 0) {
            devices.push_back(entry.path());
        }
    }

    return devices;
}

std::string getDeviceName(const std::string& devicePath) {
    int fd = open(devicePath.c_str(), O_RDWR);
    if (fd == -1) {
        return {};
    }

    struct v4l2_capability cap{};
    std::string name;

    if (ioctl(fd, VIDIOC_QUERYCAP, &cap) == 0) {
        name = reinterpret_cast<char*>(cap.card);
    }

    close(fd);
    return name;
}

DeviceConfig getMaxFpsConfig(const std::string& devicePath) {
    DeviceConfig bestConfig{};
    bestConfig.path = devicePath;
    bestConfig.name = getDeviceName(devicePath);

    int fd = open(devicePath.c_str(), O_RDWR);
    if (fd == -1) {
        return bestConfig;
    }

    struct v4l2_fmtdesc fmtdesc{};
    fmtdesc.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;

    for (fmtdesc.index = 0; ioctl(fd, VIDIOC_ENUM_FMT, &fmtdesc) == 0; fmtdesc.index++) {
        struct v4l2_frmsizeenum frmsize{};
        frmsize.pixel_format = fmtdesc.pixelformat;

        for (frmsize.index = 0; ioctl(fd, VIDIOC_ENUM_FRAMESIZES, &frmsize) == 0; frmsize.index++) {
            if (frmsize.type != V4L2_FRMSIZE_TYPE_DISCRETE)
                continue;

            uint32_t width = frmsize.discrete.width;
            uint32_t height = frmsize.discrete.height;

            struct v4l2_frmivalenum frmival{};
            frmival.pixel_format = fmtdesc.pixelformat;
            frmival.width = width;
            frmival.height = height;

            double maxFps = 0.0;

            for (frmival.index = 0; ioctl(fd, VIDIOC_ENUM_FRAMEINTERVALS, &frmival) == 0; frmival.index++) {
                if (frmival.type != V4L2_FRMIVAL_TYPE_DISCRETE)
                    continue;

                double fps = static_cast<double>(frmival.discrete.denominator) /
                             frmival.discrete.numerator;

                if (fps > maxFps) {
                    maxFps = fps;
                }
            }

            if (maxFps > bestConfig.fps && width <= 1900) {
                bestConfig.fps = maxFps;
                bestConfig.width = width;
                bestConfig.height = height;
            }
        }
    }

    close(fd);
    return bestConfig;
}

DeviceConfig findOverallMaxFpsConfig() {
    auto devices = listVideoDevices();
    DeviceConfig maxConfig{};

    for (const auto& device : devices) {
        auto config = getMaxFpsConfig(device);
        std::cout << "Device: " << config.name
                  << ", Max FPS: " << config.fps
                  << ", Resolution: " << config.width << "x" << config.height << std::endl;
        if (config.fps > maxConfig.fps) {
            maxConfig = config;
        }
    }

    return maxConfig;
}

