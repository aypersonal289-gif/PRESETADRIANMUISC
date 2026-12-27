# PRESET ADRIANMUISC 0.1
## Obtener el .vst3 sin instalar nada
1. Crea un repositorio en GitHub y sube todo el contenido (incluida la carpeta .github).
2. Pestaña Actions > "VST3 Windows" > descarga el artefacto.
## O en tu PC (Visual Studio 2022 con C++, CMake y Git)
    cmake -B build -A x64
    cmake --build build --config Release
## Instalar
Copia la carpeta "PRESET ADRIANMUISC.vst3" en C:\Program Files\Common Files\VST3\ y en FL Studio usa Options > Manage plugins > Find installed plugins.
