[![ROS 2 Jazzy CI](https://github.com/levi-dev8/gz_rfid_system/actions/workflows/ci.yml/badge.svg)](https://github.com/levi-dev8/gz_rfid_system/actions/workflows/ci.yml)

# gz_rfid_system

A lightweight, ROS-agnostic **Gazebo Sim** system plugin (`gz-sim`) for simulating RFID proximity tag detection, paired with a **ROS 2** (`ament_cmake` + `ros_gz_bridge`) wrapper for runtime range modification.

## Features
- **Pure `gz-sim` System Plugin:** Uses Gazebo's Entity-Component-System (ECS) and PIMPL architecture without linking `rclcpp` directly inside the simulation server.
- **Dynamic ROS 2 Range Control:** Modify the detection radius at runtime over `/rfid/set_range` (`std_msgs/msg/Float64` <-> `gz.msgs.Double`) using thread-safe `std::atomic<double>` updates.
- **Automatic Environment Hooks:** Exports `GZ_SIM_SYSTEM_PLUGIN_PATH` automatically via `.dsv` hooks on `source install/setup.bash`.
- **Demo World & 4WD AGV Rover:** Includes a ready-to-drive differential drive rover (`agv_rover.urdf`) and warehouse test world.

## Prerequisites
- **ROS 2:** Jazzy (or Humble/Rolling)
- **Gazebo Sim:** Harmonic / Ionic (`ros-jazzy-ros-gz`)

## Build & Installation
Clone into your ROS 2 workspace `src/` folder and build with `colcon`:

```bash
mkdir -p ~/ros2_ws/src
cd ~/ros2_ws/src
git clone [https://github.com/YOUR_USERNAME/gz_rfid_system.git](https://github.com/YOUR_USERNAME/gz_rfid_system.git)
cd ~/ros2_ws
colcon build --symlink-install --packages-select gz_rfid_system
source install/setup.bash
