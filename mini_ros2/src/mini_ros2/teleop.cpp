#include "mini_ros2/teleop.hpp"

namespace tele
{

Teleop::Teleop(
  const int & linear_x, const int & linear_y, const int & linear_z,
  const int & angular, const double & l_scale, const double & a_scale,
  const int & lb, const int & rb, const double & b_scale, const int & lt,
  const int & rt, const int & ud, const int & lr,
  const int & sw, const int & es)
{
  linear_x_ = linear_x;
  linear_y_ = linear_y;
  linear_z_ = linear_z;
  angular_ = angular;
  l_scale_ = l_scale;
  a_scale_ = a_scale;
  rb_ = rb;
  lb_ = lb;
  b_scale_ = b_scale;
  rt_ = rt;
  lt_ = lt;
  ud_ = ud;
  lr_ = lr;
  sw_ = sw;
  es_ = es;
}

void Teleop::joyCallback(const sensor_msgs::msg::Joy::SharedPtr joy)
{
  twist.linear.x = l_scale_ * joy->axes.at(linear_x_);
  twist.linear.y = l_scale_ * joy->axes.at(linear_y_);
  twist.linear.z = -l_scale_ * joy->axes.at(linear_z_);
  twist.angular.z = a_scale_ * joy->axes.at(angular_);
  twist.angular.x = b_scale_ * joy->axes.at(rb_);
  twist.angular.y = b_scale_ * joy->axes.at(lb_);

  switch_trigger = joy->buttons.at(sw_) != 0;
  estop = joy->buttons.at(es_) != 0;
  updown = static_cast<int>(joy->axes.at(ud_));
  leftright = -static_cast<int>(joy->axes.at(lr_));
  left_bump = joy->buttons.at(lt_) != 0;
  right_bump = joy->buttons.at(rt_) != 0;
}

geometry_msgs::msg::Twist Teleop::return_twist()
{
  return twist;
}

bool Teleop::return_trigger()
{
  return switch_trigger;
}

bool Teleop::return_estop()
{
  return estop;
}

mini_ros2::msg::JoyButtons Teleop::return_buttons()
{
  mini_ros2::msg::JoyButtons jb;
  jb.updown = updown;
  jb.leftright = leftright;
  jb.left_bump = left_bump;
  jb.right_bump = right_bump;
  return jb;
}

}  // namespace tele
