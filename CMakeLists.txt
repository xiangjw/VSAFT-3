cmake_minimum_required(VERSION 3.24)
project(VSaft3 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Disable Vulkan support globally
set(INPUT_vulkan "no" CACHE STRING "Disable Qt Vulkan support" FORCE)
set(FEATURE_vulkan OFF CACHE BOOL "Disable Qt Vulkan feature" FORCE)
set(QT_FEATURE_vulkan OFF CACHE BOOL "Disable Qt Vulkan support" FORCE)
set(CMAKE_DISABLE_FIND_PACKAGE_Vulkan TRUE)
set(CMAKE_DISABLE_FIND_PACKAGE_WrapVulkanHeaders TRUE)

if(MSVC)
  add_compile_options(/permissive- /W4 /EHsc)
endif()
add_definitions(-D_USE_MATH_DEFINES -DNOMINMAX)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)

# VTK 9.5 modules needed by this skeleton
set(VTK_USE_VULKAN OFF CACHE BOOL "Disable Vulkan rendering backend" FORCE)
find_package(VTK 9.5 REQUIRED COMPONENTS
  CommonCore
  CommonDataModel
  FiltersCore
  FiltersGeometry
  FiltersModeling
  FiltersExtraction
  FiltersGeneral
  InteractionStyle
  InteractionWidgets
  RenderingCore
  RenderingOpenGL2
  RenderingUI
  GUISupportQt
)

# Build DataLayer and BusinessLogic as shared libraries
add_subdirectory(src/DataLayer)
add_subdirectory(src/BusinessLogic)

# Main executable (Presentation Layer only)
add_executable(${PROJECT_NAME}
  src/main.cpp
  src/MainWindow.cpp
  include/MainWindow.h
  src/VTKView.cpp
  include/VTKView.h
  src/SelectionManager.cpp
  include/SelectionManager.h
  src/BCManagerPanel.cpp
  include/BCManagerPanel.h
  src/MaterialsPanel.cpp
  include/MaterialsPanel.h
  src/PropertiesPanel.cpp
  include/PropertiesPanel.h
  src/ResultsPanel.cpp
  include/ResultsPanel.h
  src/InfoPanel.cpp
  include/InfoPanel.h
  src/ClippingPanel.cpp
  include/ClippingPanel.h
  src/LegendPanel.cpp
  include/LegendPanel.h
  src/AboutDialog.cpp
  include/AboutDialog.h
  resources.qrc
)

target_include_directories(${PROJECT_NAME} PRIVATE include)

target_link_libraries(${PROJECT_NAME} PRIVATE
  BusinessLogic
  DataLayer
  Qt6::Widgets
  VTK::CommonCore
  VTK::CommonDataModel
  VTK::FiltersCore
  VTK::FiltersGeometry
  VTK::FiltersModeling
  VTK::FiltersExtraction
  VTK::FiltersGeneral
  VTK::InteractionStyle
  VTK::InteractionWidgets
  VTK::RenderingCore
  VTK::RenderingOpenGL2
  VTK::RenderingUI
  VTK::GUISupportQt
)

if(WIN32)
  target_sources(${PROJECT_NAME} PRIVATE app.rc)
  set_target_properties(${PROJECT_NAME} PROPERTIES WIN32_EXECUTABLE TRUE)
  
  # Copy DLLs to output directory for debugging
  add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      $<TARGET_FILE:DataLayer>
      $<TARGET_FILE_DIR:${PROJECT_NAME}>
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      $<TARGET_FILE:BusinessLogic>
      $<TARGET_FILE_DIR:${PROJECT_NAME}>
    COMMENT "Copying DLLs to output directory"
  )
endif()

