cmake_minimum_required(VERSION 3.15)
project(Easeweb)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Add source files
add_executable(Easeweb WIN32
    main.cpp
)

# Link libraries
target_link_libraries(Easeweb
    PRIVATE
    ole32
    oleaut32
    windowsapp
)

# Include WebView2 SDK
target_include_directories(Easeweb PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/packages/Microsoft.Web.WebView2.1.0.2792.45/build/native/include)
target_include_directories(Easeweb PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/packages/Microsoft.Windows.ImplementationLibrary.1.0.240803.1/include)
target_link_libraries(Easeweb PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/packages/Microsoft.Web.WebView2.1.0.2792.45/build/native/x64/WebView2Loader.dll.lib)

# Copy WebView2Loader.dll to output directory
add_custom_command(TARGET Easeweb POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "${CMAKE_CURRENT_SOURCE_DIR}/packages/Microsoft.Web.WebView2.1.0.2792.45/build/native/x64/WebView2Loader.dll"
    $<TARGET_FILE_DIR:Easeweb>
)

# Whisper Setup
set(WHISPER_BUILD_TESTS OFF CACHE BOOL "")
set(WHISPER_BUILD_EXAMPLES OFF CACHE BOOL "")
add_subdirectory(whisper.cpp)
target_link_libraries(Easeweb PRIVATE whisper)
target_include_directories(Easeweb PRIVATE whisper.cpp/include)

# Set subsystem to Windows
set_target_properties(Easeweb PROPERTIES
    WIN32_EXECUTABLE TRUE
)
