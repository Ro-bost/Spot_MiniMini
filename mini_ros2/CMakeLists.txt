cmake_minimum_required(VERSION 3.8)
project(mini_ros2)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic -Wno-psabi)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(std_msgs REQUIRED)
find_package(std_srvs REQUIRED)
find_package(visualization_msgs REQUIRED)
find_package(rosidl_cmake REQUIRED)
find_package(rosidl_default_generators REQUIRED)
find_package(Eigen3 3.3 REQUIRED NO_MODULE)

set(msg_files
  msg/MiniCmd.msg
  msg/JoyButtons.msg
  msg/IMUdata.msg
  msg/ContactData.msg
  msg/AgentData.msg
  msg/JointAngles.msg
  msg/JointPulse.msg
)

set(srv_files
  srv/CalibServo.srv
)

rosidl_generate_interfaces(${PROJECT_NAME}
  ${msg_files}
  ${srv_files}
)

rosidl_get_typesupport_target(cpp_typesupport_target
  ${PROJECT_NAME} rosidl_typesupport_cpp)

add_library(${PROJECT_NAME}_core
  src/mini_ros2/spot.cpp
  src/mini_ros2/teleop.cpp
)
target_include_directories(${PROJECT_NAME}_core PUBLIC
  "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
  "$<INSTALL_INTERFACE:include>"
  ${EIGEN3_INCLUDE_DIRS}
)
ament_target_dependencies(${PROJECT_NAME}_core
  rclcpp
  geometry_msgs
  sensor_msgs
  std_msgs
)
target_link_libraries(${PROJECT_NAME}_core "${cpp_typesupport_target}")

add_executable(spot_sm src/spot_sm.cpp)
target_link_libraries(spot_sm ${PROJECT_NAME}_core "${cpp_typesupport_target}")
ament_target_dependencies(spot_sm rclcpp geometry_msgs std_msgs std_srvs)

add_executable(teleop_node src/teleop_node.cpp)
target_link_libraries(teleop_node ${PROJECT_NAME}_core "${cpp_typesupport_target}")
ament_target_dependencies(teleop_node rclcpp geometry_msgs sensor_msgs std_msgs std_srvs)

install(TARGETS ${PROJECT_NAME}_core spot_sm teleop_node
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION lib/${PROJECT_NAME}
)

install(DIRECTORY include/
  DESTINATION include
)

install(PROGRAMS
  scripts/spot_pybullet_interface
  scripts/spot_real_interface
  scripts/servo_calibration
  scripts/sensor_interface
  scripts/can_bridge
  DESTINATION lib/${PROJECT_NAME}
)

install(DIRECTORY
  config
  launch
  media
  policies
  rviz
  stl
  urdf
  DESTINATION share/${PROJECT_NAME}
)

ament_export_include_directories(include)
ament_export_libraries(${PROJECT_NAME}_core)
ament_export_dependencies(
  rclcpp
  geometry_msgs
  sensor_msgs
  std_msgs
  std_srvs
  visualization_msgs
  rosidl_default_runtime
)
ament_package()
