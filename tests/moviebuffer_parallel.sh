#!/bin/sh
# Legacy+: the read-ahead proxy of LG with several connections to the source
# (Settings, "Connections"). Same fixture as moviebuffer.sh.
set -eu
exec sh "$(dirname "$0")/moviebuffer.sh" parallel
