cmake_minimum_required(VERSION 3.16)
project(cynggets VERSION 0.2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Permite usar a diretiva -rpath para que a aplicação encontre libs dinâmicas (ex: SDL2 no Linux/macOS)
set(CMAKE_SKIP_BUILD_RPATH  FALSE)
set(CMAKE_BUILD_WITH_INSTALL_RPATH FALSE)
set(CMAKE_INSTALL_RPATH "${CMAKE_INSTALL_PREFIX}/lib")
set(CMAKE_INSTALL_RPATH_USE_LINK_PATH TRUE)

# Opções de compilação
option(USE_SDL "Build with SDL2 support (window/input)" ON)
option(USE_IMGUI "Integrate Dear ImGui (optional)" OFF)
option(USE_SQLITE "Enable SQLite persistence" ON)

# Diretório de saída para os executáveis (binários)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# Encontra a biblioteca de Threads (sempre necessária)
find_package(Threads REQUIRED)

# Configuração condicional para SDL2
if(USE_SDL)
  # O QUIET suprime algumas mensagens, mas a falha ainda é REQUIRED
  find_package(SDL2 REQUIRED)
  message(STATUS "Found SDL2: ${SDL2_INCLUDE_DIRS}")
  # Define a macro USE_SDL no código C++
  add_definitions(-DUSE_SDL)
  # Se precisar de sub-componentes específicos do SDL2 (ex: SDL2_image, SDL2_ttf), adicione aqui.
endif()

# Configuração condicional para SQLite3
if(USE_SQLITE)
  # Se você estiver usando um sistema que fornece um módulo de Find mais moderno (ex: usando targets)
  # pode usar find_package(SQLite3 REQUIRED). Se não encontrar targets, voltaremos às variáveis.
  find_package(SQLite3 REQUIRED)
  message(STATUS "Found SQLite3: ${SQLite3_INCLUDE_DIRS}")
  # Define a macro USE_SQLITE no código C++
  add_definitions(-DUSE_SQLITE)
endif()

# Adiciona o subdiretório 'src' para processamento do seu CMakeLists.txt
add_subdirectory(src)