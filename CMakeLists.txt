cmake_minimum_required(VERSION 3.15)
project(computer_graphics_course VERSION 1.0.0 LANGUAGES CXX)

# ==========================================
# 1. 全局 C++ 标准与构建属性配置
# ==========================================
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")

list(APPEND CMAKE_PREFIX_PATH "/opt/homebrew")

# ==========================================
# 2. 查找图形库
# ==========================================
find_package(OpenGL REQUIRED)
find_package(GLUT REQUIRED)

# ==========================================
# 3. 声明可执行程序
# ==========================================
add_executable(execute_demo
    main.cpp
    interaction_window.cpp
    bresenham.cpp
    polygon_fill.cpp
)

# ==========================================
# 4. 链接图形库
# ==========================================
target_link_libraries(execute_demo PRIVATE
    OpenGL::GL
    GLUT::GLUT
)