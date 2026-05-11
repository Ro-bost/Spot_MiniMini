# Build from the Spot_MiniMini repository root:
#   docker build -f mini_ros2/Dockerfile -t mini_ros2:humble .
#
# This package imports sibling directories and URDF mesh resources at runtime:
# mini_ros, spotmicro, spot_bullet, and spot_real. Using the repository root as
# the build context keeps those modules and assets available inside the image.

FROM osrf/ros:humble-desktop

ENV DEBIAN_FRONTEND=noninteractive
ENV ROS_DISTRO=humble
ENV SPOT_REPO=/workspace/Spot_MiniMini
ENV ROS_WS=/workspace/ros2_ws
ENV PYTHONPATH=/workspace/Spot_MiniMini:/workspace/Spot_MiniMini/spot_bullet/src

SHELL ["/bin/bash", "-c"]

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    cmake \
    git \
    libeigen3-dev \
    python3-colcon-common-extensions \
    python3-pip \
    python3-rosdep \
    ros-humble-gazebo-ros-pkgs \
    ros-humble-joint-state-publisher-gui \
    ros-humble-joy \
    ros-humble-robot-state-publisher \
    ros-humble-rviz2 \
    ros-humble-xacro \
    && rm -rf /var/lib/apt/lists/*

RUN python3 -m pip install --no-cache-dir --upgrade pip setuptools wheel \
    && python3 -m pip install --no-cache-dir \
    "numpy<2" \
    scipy \
    gym==0.26.2 \
    python-can \
    pybullet \
    pyserial \
    adafruit-blinka \
    adafruit-circuitpython-lsm9ds1 \
    adafruit-circuitpython-mcp3xxx \
    adafruit-circuitpython-servokit

WORKDIR ${SPOT_REPO}

COPY mini_ros2 ${ROS_WS}/src/mini_ros2
COPY mini_ros ${SPOT_REPO}/mini_ros
COPY spotmicro ${SPOT_REPO}/spotmicro
COPY spot_bullet ${SPOT_REPO}/spot_bullet
COPY spot_real ${SPOT_REPO}/spot_real

RUN source /opt/ros/${ROS_DISTRO}/setup.bash \
    && cd ${ROS_WS} \
    && rosdep update \
    && rosdep install --from-paths src --ignore-src -r -y \
    && colcon build --symlink-install --packages-select mini_ros2

RUN printf '%s\n' \
    '#!/usr/bin/env bash' \
    'set -e' \
    'source /opt/ros/humble/setup.bash' \
    'source /workspace/ros2_ws/install/setup.bash' \
    'exec "$@"' \
    > /ros_entrypoint.sh \
    && chmod +x /ros_entrypoint.sh

WORKDIR ${ROS_WS}

ENTRYPOINT ["/ros_entrypoint.sh"]
CMD ["bash"]
