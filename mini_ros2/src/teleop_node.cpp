#include <chrono>
#include <memory>

#include "geometry_msgs/msg/twist.hpp"
#include "mini_ros2/msg/joy_buttons.hpp"
#include "mini_ros2/teleop.hpp"
#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/joy.hpp"
#include "std_msgs/msg/bool.hpp"
#include "std_srvs/srv/empty.hpp"

class TeleopNode : public rclcpp::Node
{
public:
  TeleopNode()
  : Node("teleop_node")
  {
    frequency_ = this->declare_parameter<double>("frequency", 200.0);
    debounce_thresh_ = this->declare_parameter<double>("debounce_thresh", 0.15);

    const int linear_x = this->declare_parameter<int>("axis_linear_x", 4);
    const int linear_y = this->declare_parameter<int>("axis_linear_y", 3);
    const int linear_z = this->declare_parameter<int>("axis_linear_z", 1);
    const int angular = this->declare_parameter<int>("axis_angular", 0);
    const int sw = this->declare_parameter<int>("button_switch", 0);
    const int es = this->declare_parameter<int>("button_estop", 1);
    const int rb = this->declare_parameter<int>("rb", 5);
    const int lb = this->declare_parameter<int>("lb", 2);
    const int rt = this->declare_parameter<int>("rt", 5);
    const int lt = this->declare_parameter<int>("lt", 4);
    const int ud = this->declare_parameter<int>("updown", 7);
    const int lr = this->declare_parameter<int>("leftright", 6);
    const double l_scale = this->declare_parameter<double>("scale_linear", 1.0);
    const double a_scale = this->declare_parameter<double>("scale_angular", 1.0);
    const double b_scale = this->declare_parameter<double>("scale_bumper", 1.0);

    teleop_ = std::make_unique<tele::Teleop>(
      linear_x, linear_y, linear_z, angular,
      l_scale, a_scale, lb, rb, b_scale, lt, rt, ud, lr, sw, es);

    switch_movement_client_ = this->create_client<std_srvs::srv::Empty>("switch_movement");
    estop_pub_ = this->create_publisher<std_msgs::msg::Bool>("estop", 1);
    vel_pub_ = this->create_publisher<geometry_msgs::msg::Twist>("teleop", 1);
    jb_pub_ = this->create_publisher<mini_ros2::msg::JoyButtons>("joybuttons", 1);
    joy_sub_ = this->create_subscription<sensor_msgs::msg::Joy>(
      "joy", 1,
      std::bind(&tele::Teleop::joyCallback, teleop_.get(), std::placeholders::_1));

    last_time_ = this->now();
    timer_ = this->create_wall_timer(
      std::chrono::duration<double>(1.0 / frequency_),
      std::bind(&TeleopNode::timer_callback, this));
  }

private:
  void timer_callback()
  {
    auto current_time = this->now();
    auto estop = std_msgs::msg::Bool();
    estop.data = teleop_->return_estop();

    if (estop.data && (current_time - last_time_).seconds() >= debounce_thresh_) {
      RCLCPP_INFO(this->get_logger(), "SENDING E-STOP COMMAND!");
      last_time_ = current_time;
    } else if (!teleop_->return_trigger()) {
      vel_pub_->publish(teleop_->return_twist());
      estop.data = false;
    } else if ((current_time - last_time_).seconds() >= debounce_thresh_) {
      if (switch_movement_client_->service_is_ready()) {
        switch_movement_client_->async_send_request(
          std::make_shared<std_srvs::srv::Empty::Request>());
      } else {
        RCLCPP_WARN_THROTTLE(
          this->get_logger(), *this->get_clock(), 1000,
          "switch_movement service is not available");
      }
      estop.data = false;
      last_time_ = current_time;
    }

    jb_pub_->publish(teleop_->return_buttons());
    estop_pub_->publish(estop);
  }

  double frequency_ = 200.0;
  double debounce_thresh_ = 0.15;
  rclcpp::Time last_time_;
  std::unique_ptr<tele::Teleop> teleop_;
  rclcpp::Client<std_srvs::srv::Empty>::SharedPtr switch_movement_client_;
  rclcpp::Publisher<std_msgs::msg::Bool>::SharedPtr estop_pub_;
  rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr vel_pub_;
  rclcpp::Publisher<mini_ros2::msg::JoyButtons>::SharedPtr jb_pub_;
  rclcpp::Subscription<sensor_msgs::msg::Joy>::SharedPtr joy_sub_;
  rclcpp::TimerBase::SharedPtr timer_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<TeleopNode>());
  rclcpp::shutdown();
  return 0;
}
