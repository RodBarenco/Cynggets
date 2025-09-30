# Orientações de Build e Dependências

## Como usar

### Linux/macOS

Install libs - UBUNTU

``` bash
sudo apt update
sudo apt install build-essential cmake libsdl2-dev libsqlite3-dev

```

``` bash
mkdir build && cd build
cmake -DUSE_SDL=ON -DUSE_SQLITE=ON ..
cmake --build .
```

### Windows

Abra PowerShell como **Administrador**:

``` powershell
.\scriptsootstrap.ps1
```

Ou manualmente:

``` powershell
vcpkg install sdl2 sqlite3
cmake -B build -S . -DCMAKE_TOOLCHAIN_FILE=path\to\vcpkg\scripts\buildsystems\vcpkg.cmake -DUSE_SDL=ON -DUSE_SQLITE=ON
```

------------------------------------------------------------------------

##  Observações / Recomendações

-   O script tenta usar o nome mais comum dos pacotes por distro
    (libsdl2-dev no Debian/Ubuntu, SDL2-devel no Fedora, sdl2 no Arch).
-   Se preferir não instalar libs no sistema global, use **vcpkg** ou
    **FetchContent** no CMake.
-   Para builds replicáveis em CI, recomendo **vcpkg** ou containers
    Docker com dependências pré-instaladas.