cmake_minimum_required(VERSION 3.10)

# Déclaration du projet
project(tp3)
set(EXECUTABLE_OUTPUT_PATH bin/${CMAKE_BUILD_TYPE})
add_compile_options(-std=c++11)
include_directories(include)

# find_package(OpenCV REQUIRED) localise l'installation d'OpenCV et peuple les
# variables OpenCV_INCLUDE_DIRS / OpenCV_LIBS ; REQUIRED fait échouer la
# configuration CMake tout de suite si OpenCV est introuvable.
find_package(OpenCV REQUIRED)
include_directories(${OpenCV_INCLUDE_DIRS})

add_executable(encadrer_cellules src/encadrer_cellules.cpp)
target_link_libraries(encadrer_cellules ${OpenCV_LIBS})
