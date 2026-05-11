# Build from the Spot_MiniMini repository root:
#   docker build -f mini_ros/Dockerfile -t mini_ros:noetic .
#
# mini_ros is a ROS 1 catkin package. Its Python runtime imports sibling
# directories from this repository, so the repository root must be used as the
# Docker build context.

FROM osrf/ros:noetic-desktop-full

ENV DEBIAN_FRONTEND=noninteractive
ENV ROS_DISTRO=noetic
ENV SPOT_REPO=/workspace/Spot_MiniMini
ENV ROS_WS=/workspace/catkin_ws
ENV PYTHONPATH=/workspace/Spot_MiniMini:/workspace/Spot_MiniMini/spot_bullet/src

SHELL ["/bin/bash", "-c"]

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    cmake \
    git \
    libeigen3-dev \
    python3-catkin-tools \
    python3-pip \
    python3-rosdep \
    python-is-python3 \
    ros-noetic-gazebo-ros-pkgs \
    ros-noetic-hector-gazebo-plugins \
    ros-noetic-hector-sensors-description \
    ros-noetic-joint-state-publisher-gui \
    ros-noetic-joy \
    ros-noetic-robot-state-publisher \
    ros-noetic-rviz \
    ros-noetic-xacro \
    && rm -rf /var/lib/apt/lists/*

RUN python3 -m pip install --no-cache-dir --upgrade pip setuptools wheel \
    && python3 -m pip install --no-cache-dir \
    "numpy<2" \
    scipy \
    gym==0.26.2 \
    pybullet \
    pyserial \
    adafruit-blinka \
    adafruit-circuitpython-lsm9ds1 \
    adafruit-circuitpython-mcp3xxx \
    adafruit-circuitpython-servokit

WORKDIR ${SPOT_REPO}

COPY mini_ros ${ROS_WS}/src/mini_ros
COPY mini_ros ${SPOT_REPO}/mini_ros
COPY spotmicro ${SPOT_REPO}/spotmicro
COPY spot_bullet ${SPOT_REPO}/spot_bullet
COPY spot_real ${SPOT_REPO}/spot_real

RUN source /opt/ros/${ROS_DISTRO}/setup.bash \
    && cd ${ROS_WS} \
    && rosdep update \
    && rosdep install --from-paths src --ignore-src -r -y \
    && catkin_make

RUN printf '%s\n' \
    '#!/usr/bin/env bash' \
    'set -e' \
    'source /opt/ros/noetic/setup.bash' \
    'source /workspace/catkin_ws/devel/setup.bash' \
    'exec "$@"' \
    > /ros_entrypoint.sh \
    && chmod +x /ros_entrypoint.sh

WORKDIR ${ROS_WS}

ENTRYPOINT ["/ros_entrypoint.sh"]
CMD ["bash"]
