cmake_minimum_required(VERSION 3.10)

# Déclaration du projet
project(tp2)
set(EXECUTABLE_OUTPUT_PATH bin/${CMAKE_BUILD_TYPE})
# -std=c++11 requis : on utilise des fonctionnalités C++11 (chrono sous-jacent
# à TickMeter, boucles for sur conteneurs, nullptr, etc.).
add_compile_options(-std=c++11)
include_directories(include)

# find_package(OpenCV REQUIRED) localise l'installation d'OpenCV et peuple les
# variables OpenCV_INCLUDE_DIRS / OpenCV_LIBS ; REQUIRED fait échouer la
# configuration CMake tout de suite si OpenCV est introuvable.
find_package(OpenCV REQUIRED)
include_directories(${OpenCV_INCLUDE_DIRS})

# Déclaration des exécutables
add_executable(hello src/hello.cpp)
add_executable(capt src/capture.cpp)
add_executable(detect_single src/detect_single.cpp)
add_executable(detect_multi src/detect_multi.cpp)

# Configuration de l'édition de liens (chaque cible est liée à OpenCV)
target_link_libraries(hello ${OpenCV_LIBS})
target_link_libraries(capt ${OpenCV_LIBS})
target_link_libraries(detect_single ${OpenCV_LIBS})
target_link_libraries(detect_multi ${OpenCV_LIBS})
