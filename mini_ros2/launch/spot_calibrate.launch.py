from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    return LaunchDescription([
        Node(
            package="mini_ros2",
            executable="servo_calibration",
            name="servo_calibration",
            output="screen",
        ),
        Node(
            package="mini_ros2",
            executable="sensor_interface",
            name="sensor_interface",
            output="screen",
        ),
    ])
