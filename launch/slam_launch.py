"""
slam_launch.py.

slamtoolboxとrvizを起動して地図作成をするよ
"""
from launch import LaunchDescription
from launch.actions import IncludeLaunchDescription
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import PathJoinSubstitution
from launch_ros.substitutions import FindPackageShare


def generate_launch_description():
    mirs_pkg = FindPackageShare('mirs')

    return LaunchDescription([
        IncludeLaunchDescription(
            PythonLaunchDescriptionSource(PathJoinSubstitution([
                mirs_pkg, 'launch', 'mirs_launch.py'])),
            launch_arguments={
                'enable_slam_toolbox': 'true',
                'enable_rviz': 'true',
                'enable_nav2': 'false',
                'enable_ekf_local': 'true',
                'enable_static_base_link_to_imu_link_tf': 'true',
                }.items(),
            )
        ])
