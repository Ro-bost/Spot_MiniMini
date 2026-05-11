#ifndef MINI_ROS2_SPOT_HPP_
#define MINI_ROS2_SPOT_HPP_

#include <cmath>

namespace spot
{

constexpr bool almost_equal(double d1, double d2, double epsilon = 1.0e-1)
{
  return std::fabs(d1 - d2) < epsilon;
}

enum Motion {Go, Stop};
enum Movement {Stepping, Viewing};

struct SpotCommand
{
  Motion motion = Stop;
  Movement movement = Viewing;
  double x_velocity = 0.0;
  double y_velocity = 0.0;
  double rate = 0.0;
  double roll = 0.0;
  double pitch = 0.0;
  double yaw = 0.0;
  double z = 0.0;
  double faster = 0.0;
  double slower = 0.0;
};

class Spot
{
public:
  Spot();
  void update_command(
    const double & vx, const double & vy, const double & z,
    const double & w, const double & wx, const double & wy);
  void switch_movement();
  SpotCommand return_command();

private:
  SpotCommand cmd;
};

}  // namespace spot

#endif  // MINI_ROS2_SPOT_HPP_
