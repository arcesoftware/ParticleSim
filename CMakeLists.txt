cmake_minimum_required(VERSION 3.16)
project(ParticleSim)

# 1. Set the Paths
set(SDL3_INCLUDE_DIR "C:/SDL3/include") 
set(SDL3_LIB_DIR "C:/SDL3/lib/x64")
set(SDL3_DLL_PATH "C:/SDL3/lib/x64/SDL3.dll")
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# 2. Define the Executable
add_executable(${PROJECT_NAME} main.cpp)

# 3. Tell the compiler where the headers are
target_include_directories(${PROJECT_NAME} PRIVATE ${SDL3_INCLUDE_DIR})

# 4. Tell the linker where the .lib is
target_link_directories(${PROJECT_NAME} PRIVATE ${SDL3_LIB_DIR})
target_link_libraries(${PROJECT_NAME} PRIVATE SDL3)

# 5. The Copy Command (Your snippet)
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${SDL3_DLL_PATH}"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>"
    COMMENT "Copying SDL3.dll to the executable directory..."
)