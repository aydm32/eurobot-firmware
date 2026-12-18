"""Writes /tmp/world.sdf. Units: metres, origin = bottom-left corner (audience view)."""
def box(name, x, y, z, sx, sy, sz, color, mass=None, yaw=0):
    geo = f"<geometry><box><size>{sx} {sy} {sz}</size></box></geometry>"
    inertial = ""
    if mass:
        i = [mass*(a*a+b*b)/12 for a, b in ((sy, sz), (sx, sz), (sx, sy))]
        inertial = (f"<inertial><mass>{mass}</mass><inertia><ixx>{i[0]}</ixx><iyy>{i[1]}</iyy>"
                    f"<izz>{i[2]}</izz></inertia></inertial>")
    return (f'<model name="{name}"><static>{"false" if mass else "true"}</static>'
            f'<pose>{x} {y} {z} 0 0 {yaw}</pose><link name="l">{inertial}'
            f'<collision name="c">{geo}</collision><visual name="v">{geo}'
            f'<material><ambient>{color} 1</ambient><diffuse>{color} 1</diffuse></material>'
            f'</visual></link></model>')

def wheel(name, x, y):
    cyl = "<geometry><cylinder><radius>0.025</radius><length>0.012</length></cylinder></geometry>"
    return f'''<link name="{name}"><pose relative_to="__model__">{x} {y} 0.025 -1.5708 0 0</pose>
<inertial><mass>0.03</mass><inertia><ixx>6e-6</ixx><iyy>6e-6</iyy><izz>9e-6</izz></inertia></inertial>
<collision name="c">{cyl}<surface><friction><ode><mu>0.9</mu><mu2>0.5</mu2></ode></friction></surface></collision>
<visual name="v">{cyl}</visual></link>
<joint name="{name}_j" type="revolute"><parent>base</parent><child>{name}</child>
<axis><xyz expressed_in="__model__">0 1 0</xyz></axis></joint>'''

def sima(x, y):
    body = "<geometry><box><size>0.10 0.08 0.135</size></box></geometry>"
    wheels = "".join(wheel(n, dx, dy) for n, dx, dy in
                     (("fl", .03, .048), ("rl", -.03, .048), ("fr", .03, -.048), ("rr", -.03, -.048)))
    return f'''<model name="sima"><pose>{x} {y} 0 0 0 0</pose>
<link name="base"><pose>0 0 0.083 0 0 0</pose>
<inertial><mass>0.6</mass><inertia><ixx>1.2e-3</ixx><iyy>1.4e-3</iyy><izz>8e-4</izz></inertia></inertial>
<collision name="c">{body}</collision><visual name="v">{body}</visual>
<sensor name="imu" type="imu"><topic>sima/imu</topic><update_rate>100</update_rate><always_on>1</always_on></sensor>
<sensor name="tof" type="gpu_lidar"><pose>0.052 0 0 0 0 0</pose><topic>sima/tof</topic><update_rate>20</update_rate><always_on>1</always_on>
<lidar><scan><horizontal><samples>9</samples><min_angle>-0.22</min_angle><max_angle>0.22</max_angle></horizontal></scan>
<range><min>0.03</min><max>1.2</max></range><noise><type>gaussian</type><stddev>0.01</stddev></noise></lidar></sensor>
</link>{wheels}
<plugin filename="gz-sim-diff-drive-system" name="gz::sim::systems::DiffDrive">
<left_joint>fl_j</left_joint><left_joint>rl_j</left_joint><right_joint>fr_j</right_joint><right_joint>rr_j</right_joint>
<wheel_separation>0.096</wheel_separation><wheel_radius>0.025</wheel_radius>
<max_linear_acceleration>0.8</max_linear_acceleration><max_linear_velocity>0.4</max_linear_velocity>
<topic>sima/cmd_vel</topic><odom_topic>sima/odom</odom_topic></plugin>
<plugin filename="gz-sim-odometry-publisher-system" name="gz::sim::systems::OdometryPublisher">
<odom_topic>sima/truth</odom_topic><dimensions>2</dimensions></plugin></model>'''

parts = []
for n, x, y, sx, sy in (("s", 1.5, -.011, 3.044, .022), ("n", 1.5, 2.011, 3.044, .022),
                        ("w", -.011, 1.0, .022, 2.0), ("e", 3.011, 1.0, .022, 2.0)):
    parts.append(box("wall_"+n, x, y, .035, sx, sy, .07, "0.7 0.69 0.63"))
quarries = [(x, y, 0) for x in (.75, 1.25, 1.75, 2.25) for y in (.055, 1.945)] + [(1.5, .5, 1.5708), (1.5, 1.5, 1.5708)]
for q, (x, y, yaw) in enumerate(quarries):
    for k in range(3):
        parts.append(box(f"stone_{q}_{k}", x, y, .056+.111*k, .32, .11, .11, "0.69 0.55 0.34", .09, yaw))

plugins = "".join(f'<plugin filename="gz-sim-{f}-system" name="gz::sim::systems::{c}"/>' for f, c in
                  (("physics", "Physics"), ("user-commands", "UserCommands"),
                   ("scene-broadcaster", "SceneBroadcaster"), ("imu", "Imu")))
table = '''<model name="table"><static>true</static><pose>1.5 1.0 0 0 0 0</pose><link name="l">
<collision name="c"><geometry><plane><normal>0 0 1</normal><size>3 2</size></plane></geometry></collision>
<visual name="v"><geometry><plane><normal>0 0 1</normal><size>3 2</size></plane></geometry>
<material><diffuse>1 1 1 1</diffuse><pbr><metal><albedo_map>/tmp/table.png</albedo_map><roughness>1</roughness><metalness>0</metalness></metal></pbr></material></visual></link></model>'''
open("/tmp/world.sdf", "w").write(f'''<?xml version="1.0"?><sdf version="1.9"><world name="camelot">{plugins}
<plugin filename="gz-sim-sensors-system" name="gz::sim::systems::Sensors"><render_engine>ogre2</render_engine></plugin>
<light type="directional" name="sun"><direction>-0.2 0.1 -1</direction><diffuse>0.9 0.9 0.9 1</diffuse></light>
{table}{"".join(parts)}{sima(0.1, 1.755)}</world></sdf>''')
