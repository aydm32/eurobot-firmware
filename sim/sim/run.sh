#!/bin/sh
# ./run.sh build | ./run.sh [launch args] | ./run.sh shell
cd "$(dirname "$0")"
[ "$1" = build ] && exec docker build -t eurobot-sim .
[ "$1" = shell ] && exec docker exec -it eurobot-sim bash -c 'source /opt/ros/lyrical/setup.bash; exec bash'
xhost +local: >/dev/null
DRI=""
[ -d /dev/dri ] && DRI="--device /dev/dri"
exec docker run --rm -it --name eurobot-sim --net=host --ipc=host $DRI \
  -e DISPLAY="$DISPLAY" -e QT_QPA_PLATFORM=xcb \
  -e LIBGL_ALWAYS_SOFTWARE="${SOFT:-0}" \
  -v /tmp/.X11-unix:/tmp/.X11-unix -v "$PWD":/sim eurobot-sim \
  bash -c 'source /opt/ros/lyrical/setup.bash; ros2 launch /sim/sim.launch.py "$@"' _ "$@"
