#include <gst/gst.h>
#include <gst/gl/gl.h>
#include <gst/gl/gstgldisplay.h>
#include <gst/gl/gstglcontext.h>
#include <gst/gl/gstglwindow.h>
#include <gst/gl/gstglfilter.h>

#include "../HUD/auxilio.hpp"
#include "GstPipelineWrapper.hpp"

extern "C" int client_draw(GstElement* object, guint texture, guint width, guint height, void* data);

GstPipelineWrapper::GstPipelineWrapper(const std::string& device, int width, int height, double fps)
    : pipeline(nullptr), running(false) {

    gst_init(nullptr, nullptr);
    // Verifica se v4l2jpegdec está disponível
    const char* jpeg_decoder = nullptr;
    if (gst_element_factory_find("v4l2jpegdec")) {
        jpeg_decoder = "v4l2jpegdec";
        std::cout << "Usando v4l2jpegdec" << std::endl;
    } else {
        jpeg_decoder = "jpegdec";
        std::cout << "Usando jpegdec" << std::endl;
    }

    const char* jpeg_encoder = nullptr;
    if (gst_element_factory_find("v4l2jpegenc")) {
        jpeg_encoder = "v4l2jpegenc";
        std::cout << "Usando v4l2jpegenc" << std::endl;
    } else {
        jpeg_encoder = "jpegenc";
        std::cout << "Usando jpegenc" << std::endl;
    }

    const char* video_converter = nullptr;
    if (gst_element_factory_find("imxvideoconvert_g2d")) {
        video_converter = "imxvideoconvert_g2d";
        std::cout << "Usando imxvideoconvert_g2d" << std::endl;
    } else {
        video_converter = "videoconvert";
        std::cout << "Usando videoconvert" << std::endl;
    }

    std::string pipeline_desc;

    if (fps < 1) {
        std::cout << "Nenhuma câmera USB encontrada. Buscando câmera CSI..." << std::endl;
        const char* libcamerasrc = nullptr;
        if (gst_element_factory_find("libcamerasrc")) {
            std::cout << "Usando libcamerasrc" << std::endl;
            libcamerasrc = "libcamerasrc";
        } else {
            std::cout << "libcamerasrc não encontrado!\nCertifique-se de que haja uma câmera conectada à placa" << std::endl;
            throw std::runtime_error("Câmera ausente ou falta de Plugin libcamerasrc");
        }
        pipeline_desc =
            std::string("libcamerasrc ! video/x-raw, format=I420") +
            " ! glupload ! glcolorconvert ! glfilterapp name=filter ! gldownload"
            " ! " + video_converter + " ! video/x-raw,format=YUY2"
            " ! " + jpeg_encoder +
            // "! filesink location=ihaaa.jpeg sync=false ";
            " ! tcpserversink host=0.0.0.0 port=" + std::to_string(6000);
    } else {
        std::string fps_str;
        if (fps == static_cast<int>(fps)) {
            fps_str = std::to_string(static_cast<int>(fps)) + "/1";
        } else {
            fps_str = std::to_string(fps);
            // Remove trailing zeros and possible trailing dot
            fps_str.erase(fps_str.find_last_not_of('0') + 1, std::string::npos);
            if (!fps_str.empty() && fps_str.back() == '.') {
                fps_str.pop_back();
            }
        }

        pipeline_desc =
            " v4l2src device=" + device +
            " ! image/jpeg, width=" + std::to_string(1280) +
            ",height=" + std::to_string(720) +
            ",framerate=" + fps_str + " "
            "! " + jpeg_decoder +
            " ! glupload ! glcolorconvert ! glfilterapp name=filter ! gldownload "
            "! " + video_converter + " ! video/x-raw,format=YUY2 "
            "! " + jpeg_encoder +
            // "! filesink location=ihaaa.jpeg sync=false ";
            " ! tcpserversink host=0.0.0.0 port=" + std::to_string(6000);
            // " !  filesink location=/run/media/mmcblk1p1/video.avi buffer-mode=unbuffered sync = false";

            // std::string pipeline_desc =
            // "appsrc name=mysrc format=time "
            // "caps=video/x-raw,format=RGBA,width=" + std::to_string(width) +
            // ",height=" + std::to_string(height) +
            // ",framerate=" + std::to_string((int)fps) + "/1 "
            // "! queue leaky=downstream max-size-buffers=16 "
            // "! imxvideoconvert_g2d "
            // "! video/x-raw,format=YUY2 "    
            // "! v4l2jpegenc "
            // "! rtpjpegpay "
            // "! udpsink host=" + host +
            // " port=" + std::to_string(port) + 
            // " sync=false async=false";
    }
    

    

    printf("Pipeline: %s\n", pipeline_desc.c_str());
	GError *error = nullptr;
	GstElement *pipeline = gst_parse_launch(pipeline_desc.c_str(), &error);
	if (!pipeline) {
		std::cerr << "Failed to create pipeline: " << error->message << std::endl;
		g_error_free(error);
		return;
	}

	// Obtenha o elemento glfilterapp
	filter = gst_bin_get_by_name(GST_BIN(pipeline), "filter");
	if (!filter) {
		std::cerr << "Could not get glfilterapp element." << std::endl;
		gst_object_unref(pipeline);
		return;
	}
	g_signal_connect(filter, "client-draw", G_CALLBACK(client_draw), nullptr);

	gst_element_set_state(pipeline, GST_STATE_PLAYING);
}

GstPipelineWrapper::~GstPipelineWrapper() {
    gst_element_set_state(pipeline, GST_STATE_NULL);
	gst_object_unref(filter);
	gst_object_unref(pipeline);
}

