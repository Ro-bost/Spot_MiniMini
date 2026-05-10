#ifndef MINI_ROS2_TELEOP_HPP_
#define MINI_ROS2_TELEOP_HPP_

#include "geometry_msgs/msg/twist.hpp"
#include "mini_ros2/msg/joy_buttons.hpp"
#include "sensor_msgs/msg/joy.hpp"

namespace tele
{

class Teleop
{
public:
  Teleop(
    const int & linear_x, const int & linear_y, const int & linear_z,
    const int & angular, const double & l_scale, const double & a_scale,
    const int & lb, const int & rb, const double & b_scale, const int & lt,
    const int & rt, const int & ud, const int & lr,
    const int & sw, const int & es);

  void joyCallback(const sensor_msgs::msg::Joy::SharedPtr joy);
  geometry_msgs::msg::Twist return_twist();
  bool return_trigger();
  bool return_estop();
  mini_ros2::msg::JoyButtons return_buttons();

private:
  int linear_x_ = 0;
  int linear_y_ = 0;
  int linear_z_ = 0;
  int angular_ = 0;
  int rb_ = 0;
  int lb_ = 0;
  int sw_ = 0;
  int es_ = 0;
  int rt_ = 0;
  int lt_ = 0;
  int ud_ = 0;
  int lr_ = 0;
  double l_scale_ = 1.0;
  double a_scale_ = 1.0;
  double b_scale_ = 1.0;
  geometry_msgs::msg::Twist twist;
  bool switch_trigger = false;
  bool estop = false;
  int updown = 0;
  int leftright = 0;
  bool left_bump = false;
  bool right_bump = false;
};

}  // namespace tele

#endif  // MINI_ROS2_TELEOP_HPP_
