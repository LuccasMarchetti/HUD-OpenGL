#include <gst/gst.h>
#include <gst/gl/gl.h>
#include <gst/gl/gstgldisplay.h>
#include <gst/gl/gstglcontext.h>
#include <gst/gl/gstglwindow.h>
#include <gst/gl/gstglfilter.h>

#include <string>
#include <condition_variable>
#include <chrono>
#include <cmath>

#include "HUD/auxilio.hpp"
#include "v4l2/VideoDeviceUtils.hpp"
#include "gstreamer/GstPipelineWrapper.hpp"
#include "python_connection/socket_connection.hpp"

#include <cstdlib>
#include <iostream>
#include <string>
#include <fstream>
#include <dirent.h>

SocketConnection socketConnection("/tmp/hud.sock");

DeviceConfig CAMERA_CONFIG;

extern "C" int client_draw(GstElement* object, guint texture, guint width, guint height, void* data);

int main(int argc, char *argv[]) {

    socketConnection.waitForClient();

	CAMERA_CONFIG = findOverallMaxFpsConfig();
	GstPipelineWrapper pipelineWrapper(CAMERA_CONFIG.path, CAMERA_CONFIG.width, CAMERA_CONFIG.height, CAMERA_CONFIG.fps);

	std::cout << "Pipeline running. Press Enter to quit..." << std::endl;
	std::cin.get();
    socketConnection.~SocketConnection();
	pipelineWrapper.~GstPipelineWrapper();
	return 0;
}
