add_executable(c1_robot_control normal_c1_robot_control.cpp)

target_include_directories(c1_robot_control PRIVATE
    ${PROJECT_SOURCE_DIR}/thirdparty/include
    ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(c1_robot_control
    galileo_sdk
    HERMESMM_LIBRARY
    ${PROJECT_SOURCE_DIR}/thirdparty/lib/${CMAKE_SYSTEM_PROCESSOR}/liblcm.so
    ${PROJECT_SOURCE_DIR}/thirdparty/lib/${CMAKE_SYSTEM_PROCESSOR}/libzmq.so
)

install(TARGETS c1_robot_control
        RUNTIME DESTINATION bin)

install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/config/ DESTINATION config/normal)

install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/launch/ DESTINATION launch/normal
        FILE_PERMISSIONS OWNER_EXECUTE OWNER_WRITE OWNER_READ
                        GROUP_EXECUTE GROUP_READ
                        WORLD_EXECUTE WORLD_READ)