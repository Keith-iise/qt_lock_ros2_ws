cmake_minimum_required(VERSION 3.8)
project(lockscreen_node)

# 启用 Qt 自动处理
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# 关键！允许对 .cpp 文件运行 moc（默认可能跳过）
set(CMAKE_AUTOMOC_INCLUDERELATIVE YES)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(Qt5 REQUIRED COMPONENTS Widgets Core Gui)

find_package(PkgConfig REQUIRED)
pkg_check_modules(X11 REQUIRED x11)

# 明确指定包含目录
include_directories(
  include
  include/${PROJECT_NAME}
)

# 收集所有源文件和头文件
file(GLOB_RECURSE SOURCES "src/*.cpp")
file(GLOB_RECURSE HEADERS "include/${PROJECT_NAME}/*.hpp")

# 可执行文件
add_executable(lockscreen_node ${SOURCES} ${HEADERS})

# 告诉 CMake 处理 Qt 元对象
set_target_properties(lockscreen_node PROPERTIES
  AUTOMOC ON
  AUTOUIC ON
  AUTORCC ON
)

target_include_directories(lockscreen_node PRIVATE
  ${X11_INCLUDE_DIRS}
  include
)

target_link_libraries(lockscreen_node
  Qt5::Widgets
  Qt5::Gui
  Qt5::Core
  ${X11_LIBRARIES}
)

ament_target_dependencies(lockscreen_node rclcpp)

install(TARGETS lockscreen_node
  DESTINATION lib/${PROJECT_NAME}
)

ament_package()




# cmake_minimum_required(VERSION 3.8)
# project(lockscreen_node)

# # 启用 Qt 自动处理
# set(CMAKE_AUTOMOC ON)
# set(CMAKE_AUTORCC ON)
# set(CMAKE_AUTOUIC ON)

# # 关键！允许对 .cpp 文件运行 moc（默认可能跳过）
# set(CMAKE_AUTOMOC_INCLUDERELATIVE YES)

# if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
#   add_compile_options(-Wall -Wextra -Wpedantic)
# endif()

# find_package(ament_cmake REQUIRED)
# find_package(rclcpp REQUIRED)
# find_package(Qt5 REQUIRED COMPONENTS Widgets Core Gui)

# find_package(PkgConfig REQUIRED)
# pkg_check_modules(X11 REQUIRED x11)

# include_directories(
#   include
# )


# # 可执行文件
# add_executable(lockscreen_node src/lockscreen_node.cpp)

# # 告诉 CMake：这个 cpp 包含 Q_OBJECT，需要 moc（虽然 AUTOMOC 应该自动检测，但显式更稳）
# set_source_files_properties(src/lockscreen_node.cpp PROPERTIES SKIP_AUTOMOC FALSE)

# target_include_directories(lockscreen_node PRIVATE
#   ${X11_INCLUDE_DIRS}
# )

# target_link_libraries(lockscreen_node
#   Qt5::Widgets
#   Qt5::Gui
#   Qt5::Core
#   ${X11_LIBRARIES}
# )

# ament_target_dependencies(lockscreen_node rclcpp)

# install(TARGETS lockscreen_node
#   DESTINATION lib/${PROJECT_NAME}
# )

# ament_package()
