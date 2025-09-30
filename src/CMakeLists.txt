# Cria uma biblioteca de interface (apenas cabeçalhos) para incluir todos os arquivos do src
# Isso permite que todos os arquivos .cpp (como main.cpp) encontrem os headers (ecs.h, nn.h, etc.)
add_library(core INTERFACE)
target_include_directories(core INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})

# Define o executável principal
add_executable(cynggets_app main.cpp)

# Linka as dependências.
# 'core' fornece os headers do projeto.
# 'Threads::Threads' é o target moderno para threads.
target_link_libraries(cynggets_app PRIVATE core Threads::Threads)

# Dependências condicionais para SDL2
if(USE_SDL)
  # O find_package do SDL2 tipicamente cria o target 'SDL2::SDL2', se não, usa as variáveis.
  if (TARGET SDL2::SDL2)
    target_link_libraries(cynggets_app PRIVATE SDL2::SDL2)
  else()
    target_include_directories(cynggets_app PRIVATE ${SDL2_INCLUDE_DIRS})
    target_link_libraries(cynggets_app PRIVATE ${SDL2_LIBRARIES})
  endif()
endif()

# Dependências condicionais para SQLite3
if(USE_SQLITE)
  # Se o SQLite3 foi encontrado com um target (abordagem moderna do CMake)
  if (TARGET SQLite::SQLite3)
    target_link_libraries(cynggets_app PRIVATE SQLite::SQLite3)
  else()
    # Se o find_package usou as variáveis (abordagem mais antiga)
    target_include_directories(cynggets_app PRIVATE ${SQLite3_INCLUDE_DIRS})
    target_link_libraries(cynggets_app PRIVATE ${SQLite3_LIBRARIES})
  endif()
endif()

# Define a macro de versão do projeto para ser usada em main.cpp
target_compile_definitions(cynggets_app PRIVATE "PROJECT_VERSION=\"${PROJECT_VERSION}\"")