"""
ekf_nav_launch.py.

imuを使ってekfでオドメトリと融合するならこっちをつかってね
navigation2とrvizを起動して、自律走行をするよ
"""
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, IncludeLaunchDescription
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution
from launch_ros.substitutions import FindPackageShare


def generate_launch_description():

    mirs_pkg = FindPackageShare('mirs')

    return LaunchDescription([

        DeclareLaunchArgument(
            'map',
            default_value=PathJoinSubstitution([mirs_pkg, 'maps', 'es.yaml'])
        ),

        # mirs_launch.py
        IncludeLaunchDescription(
            PythonLaunchDescriptionSource(
                PathJoinSubstitution([mirs_pkg, 'launch', 'mirs_launch.py'])
            ),
            launch_arguments={
                'map': LaunchConfiguration('map'),
                'enable_rviz': 'true',
                'enable_nav2': 'true',
                'enable_ekf_local': 'true',
                'enable_static_base_link_to_imu_link_tf': 'true',
            }.items()
        )
    ])
