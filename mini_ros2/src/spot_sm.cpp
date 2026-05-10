#include <chrono>
#include <memory>
#include <string>

#include "geometry_msgs/msg/twist.hpp"
#include "mini_ros2/msg/mini_cmd.hpp"
#include "mini_ros2/spot.hpp"
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/bool.hpp"
#include "std_srvs/srv/empty.hpp"

using namespace std::chrono_literals;

class SpotStateMachine : public rclcpp::Node
{
public:
  SpotStateMachine()
  : Node("spot_sm")
  {
    frequency_ = this->declare_parameter<double>("frequency", 200.0);
    timeout_ = this->declare_parameter<double>("timeout", 1.0);

    teleop_sub_ = this->create_subscription<geometry_msgs::msg::Twist>(
      "teleop", 1,
      std::bind(&SpotStateMachine::teleop_callback, this, std::placeholders::_1));
    estop_sub_ = this->create_subscription<std_msgs::msg::Bool>(
      "estop", 1,
      std::bind(&SpotStateMachine::estop_callback, this, std::placeholders::_1));
    mini_pub_ = this->create_publisher<mini_ros2::msg::MiniCmd>("mini_cmd", 1);
    switch_movement_server_ = this->create_service<std_srvs::srv::Empty>(
      "switch_movement",
      std::bind(
        &SpotStateMachine::switch_movement_callback, this,
        std::placeholders::_1, std::placeholders::_2));

    mini_cmd_.motion = "Stop";
    mini_cmd_.movement = "Stepping";
    last_time_ = this->now();
    timer_ = this->create_wall_timer(
      std::chrono::duration<double>(1.0 / frequency_),
      std::bind(&SpotStateMachine::timer_callback, this));
  }

private:
  void teleop_callback(const geometry_msgs::msg::Twist::SharedPtr tw)
  {
    spot_mini_.update_command(
      tw->linear.x, tw->linear.y, tw->linear.z,
      tw->angular.z, tw->angular.x, tw->angular.y);
    last_time_ = this->now();
  }

  void estop_callback(const std_msgs::msg::Bool::SharedPtr estop)
  {
    if (estop->data) {
      spot_mini_.update_command(0.0, 0.0, 0.0, 0.0, 0.0, 0.0);
      motion_flag_ = true;
      estop_active_ = !estop_active_;
      if (estop_active_) {
        RCLCPP_ERROR(this->get_logger(), "ENGAGING MANUAL E-STOP!");
      } else {
        RCLCPP_WARN(this->get_logger(), "DIS-ENGAGING MANUAL E-STOP!");
      }
    }
    last_time_ = this->now();
  }

  void switch_movement_callback(
    const std::shared_ptr<std_srvs::srv::Empty::Request>,
    std::shared_ptr<std_srvs::srv::Empty::Response>)
  {
    spot_mini_.switch_movement();
    motion_flag_ = true;
  }

  void timer_callback()
  {
    const auto current_time = this->now();
    const double age = (current_time - last_time_).seconds();
    const auto cmd = spot_mini_.return_command();

    if (!motion_flag_ && age <= timeout_ && !estop_active_) {
      mini_cmd_.x_velocity = cmd.x_velocity;
      mini_cmd_.y_velocity = cmd.y_velocity;
      mini_cmd_.rate = cmd.rate;
      mini_cmd_.roll = cmd.roll;
      mini_cmd_.pitch = cmd.pitch;
      mini_cmd_.yaw = cmd.yaw;
      mini_cmd_.z = cmd.z;
      mini_cmd_.faster = cmd.faster;
      mini_cmd_.slower = cmd.slower;
      mini_cmd_.motion = (cmd.motion == spot::Go) ? "Go" : "Stop";
      mini_cmd_.movement = (cmd.movement == spot::Stepping) ? "Stepping" : "Viewing";
    } else {
      mini_cmd_.x_velocity = 0.0;
      mini_cmd_.y_velocity = 0.0;
      mini_cmd_.rate = 0.0;
      mini_cmd_.roll = 0.0;
      mini_cmd_.pitch = 0.0;
      mini_cmd_.yaw = 0.0;
      mini_cmd_.z = 0.0;
      mini_cmd_.faster = 0.0;
      mini_cmd_.slower = 0.0;
      mini_cmd_.motion = "Stop";
    }

    if (age > timeout_) {
      RCLCPP_ERROR_THROTTLE(
        this->get_logger(), *this->get_clock(), 1000,
        "TIMEOUT...ENGAGING E-STOP!");
    }

    mini_pub_->publish(mini_cmd_);
    motion_flag_ = false;
  }

  spot::Spot spot_mini_;
  bool motion_flag_ = false;
  bool estop_active_ = false;
  double frequency_ = 200.0;
  double timeout_ = 1.0;
  rclcpp::Time last_time_;
  mini_ros2::msg::MiniCmd mini_cmd_;
  rclcpp::Subscription<geometry_msgs::msg::Twist>::SharedPtr teleop_sub_;
  rclcpp::Subscription<std_msgs::msg::Bool>::SharedPtr estop_sub_;
  rclcpp::Publisher<mini_ros2::msg::MiniCmd>::SharedPtr mini_pub_;
  rclcpp::Service<std_srvs::srv::Empty>::SharedPtr switch_movement_server_;
  rclcpp::TimerBase::SharedPtr timer_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<SpotStateMachine>());
  rclcpp::shutdown();
  return 0;
}
