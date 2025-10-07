Factory Details:
  Rank                     none (0)
  Long-name                OpenGL uploader
  Klass                    Filter/Video
  Description              Uploads data into OpenGL
  Author                   Matthew Waters <matthew@centricular.com>
  Documentation            https://gstreamer.freedesktop.org/documentation/opengl/glupload.html

Plugin Details:
  Name                     opengl
  Description              OpenGL plugin
  Filename                 /usr/lib/gstreamer-1.0/libgstopengl.so
  Version                  1.24.0
  License                  LGPL
  Source module            gst-plugins-base
  Documentation            https://gstreamer.freedesktop.org/documentation/opengl/
  Source release date      2024-03-04
  Binary package           GStreamer Base Plug-ins source release
  Origin URL               Unknown package origin

GObject
 +----GInitiallyUnowned
       +----GstObject
             +----GstElement
                   +----GstBaseTransform
                         +----GstGLBaseFilter
                               +----GstGLUploadElement

Pad Templates:
  SINK template: 'sink'
    Availability: Always
    Capabilities:
      video/x-raw(memory:DMABuf, meta:GstVideoOverlayComposition)
                 format: DMA_DRM
                  width: [ 1, 2147483647 ]
                 height: [ 1, 2147483647 ]
              framerate: [ 0/1, 2147483647/1 ]
      video/x-raw(memory:GLMemory, meta:GstVideoOverlayComposition)
                 format: { (string)RGBA, (string)BGRA, (string)RGBx, (string)BGRx, (string)ARGB, (string)ABGR, (string)xRGB, (string)xBGR, (string)GBRA, (string)GBR, (string)RGBP, (string)BGRP, (string)RGB, (string)BGR, (string)RGB16, (string)BGR16, (string)AYUV, (string)VUYA, (string)A444, (string)A422, (string)Y410, (string)I420, (string)YV12, (string)NV12, (string)NV21, (string)NV16, (string)NV61, (string)YUY2, (string)UYVY, (string)Y210, (string)Y41B, (string)Y42B, (string)Y444, (string)GRAY8, (string)GRAY16_LE, (string)GRAY16_BE, (string)ARGB64, (string)A420, (string)AV12, (string)NV12_16L32S, (string)NV12_4L4, (string)RBGA, (string)RGBA64_LE, (string)BGR10A2_LE, (string)RGB10A2_LE, (string)P010_10LE, (string)P012_LE, (string)P016_LE, (string)Y212_LE, (string)Y412_LE, (string)A444_16LE, (string)A422_16LE, (string)A420_16LE, (string)A444_12LE, (string)A422_12LE, (string)A420_12LE, (string)A420_10LE, (string)A422_10LE, (string)A444_10LE, (string)I420_12LE, (string)I420_10LE }
                  width: [ 1, 2147483647 ]
                 height: [ 1, 2147483647 ]
              framerate: [ 0/1, 2147483647/1 ]
      video/x-raw(memory:SystemMemory, meta:GstVideoOverlayComposition)
                 format: { (string)RGBA, (string)BGRA, (string)RGBx, (string)BGRx, (string)ARGB, (string)ABGR, (string)xRGB, (string)xBGR, (string)GBRA, (string)GBR, (string)RGBP, (string)BGRP, (string)RGB, (string)BGR, (string)RGB16, (string)BGR16, (string)AYUV, (string)VUYA, (string)A444, (string)A422, (string)Y410, (string)I420, (string)YV12, (string)NV12, (string)NV21, (string)NV16, (string)NV61, (string)YUY2, (string)UYVY, (string)Y210, (string)Y41B, (string)Y42B, (string)Y444, (string)GRAY8, (string)GRAY16_LE, (string)GRAY16_BE, (string)ARGB64, (string)A420, (string)AV12, (string)NV12_16L32S, (string)NV12_4L4, (string)RBGA, (string)RGBA64_LE, (string)BGR10A2_LE, (string)RGB10A2_LE, (string)P010_10LE, (string)P012_LE, (string)P016_LE, (string)Y212_LE, (string)Y412_LE, (string)A444_16LE, (string)A422_16LE, (string)A420_16LE, (string)A444_12LE, (string)A422_12LE, (string)A420_12LE, (string)A420_10LE, (string)A422_10LE, (string)A444_10LE, (string)I420_12LE, (string)I420_10LE }
                  width: [ 1, 2147483647 ]
                 height: [ 1, 2147483647 ]
              framerate: [ 0/1, 2147483647/1 ]
      video/x-raw(meta:GstVideoGLTextureUploadMeta, meta:GstVideoOverlayComposition)
                 format: RGBA
                  width: [ 1, 2147483647 ]
                 height: [ 1, 2147483647 ]
              framerate: [ 0/1, 2147483647/1 ]
      video/x-raw(memory:DMABuf)
                 format: DMA_DRM
                  width: [ 1, 2147483647 ]
                 height: [ 1, 2147483647 ]
              framerate: [ 0/1, 2147483647/1 ]
      video/x-raw(memory:GLMemory)
                 format: { (string)RGBA, (string)BGRA, (string)RGBx, (string)BGRx, (string)ARGB, (string)ABGR, (string)xRGB, (string)xBGR, (string)GBRA, (string)GBR, (string)RGBP, (string)BGRP, (string)RGB, (string)BGR, (string)RGB16, (string)BGR16, (string)AYUV, (string)VUYA, (string)A444, (string)A422, (string)Y410, (string)I420, (string)YV12, (string)NV12, (string)NV21, (string)NV16, (string)NV61, (string)YUY2, (string)UYVY, (string)Y210, (string)Y41B, (string)Y42B, (string)Y444, (string)GRAY8, (string)GRAY16_LE, (string)GRAY16_BE, (string)ARGB64, (string)A420, (string)AV12, (string)NV12_16L32S, (string)NV12_4L4, (string)RBGA, (string)RGBA64_LE, (string)BGR10A2_LE, (string)RGB10A2_LE, (string)P010_10LE, (string)P012_LE, (string)P016_LE, (string)Y212_LE, (string)Y412_LE, (string)A444_16LE, (string)A422_16LE, (string)A420_16LE, (string)A444_12LE, (string)A422_12LE, (string)A420_12LE, (string)A420_10LE, (string)A422_10LE, (string)A444_10LE, (string)I420_12LE, (string)I420_10LE }
                  width: [ 1, 2147483647 ]
                 height: [ 1, 2147483647 ]
              framerate: [ 0/1, 2147483647/1 ]
      video/x-raw
                 format: { (string)RGBA, (string)BGRA, (string)RGBx, (string)BGRx, (string)ARGB, (string)ABGR, (string)xRGB, (string)xBGR, (string)GBRA, (string)GBR, (string)RGBP, (string)BGRP, (string)RGB, (string)BGR, (string)RGB16, (string)BGR16, (string)AYUV, (string)VUYA, (string)A444, (string)A422, (string)Y410, (string)I420, (string)YV12, (string)NV12, (string)NV21, (string)NV16, (string)NV61, (string)YUY2, (string)UYVY, (string)Y210, (string)Y41B, (string)Y42B, (string)Y444, (string)GRAY8, (string)GRAY16_LE, (string)GRAY16_BE, (string)ARGB64, (string)A420, (string)AV12, (string)NV12_16L32S, (string)NV12_4L4, (string)RBGA, (string)RGBA64_LE, (string)BGR10A2_LE, (string)RGB10A2_LE, (string)P010_10LE, (string)P012_LE, (string)P016_LE, (string)Y212_LE, (string)Y412_LE, (string)A444_16LE, (string)A422_16LE, (string)A420_16LE, (string)A444_12LE, (string)A422_12LE, (string)A420_12LE, (string)A420_10LE, (string)A422_10LE, (string)A444_10LE, (string)I420_12LE, (string)I420_10LE }
                  width: [ 1, 2147483647 ]
                 height: [ 1, 2147483647 ]
              framerate: [ 0/1, 2147483647/1 ]
      video/x-raw(meta:GstVideoGLTextureUploadMeta)
                 format: RGBA
                  width: [ 1, 2147483647 ]
                 height: [ 1, 2147483647 ]
              framerate: [ 0/1, 2147483647/1 ]
  
  SRC template: 'src'
    Availability: Always
    Capabilities:
      video/x-raw(ANY)

Element has no clocking capabilities.
Element has no URI handling capabilities.

Pads:
  SINK: 'sink'
    Pad Template: 'sink'
  SRC: 'src'
    Pad Template: 'src'

Element Properties:

  context             : Get OpenGL context
                        flags: readable
                        Object of type "GstGLContext"
  
  name                : The name of the object
                        flags: readable, writable
                        String. Default: "gluploadelement0"
  
  parent              : The parent of the object
                        flags: readable, writable
                        Object of type "GstObject"
  
  qos                 : Handle Quality-of-Service events
                        flags: readable, writable
                        Boolean. Default: true
