cmake_minimum_required(VERSION 3.8)
project(object_tracker_3d)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

cmake_policy(SET CMP0072 NEW)

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(cv_bridge REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(tf2 REQUIRED)
find_package(tf2_ros REQUIRED)
find_package(tf2_geometry_msgs REQUIRED)
find_package(image_transport REQUIRED)
find_package(OpenCV REQUIRED)
find_package(PCL 1.12 REQUIRED COMPONENTS common io segmentation visualization)
find_package(message_filters REQUIRED)
find_package(OpenGL REQUIRED COMPONENTS OpenGL)
find_package(GLUT REQUIRED)
find_package(GLEW REQUIRED)
find_package(glm REQUIRED)
find_package(assimp REQUIRED)

# ============================================
# Offline Template Generator (Standalone Tool)
# ============================================
add_executable(template_generator
  src/offline_trainer/template_generator.cpp
  src/offline_trainer/OpenGLRenderer.cpp
)


# Link the executable with required libraries
target_link_libraries(template_generator
  ${OpenCV_LIBRARIES}
  ${OpenGL_LIBRARIES}
  ${GLUT_LIBRARIES}
  ${GLEW_LIBRARIES}
  ${ASSIMP_LIBRARIES}
  GLEW::GLEW
  GLUT::GLUT
  OpenGL::GL
  OpenGL::GLU
)

# Test detection program (separate executable)
add_executable(test_detection
  src/offline_trainer/test_detection.cpp
)

target_link_libraries(test_detection
  ${OpenCV_LIBRARIES}
  # No OpenGL needed for this test
)

install(TARGETS template_generator test_detection
  DESTINATION lib/${PROJECT_NAME}
)

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  # the following line skips the linter which checks for copyrights
  # comment the line when a copyright and license is added to all source files
  set(ament_cmake_copyright_FOUND TRUE)
  # the following line skips cpplint (only works in a git repo)
  # comment the line when this package is in a git repo and when
  # a copyright and license is added to all source files
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Include directories
include_directories(
  include
  ${OpenCV_INCLUDE_DIRS}
  ${PCL_INCLUDE_DIRS}
  ${ASSIMP_INCLUDE_DIRS}
  ${GLM_INCLUDE_DIRS}
)

ament_package()
