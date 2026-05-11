#include "mini_ros2/spot.hpp"

namespace spot
{

Spot::Spot()
{
  cmd = SpotCommand();
}

void Spot::update_command(
  const double & vx, const double & vy, const double & z,
  const double & w, const double & wx, const double & wy)
{
  if (almost_equal(vx, 0.0) && almost_equal(vy, 0.0) &&
    almost_equal(z, 0.0) && almost_equal(w, 0.0))
  {
    cmd.motion = Stop;
    cmd.x_velocity = 0.0;
    cmd.y_velocity = 0.0;
    cmd.rate = 0.0;
    cmd.roll = 0.0;
    cmd.pitch = 0.0;
    cmd.yaw = 0.0;
    cmd.z = 0.0;
    cmd.faster = 0.0;
    cmd.slower = 0.0;
    return;
  }

  cmd.motion = Go;
  if (cmd.movement == Stepping) {
    cmd.x_velocity = vx;
    cmd.y_velocity = vy;
    cmd.rate = w;
    cmd.z = z;
    cmd.roll = 0.0;
    cmd.pitch = 0.0;
    cmd.yaw = 0.0;
    cmd.faster = 1.0 - wx;
    cmd.slower = -(1.0 - wy);
  } else {
    cmd.x_velocity = 0.0;
    cmd.y_velocity = 0.0;
    cmd.rate = 0.0;
    cmd.roll = vy;
    cmd.pitch = vx;
    cmd.yaw = w;
    cmd.z = z;
    cmd.faster = 0.0;
    cmd.slower = 0.0;
  }
}

void Spot::switch_movement()
{
  cmd.x_velocity = 0.0;
  cmd.y_velocity = 0.0;
  cmd.rate = 0.0;
  cmd.roll = 0.0;
  cmd.pitch = 0.0;
  cmd.yaw = 0.0;
  cmd.z = 0.0;
  cmd.faster = 0.0;
  cmd.slower = 0.0;
  cmd.motion = Stop;

  cmd.movement = (cmd.movement == Viewing) ? Stepping : Viewing;
}

SpotCommand Spot::return_command()
{
  return cmd;
}

}  // namespace spot
