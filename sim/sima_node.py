import ctypes as C, math, subprocess
import rclpy
from rclpy.node import Node
from geometry_msgs.msg import Twist
from nav_msgs.msg import Odometry
from sensor_msgs.msg import LaserScan
from PIL import Image

subprocess.check_call("gcc -shared -fPIC -O2 /sim/sima_core.c -o /tmp/core.so -lm", shell=True)
core = C.CDLL("/tmp/core.so")
core.sima_step.argtypes = [C.c_float, C.c_float, C.c_int*7, C.c_float, C.c_float,
                           C.POINTER(C.c_float), C.POINTER(C.c_float)]

class Sima(Node):
    def __init__(self):
        super().__init__("sima")
        self.start = self.declare_parameter("start_delay", 85.0).value
        self.img = Image.open("/tmp/table.png").convert("RGB")
        self.pose = self.last = self.t0 = None
        self.dist, self.range = 0.0, 9.0
        self.pub = self.create_publisher(Twist, "/sima/cmd_vel", 1)
        self.create_subscription(Odometry, "/sima/truth", self.on_truth, 1)
        self.create_subscription(Odometry, "/sima/odom", self.on_odom, 10)
        self.create_subscription(LaserScan, "/sima/tof", self.on_tof, 1)
        self.create_timer(0.02, self.step)

    def on_truth(self, m):
        q = m.pose.pose.orientation
        yaw = math.atan2(2*(q.w*q.z + q.x*q.y), 1 - 2*(q.y*q.y + q.z*q.z))
        self.pose = (m.pose.pose.position.x, m.pose.pose.position.y, yaw)

    def on_odom(self, m):
        p = (m.pose.pose.position.x, m.pose.pose.position.y)
        if self.last:
            self.dist += math.dist(p, self.last)
        self.last = p

    def on_tof(self, m):
        self.range = min((r for r in m.ranges if r > m.range_min), default=9.0)

    def sees_line(self, offset):   # virtual sensor, 5 cm ahead of the centre
        x, y, a = self.pose
        px = x + .05*math.cos(a) - offset*math.sin(a)
        py = y + .05*math.sin(a) + offset*math.cos(a)
        W, H = self.img.size
        rgb = self.img.getpixel((min(max(int(px/3*W), 0), W-1), min(max(int((1-py/2)*H), 0), H-1)))
        return int(min(rgb) > 225 or max(rgb) < 50)

    def step(self):
        now = self.get_clock().now().nanoseconds * 1e-9
        if self.pose is None or now == 0:
            return
        self.t0 = now if self.t0 is None else self.t0
        on = (C.c_int*7)(*[self.sees_line((3-i)*.012) for i in range(7)])
        v, w = C.c_float(), C.c_float()
        core.sima_step(now - self.t0, self.start, on, self.dist, self.range, v, w)
        cmd = Twist()
        cmd.linear.x, cmd.angular.z = v.value, w.value
        self.pub.publish(cmd)

rclpy.init()
rclpy.spin(Sima())
