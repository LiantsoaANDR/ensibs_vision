cmake_minimum_required(VERSION 3.10)

# Déclaration du projet
project(tp1)
set(EXECUTABLE_OUTPUT_PATH bin/${CMAKE_BUILD_TYPE})
include_directories(include)

# Déclaration de l'exécutable
add_executable(hello src/hello.cpp)

# Configuration de l'édition de liens
# CImg utilise X11 comme backend d'affichage sous Linux (CImgDisplay, les
# fenêtres, la souris) -> il faut lier X11. Il crée aussi un thread dédié pour
# gérer ces fenêtres de façon asynchrone -> il faut lier pthread.
target_link_libraries(hello pthread X11)
