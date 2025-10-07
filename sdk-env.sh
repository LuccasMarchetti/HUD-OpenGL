#!/bin/bash
unset LD_LIBRARY_PATH
source /opt/tdx-xwayland/7.3.0/environment-setup-armv8a-tdx-linux
exec "$@"
