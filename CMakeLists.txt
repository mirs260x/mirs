cmake_minimum_required(VERSION 3.5)
project(mirs)

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(mirs_msgs REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(behaviortree_cpp REQUIRED)
find_package(opennav_coverage_msgs REQUIRED)

add_library(mirs_coverage_work_phase_bt_node SHARED src/coverage_work_phase.cpp)
target_compile_features(mirs_coverage_work_phase_bt_node PRIVATE cxx_std_17)
target_compile_definitions(mirs_coverage_work_phase_bt_node PRIVATE BT_PLUGIN_EXPORT)
ament_target_dependencies(mirs_coverage_work_phase_bt_node
  behaviortree_cpp rclcpp geometry_msgs opennav_coverage_msgs)
install(TARGETS mirs_coverage_work_phase_bt_node LIBRARY DESTINATION lib)

add_executable(parameter_publisher src/parameter_publisher.cpp)
ament_target_dependencies(parameter_publisher
  rclcpp
  mirs_msgs
)

add_executable(basic src/basic_command.cpp)
ament_target_dependencies(basic
  rclcpp
  mirs_msgs
)

add_executable(update src/parameter_update.cpp)
ament_target_dependencies(update
  rclcpp
  mirs_msgs
)

add_executable(reboot src/reboot.cpp)
ament_target_dependencies(reboot
  rclcpp
  mirs_msgs
)

add_executable(reset src/encoder_reset.cpp)
ament_target_dependencies(reset
  rclcpp
  mirs_msgs
)

add_executable(scan_safety_guard src/scan_safety_guard.cpp)
ament_target_dependencies(scan_safety_guard rclcpp sensor_msgs geometry_msgs)

install(TARGETS
  parameter_publisher
  update
  reboot
  reset
  basic
  scan_safety_guard
  DESTINATION lib/${PROJECT_NAME}
)

install(PROGRAMS
  scripts/linear_test.py
  scripts/rotate_test.py
  scripts/trajectory_publisher.py
  DESTINATION lib/${PROJECT_NAME}
)

install(DIRECTORY
  config
  launch
  maps
  DESTINATION share/${PROJECT_NAME}/
)

if(BUILD_TESTING)
	set(ament_cmake_copyright_FOUND TRUE)
  find_package(ament_lint_auto REQUIRED)
  ament_lint_auto_find_test_dependencies()
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  add_test(NAME test_scan_safety_ros
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/test/scan_safety_integration.py
      $<TARGET_FILE:scan_safety_guard>)
  set_tests_properties(test_scan_safety_ros PROPERTIES TIMEOUT 25)
  find_package(ament_cmake_pytest REQUIRED)
  ament_add_pytest_test(test_mirs test
    TIMEOUT 60
  )
endif()

ament_package()
