Factory Details:
  Rank                     none (0)
  Long-name                OpenGL downloader
  Klass                    Filter/Video
  Description              Downloads data from OpenGL
  Author                   Matthew Waters <matthew@centricular.com>
  Documentation            https://gstreamer.freedesktop.org/documentation/opengl/gldownload.html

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
                               +----GstGLDownloadElement

Pad Templates:
  SINK template: 'sink'
    Availability: Always
    Capabilities:
      video/x-raw(memory:GLMemory)
      video/x-raw
  
  SRC template: 'src'
    Availability: Always
    Capabilities:
      video/x-raw(memory:DMABuf)
      video/x-raw
      video/x-raw(memory:GLMemory)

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
                        String. Default: "gldownloadelement0"
  
  parent              : The parent of the object
                        flags: readable, writable
                        Object of type "GstObject"
  
  qos                 : Handle Quality-of-Service events
                        flags: readable, writable
                        Boolean. Default: true
