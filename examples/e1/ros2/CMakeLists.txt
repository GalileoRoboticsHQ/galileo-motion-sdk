find_package(ament_cmake QUIET)
find_package(rclcpp QUIET)
find_package(geometry_msgs QUIET)
find_package(sensor_msgs QUIET)
find_package(std_msgs QUIET)
find_package(std_srvs QUIET)

if(ament_cmake_FOUND AND rclcpp_FOUND AND geometry_msgs_FOUND AND sensor_msgs_FOUND AND std_msgs_FOUND AND std_srvs_FOUND)
    add_executable(e1_robot_control_ros2_bridge e1_robot_control_ros2_bridge.cpp)

    target_include_directories(e1_robot_control_ros2_bridge PRIVATE
        ${PROJECT_SOURCE_DIR}/thirdparty/include
        ${PROJECT_SOURCE_DIR}/include
    )

    target_link_libraries(e1_robot_control_ros2_bridge
        galileo_sdk
        HERMESMM_LIBRARY
        ${PROJECT_SOURCE_DIR}/thirdparty/lib/${CMAKE_SYSTEM_PROCESSOR}/liblcm.so
        ${PROJECT_SOURCE_DIR}/thirdparty/lib/${CMAKE_SYSTEM_PROCESSOR}/libzmq.so
    )

    ament_target_dependencies(e1_robot_control_ros2_bridge
        rclcpp
        geometry_msgs
        sensor_msgs
        std_msgs
        std_srvs
    )

    install(TARGETS e1_robot_control_ros2_bridge
            RUNTIME DESTINATION bin)

    install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/config/ DESTINATION config/ros2)

    install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/launch/ DESTINATION launch/ros2
            FILE_PERMISSIONS OWNER_EXECUTE OWNER_WRITE OWNER_READ
                            GROUP_EXECUTE GROUP_READ
                            WORLD_EXECUTE WORLD_READ)
else()
    message(STATUS "ROS2 dependencies not found. Skip building e1_robot_control_ros2_bridge.")
endif()