from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node
from launch_ros.parameter_descriptions import ParameterValue
from ament_index_python.packages import get_package_share_directory

from pathlib import Path


def generate_launch_description():
    share_dir = Path(get_package_share_directory("mini_ros2"))
    agent_num = LaunchConfiguration("agent_num")

    return LaunchDescription([
        DeclareLaunchArgument("agent_num", default_value="0"),
        Node(
            package="mini_ros2",
            executable="spot_sm",
            name="spot_sm",
            output="screen",
            parameters=[{"frequency": 200.0}],
        ),
        Node(
            package="joy",
            executable="joy_node",
            name="spot_joy",
            respawn=True,
            parameters=[{"dev": "/dev/input/js0", "deadzone": 0.005}],
        ),
        Node(
            package="mini_ros2",
            executable="teleop_node",
            name="spot_teleop",
            output="screen",
            parameters=[{
                "frequency": 200.0,
                "axis_linear_x": 4,
                "axis_linear_y": 3,
                "axis_linear_z": 1,
                "axis_angular": 0,
                "scale_linear": 1.0,
                "scale_angular": 1.0,
                "button_switch": 0,
                "button_estop": 1,
            }],
        ),
        Node(
            package="mini_ros2",
            executable="spot_real_interface",
            name="spot_real",
            output="screen",
            parameters=[
                {"agent_num": ParameterValue(agent_num, value_type=int)},
                str(share_dir / "config" / "spot_real_params.yaml"),
            ],
        ),
        Node(
            package="mini_ros2",
            executable="sensor_interface",
            name="sensor_interface",
            output="screen",
        ),
    ])
