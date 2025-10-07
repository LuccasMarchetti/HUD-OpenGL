Factory Details:
  Rank                     none (0)
  Long-name                OpenGL fragment shader filter
  Klass                    Filter/Effect
  Description              Perform operations with a GLSL shader
  Author                   <matthew@centricular.com>
  Documentation            https://gstreamer.freedesktop.org/documentation/opengl/glshader.html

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
                               +----GstGLFilter
                                     +----GstGLFilterShader

Pad Templates:
  SINK template: 'sink'
    Availability: Always
    Capabilities:
      video/x-raw(ANY)
                 format: RGBA
                  width: [ 1, 2147483647 ]
                 height: [ 1, 2147483647 ]
              framerate: [ 0/1, 2147483647/1 ]
         texture-target: 2D
      video/x-raw(memory:GLMemory)
                 format: RGBA
                  width: [ 1, 2147483647 ]
                 height: [ 1, 2147483647 ]
              framerate: [ 0/1, 2147483647/1 ]
         texture-target: 2D
  
  SRC template: 'src'
    Availability: Always
    Capabilities:
      video/x-raw(memory:GLMemory)
                 format: RGBA
                  width: [ 1, 2147483647 ]
                 height: [ 1, 2147483647 ]
              framerate: [ 0/1, 2147483647/1 ]
         texture-target: 2D
      video/x-raw(ANY)
                 format: RGBA
                  width: [ 1, 2147483647 ]
                 height: [ 1, 2147483647 ]
              framerate: [ 0/1, 2147483647/1 ]
         texture-target: 2D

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
  
  fragment            : GLSL fragment source
                        flags: readable, writable
                        String. Default: null
  
  name                : The name of the object
                        flags: readable, writable
                        String. Default: "glfiltershader0"
  
  parent              : The parent of the object
                        flags: readable, writable
                        Object of type "GstObject"
  
  qos                 : Handle Quality-of-Service events
                        flags: readable, writable
                        Boolean. Default: true
  
  shader              : GstGLShader to use
                        flags: readable, writable
                        Object of type "GstGLShader"
  
  uniforms            : GLSL Uniforms
                        flags: readable, writable
                        Boxed pointer of type "GstStructure"
  
  update-shader       : Emit the 'create-shader' signal for the next frame
                        flags: writable
                        Boolean. Default: false Write only
  
  vertex              : GLSL vertex source
                        flags: readable, writable
                        String. Default: null
  

Element Signals:

  "create-shader" :  GstGLShader * user_function (GstElement * object,
                                                  gpointer user_data);
