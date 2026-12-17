from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, ExecuteProcess
from launch.substitutions import LaunchConfiguration as Arg
import subprocess

def generate_launch_description():
    subprocess.check_call("rsvg-convert -w 1500 -h 1000 /sim/table.svg -o /tmp/table.png", shell=True)
    subprocess.check_call(["python3", "/sim/gen_world.py"])
    types = {"/clock": "rosgraph_msgs/msg/Clock[gz.msgs.Clock",
             "/sima/cmd_vel": "geometry_msgs/msg/Twist]gz.msgs.Twist",
             "/sima/odom": "nav_msgs/msg/Odometry[gz.msgs.Odometry",
             "/sima/truth": "nav_msgs/msg/Odometry[gz.msgs.Odometry",
             "/sima/imu": "sensor_msgs/msg/Imu[gz.msgs.IMU",
             "/sima/tof": "sensor_msgs/msg/LaserScan[gz.msgs.LaserScan"}
    return LaunchDescription([
        DeclareLaunchArgument("start_delay", default_value="85.0"),
        ExecuteProcess(cmd=["gz", "sim", "-r", "/tmp/world.sdf"], output="screen"),
        ExecuteProcess(cmd=["ros2", "run", "ros_gz_bridge", "parameter_bridge"]
                       + [f"{k}@{v}" for k, v in types.items()], output="screen"),
        ExecuteProcess(cmd=["python3", "/sim/sima_node.py", "--ros-args", "-p", "use_sim_time:=true",
                            "-p", ["start_delay:=", Arg("start_delay")]], output="screen"),
    ])
