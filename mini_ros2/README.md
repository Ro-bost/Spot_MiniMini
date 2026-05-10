# mini_ros2 ROS 2 Humble Port

This package is a ROS 2 Humble port of the original ROS 1 `mini_ros` package.
The original `mini_ros` package is kept unchanged for reference.

## Current State

`mini_ros2` contains:

- ROS 2 package metadata using `ament_cmake`
- ROS 2 custom messages and service generation
- C++ ports of:
  - `spot_sm`
  - `teleop_node`
- Python `rclpy` ports of:
  - `spot_pybullet_interface`
  - `spot_real_interface`
  - `servo_calibration`
  - `sensor_interface`
- ROS 2 Python launch files for movement, real robot, calibration, RViz, and Gazebo
- Copied config, URDF, RViz, STL, media, and policy resources from `mini_ros`

## Important Interface Changes

ROS 2 interface field names must be lowercase/underscore style, so several fields were renamed:

- `ContactData.FL` -> `ContactData.fl`
- `ContactData.FR` -> `ContactData.fr`
- `ContactData.BL` -> `ContactData.bl`
- `ContactData.BR` -> `ContactData.br`
- `CalibServo.Response` -> `CalibServo.response`

Code inside `mini_ros2` has been updated to use these names.

## Main Files

- `CMakeLists.txt`: ROS 2 build rules and interface generation
- `package.xml`: ROS 2 dependencies
- `msg/`: custom ROS 2 messages
- `srv/`: custom ROS 2 service
- `src/spot_sm.cpp`: ROS 2 state machine node
- `src/teleop_node.cpp`: ROS 2 joystick teleop node
- `src/mini_ros2/`: shared C++ control helpers
- `scripts/`: Python ROS 2 nodes
- `launch/*.launch.py`: ROS 2 launch files
- `config/spot_real_params.yaml`: ROS 2 parameter file for `spot_real_interface`

## Build

Run from the workspace root:

```bash
source /opt/ros/humble/setup.bash
colcon build --packages-select mini_ros2 --symlink-install
source install/setup.bash
```

The package has also been built and smoke-tested in the Docker image described
below.

## Docker

Build the Docker image from the `Spot_MiniMini` repository root, not from the
`mini_ros2` directory. The Python nodes import sibling directories such as
`spotmicro`, `spot_bullet`, and `spot_real`, so the repository root must be the
Docker build context.

```bash
cd /home/dy/spot_mini_mini_ws/Spot_MiniMini
docker build -f mini_ros2/Dockerfile -t mini_ros2:humble .
```

Allow Docker containers to open GUI windows on the host X server:

```bash
xhost +local:docker
```

Run the PyBullet movement launch:

```bash
docker run --rm -it --net=host \
  --name mini_ros2_run \
  -e DISPLAY=$DISPLAY \
  -v /tmp/.X11-unix:/tmp/.X11-unix \
  mini_ros2:humble \
  ros2 launch mini_ros2 spot_move.launch.py

docker run -it \
  --gpus all \
  --env DISPLAY=$DISPLAY \
  --env QT_X11_NO_MITSHM=1 \
  --env NVIDIA_DRIVER_CAPABILITIES=all \
  --volume /tmp/.X11-unix:/tmp/.X11-unix:rw \
  --privileged \
  mini_ros2:humble
```

In another terminal, inspect ROS 2 topics from the running container:

```bash
docker exec -it mini_ros2_run bash -lc \
  "source /opt/ros/humble/setup.bash && source /workspace/ros2_ws/install/setup.bash && ros2 topic list"
```

Echo a topic:

```bash
docker exec -it mini_ros2_run bash -lc \
  "source /opt/ros/humble/setup.bash && source /workspace/ros2_ws/install/setup.bash && ros2 topic echo /mini_cmd"
```

Run the RViz model view:

```bash
docker run --rm -it --net=host \
  -e DISPLAY=$DISPLAY \
  -v /tmp/.X11-unix:/tmp/.X11-unix \
  mini_ros2:humble \
  ros2 launch mini_ros2 view_spot.launch.py
```

Revoke the temporary X server permission after testing:

```bash
xhost -local:docker
```

If a joystick is not connected or not mounted into the container, `/joy` may
warn about `/dev/input/js0`. That does not prevent the rest of the launch from
starting.

## Run

Movement with PyBullet interface:

```bash
ros2 launch mini_ros2 spot_move.launch.py
```

Real robot interface:

```bash
ros2 launch mini_ros2 spot_real.launch.py
```

Servo calibration:

```bash
ros2 launch mini_ros2 spot_calibrate.launch.py
```

RViz model view:

```bash
ros2 launch mini_ros2 view_spot.launch.py
```

Gazebo model spawn:

```bash
ros2 launch mini_ros2 spot_gazebo.launch.py
```

## Known Limitations

The Teensy firmware under `spot_real/Control/Teensy/SpotMiniMini` is still ROS 1
`rosserial` based. ROS 2 Humble cannot use that path directly.

To fully drive the real robot from ROS 2, one of these must be done:

- Port the Teensy firmware to micro-ROS.
- Write a ROS 2 serial bridge node that sends a simple serial protocol to Teensy.
- Temporarily keep the ROS 1 `rosserial` node and connect ROS 1 and ROS 2 with `ros1_bridge`.

The current `sensor_interface` uses the existing Python serial helper for sensor reads, but
actuator command delivery still depends on the old Teensy `rosserial` firmware behavior.

## Notes For Future Work

Recommended next steps:

1. Build `mini_ros2` on a ROS 2 Humble machine.
2. Fix any compile errors from generated message/service types.
3. Run `ros2 topic list` and verify:
   - `/joy`
   - `/teleop`
   - `/estop`
   - `/joybuttons`
   - `/mini_cmd`
   - `/spot/joints`
4. Test `spot_move.launch.py` without hardware first.
5. Decide the real robot hardware communication strategy:
   - micro-ROS
   - custom serial bridge
   - temporary `ros1_bridge`
