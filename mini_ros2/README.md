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

The local development environment used during this port did not have
`/opt/ros/humble/setup.bash`, so only Python syntax checks were run there.
The package still needs to be built and tested on a machine with ROS 2 Humble installed.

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

