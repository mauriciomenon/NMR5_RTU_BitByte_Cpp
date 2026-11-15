#!/bin/sh
# Launcher of the self-contained Debian bundle (installed as <bundle>/nmr5-rtu-bitbyte-cpp): starts bin/nmr5-rtu-bitbyte-cpp
# with the Qt libraries shipped in lib/. Plugins and QML modules are found through bin/qt.conf.
set -eu
here="$(dirname "$(readlink -f "$0")")"
# A Qt path variable from the user's session would point the bundled Qt at another Qt's files.
unset QT_PLUGIN_PATH QML_IMPORT_PATH QML2_IMPORT_PATH
LD_LIBRARY_PATH="$here/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export LD_LIBRARY_PATH
exec "$here/bin/nmr5-rtu-bitbyte-cpp" "$@"
