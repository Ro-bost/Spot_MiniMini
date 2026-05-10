from pathlib import Path

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import IncludeLaunchDescription
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import Command
from launch_ros.actions import Node


def generate_launch_description():
    share_dir = Path(get_package_share_directory("mini_ros2"))
    gazebo_share = Path(get_package_share_directory("gazebo_ros"))
    xacro_file = share_dir / "urdf" / "spot.urdf.xacro"
    robot_description = {"robot_description": Command(["xacro ", str(xacro_file)])}

    return LaunchDescription([
        IncludeLaunchDescription(
            PythonLaunchDescriptionSource(str(gazebo_share / "launch" / "gazebo.launch.py"))
        ),
        Node(
            package="robot_state_publisher",
            executable="robot_state_publisher",
            parameters=[robot_description],
            output="screen",
        ),
        Node(
            package="gazebo_ros",
            executable="spawn_entity.py",
            arguments=[
                "-topic", "robot_description",
                "-entity", "spot",
                "-x", "0.0",
                "-y", "0.0",
                "-z", "0.26",
            ],
            output="screen",
        ),
    ])
