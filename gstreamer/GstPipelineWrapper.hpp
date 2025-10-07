#pragma once

#include <gst/gst.h>
#include <gst/app/gstappsink.h>
#include <gst/allocators/allocators.h> // GST_MAP_MODE_READ, etc.
#include <string>
#include <cstdint>
#include <vector>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <unistd.h> // para dup()
#include <stdexcept>
#include <ostream>
#include <iostream>
#include <chrono>
#include <sys/mman.h> // para mmap()


class GstPipelineWrapper {
public:
    GstPipelineWrapper(const std::string& device, int width, int height, double fps);
    ~GstPipelineWrapper();

private:
    GstElement *filter = nullptr; // Elemento glfilterapp
    GstElement* pipeline;
    bool running;
};
