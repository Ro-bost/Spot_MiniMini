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

## CAN Protocol

`mini_ros2` uses SocketCAN for the real robot hardware path.

- `can_bridge` subscribes to ROS 2 joint command topics and sends CAN frames.
- `sensor_interface` receives CAN sensor frames and publishes ROS 2 sensor topics.
- All CAN frames use standard 11-bit arbitration IDs, not extended IDs.
- Multi-byte numeric fields are little-endian.
- Default CAN interface is `vcan0`; override it with the `can_interface` parameter for real hardware, for example `can0`.

### ROS 2 Topics

| Direction | Node | ROS 2 topic | Message | CAN IDs |
| --- | --- | --- | --- | --- |
| ROS 2 -> CAN | `can_bridge` | `/spot/joints` | `mini_ros2/msg/JointAngles` | `0x100`-`0x104` |
| ROS 2 -> CAN | `can_bridge` | `/spot/pulse` | `mini_ros2/msg/JointPulse` | `0x110` |
| CAN -> ROS 2 | `sensor_interface` | `/spot/imu` | `mini_ros2/msg/IMUdata` | `0x120`-`0x123` |
| CAN -> ROS 2 | `sensor_interface` | `/spot/contact` | `mini_ros2/msg/ContactData` | `0x124` |
| CAN -> ROS 2 | `sensor_interface` | `/spot/teensydebug` | `std_msgs/msg/String` | debug echo for every received frame |

### Joint Angle Command Frames

`/spot/joints` is split into four 8-byte CAN frames, one frame per leg. Joint angles are sent in degrees and scaled by `angle_scale` before packing. The default `angle_scale` is `100.0`, so `12.34 deg` becomes `1234`.

| CAN ID | Leg | Payload format | Byte layout |
| --- | --- | --- | --- |
| `0x100` | FL | `<hhhBB` | `int16 fls`, `int16 fle`, `int16 flw`, `uint8 seq`, `uint8 leg_index=0` |
| `0x101` | FR | `<hhhBB` | `int16 frs`, `int16 fre`, `int16 frw`, `uint8 seq`, `uint8 leg_index=1` |
| `0x102` | BL | `<hhhBB` | `int16 bls`, `int16 ble`, `int16 blw`, `uint8 seq`, `uint8 leg_index=2` |
| `0x103` | BR | `<hhhBB` | `int16 brs`, `int16 bre`, `int16 brw`, `uint8 seq`, `uint8 leg_index=3` |

After the four leg frames, `can_bridge` sends a metadata frame:

| CAN ID | Payload format | Byte layout |
| --- | --- | --- |
| `0x104` | `<BBBxxxxx` | `uint8 step_or_view`, `uint8 seq`, `uint8 checksum`, `5 bytes reserved=0` |

`seq` increments by one for each `/spot/joints` message and wraps at `0xFF`.
`checksum` is the low 8 bits of the sum of all four leg payloads plus `step_or_view` and `seq`.

### Servo Pulse Calibration Frame

`/spot/pulse` is used by `servo_calibration` for direct servo PWM calibration.

| CAN ID | Payload format | Byte layout |
| --- | --- | --- |
| `0x110` | `<biBBB` | `int8 servo_num`, `int32 servo_pulse`, `uint8 seq`, `uint8 checksum`, `uint8 reserved=0` |

`seq` increments by one for each `/spot/pulse` message and wraps at `0xFF`.
`checksum` is the low 8 bits of the sum of `servo_num`, `servo_pulse`, and `seq` bytes before the checksum byte is appended.

### IMU Sensor Frames

The IMU sender must publish four 8-byte frames. Each frame packs two `float32` values with payload format `<ff`.
`sensor_interface` publishes `/spot/imu` only after all four IMU frame parts have been received.

| CAN ID | Payload format | Byte layout | ROS fields |
| --- | --- | --- | --- |
| `0x120` | `<ff` | `float32 roll`, `float32 pitch` | `roll`, `pitch` |
| `0x121` | `<ff` | `float32 acc_x`, `float32 acc_y` | `acc_x`, `acc_y` |
| `0x122` | `<ff` | `float32 acc_z`, `float32 gyro_x` | `acc_z`, `gyro_x` |
| `0x123` | `<ff` | `float32 gyro_y`, `float32 gyro_z` | `gyro_y`, `gyro_z` |

### Contact Sensor Frame

Contact state is packed into bit flags in the first payload byte.

| CAN ID | Payload | Bit mapping |
| --- | --- | --- |
| `0x124` | `uint8 flags` | bit0=`fl`, bit1=`fr`, bit2=`bl`, bit3=`br` |

Payload bytes after `flags` are ignored by the current receiver.

### Running CAN Nodes

For virtual CAN testing:

```bash
sudo modprobe vcan
sudo ip link add dev vcan0 type vcan
sudo ip link set up vcan0
```

Run the sensor receiver:

```bash
ros2 run mini_ros2 sensor_interface --ros-args -p can_interface:=vcan0
```

Run the joint command bridge:

```bash
ros2 run mini_ros2 can_bridge --ros-args -p can_interface:=vcan0
```

For real hardware, bring up the CAN device first and pass `can0`:

```bash
sudo ip link set can0 up type can bitrate 1000000
ros2 run mini_ros2 sensor_interface --ros-args -p can_interface:=can0
ros2 run mini_ros2 can_bridge --ros-args -p can_interface:=can0
```

`spot_real.launch.py` currently starts `sensor_interface` but does not start `can_bridge`, so run `can_bridge` in a separate terminal when joint commands must be transmitted over CAN.

## Known Limitations

- The CAN bridge assumes a CAN firmware counterpart that follows the frame layout above.
- `spot_real.launch.py` starts `sensor_interface`, but `can_bridge` must still be launched separately.
- Python CAN support must be installed in the runtime environment (`python-can`).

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
5. Add `can_bridge` to `spot_real.launch.py` once the hardware CAN firmware is verified.
