FROM ros:lyrical-ros-base
RUN apt-get update && apt-get install -y --no-install-recommends \
    ros-lyrical-ros-gz ros-lyrical-teleop-twist-keyboard \
    librsvg2-bin python3-pil gcc libgl1-mesa-dri && rm -rf /var/lib/apt/lists/*
WORKDIR /sim
