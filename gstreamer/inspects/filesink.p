Factory Details:
  Rank                     primary (256)
  Long-name                File Sink
  Klass                    Sink/File
  Description              Write stream to a file
  Author                   Thomas Vander Stichele <thomas at apestaart dot org>
  Documentation            https://gstreamer.freedesktop.org/documentation/coreelements/filesink.html

Plugin Details:
  Name                     coreelements
  Description              GStreamer core elements
  Filename                 /usr/lib/gstreamer-1.0/libgstcoreelements.so
  Version                  1.24.0
  License                  LGPL
  Source module            gstreamer
  Documentation            https://gstreamer.freedesktop.org/documentation/coreelements/
  Source release date      2024-03-04
  Binary package           GStreamer source release
  Origin URL               Unknown package origin

GObject
 +----GInitiallyUnowned
       +----GstObject
             +----GstElement
                   +----GstBaseSink
                         +----GstFileSink

Implemented Interfaces:
  GstURIHandler

Pad Templates:
  SINK template: 'sink'
    Availability: Always
    Capabilities:
      ANY

Element has no clocking capabilities.

URI handling capabilities:
  Element can act as sink.
  Supported URI protocols:
    file

Pads:
  SINK: 'sink'
    Pad Template: 'sink'

Element Properties:

  append              : Append to an already existing file
                        flags: readable, writable, deprecated
                        Boolean. Default: false
  
  async               : Go asynchronously to PAUSED
                        flags: readable, writable
                        Boolean. Default: true
  
  blocksize           : Size in bytes to pull per buffer (0 = default)
                        flags: readable, writable
                        Unsigned Integer. Range: 0 - 4294967295 Default: 4096 
  
  buffer-mode         : The buffering mode to use
                        flags: readable, writable
                        Enum "GstFileSinkBufferMode" Default: -1, "default"
                           (-1): default          - Default buffering
                           (0): full             - Fully buffered
                           (1): line             - Line buffered (deprecated, like full)
                           (2): unbuffered       - Unbuffered
  
  buffer-size         : Size of buffer in number of bytes for line or full buffer-mode
                        flags: readable, writable
                        Unsigned Integer. Range: 0 - 4294967295 Default: 65536 
  
  enable-last-sample  : Enable the last-sample property
                        flags: readable, writable
                        Boolean. Default: true
  
  file-mode           : Specify file mode used to open file
                        flags: readable, writable
                        Enum "GstFileSinkFileMode" Default: 1, "truncate"
                           (1): truncate         - Truncate file (mode wb)
                           (2): output           - Append file (mode ab)
                           (3): overwrite        - Overwrite file without truncating (mode rb+)
  
  last-sample         : The last sample received in the sink
                        flags: readable
                        Boxed pointer of type "GstSample"
  
  location            : Location of the file to write
                        flags: readable, writable
                        String. Default: null
  
  max-bitrate         : The maximum bits per second to render (0 = disabled)
                        flags: readable, writable
                        Unsigned Integer64. Range: 0 - 18446744073709551615 Default: 0 
  
  max-lateness        : Maximum number of nanoseconds that a buffer can be late before it is dropped (-1 unlimited)
                        flags: readable, writable
                        Integer64. Range: -1 - 9223372036854775807 Default: -1 
  
  max-transient-error-timeout: Retry up to this many ms on transient errors (currently EACCES)
                        flags: readable, writable
                        Integer. Range: 0 - 2147483647 Default: 0 
  
  name                : The name of the object
                        flags: readable, writable
                        String. Default: "filesink0"
  
  o-sync              : Open the file with O_SYNC for enabling synchronous IO
                        flags: readable, writable
                        Boolean. Default: false
  
  parent              : The parent of the object
                        flags: readable, writable
                        Object of type "GstObject"
  
  processing-deadline : Maximum processing time for a buffer in nanoseconds
                        flags: readable, writable
                        Unsigned Integer64. Range: 0 - 18446744073709551615 Default: 20000000 
  
  qos                 : Generate Quality-of-Service events upstream
                        flags: readable, writable
                        Boolean. Default: false
  
  render-delay        : Additional render delay of the sink in nanoseconds
                        flags: readable, writable
                        Unsigned Integer64. Range: 0 - 18446744073709551615 Default: 0 
  
  stats               : Sink Statistics
                        flags: readable
                        Boxed pointer of type "GstStructure"
                                                        average-rate: 0
                                                             dropped: 0
                                                            rendered: 0

  
  sync                : Sync on the clock
                        flags: readable, writable
                        Boolean. Default: false
  
  throttle-time       : The time to keep between rendered buffers (0 = disabled)
                        flags: readable, writable
                        Unsigned Integer64. Range: 0 - 18446744073709551615 Default: 0 
  
  ts-offset           : Timestamp offset in nanoseconds
                        flags: readable, writable
                        Integer64. Range: -9223372036854775808 - 9223372036854775807 Default: 0