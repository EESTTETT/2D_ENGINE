# My2DEngine

Собственный 2D игровой движок на **C++17** (OpenGL 3.3 Core, SFML 3, Box2D v3, GLM, Dear ImGui) с редактором уровней

## Скриншоты

### Основной интерфейс редактора
![Основной интерфейс редактора](docs/screenshots/editor_main.png)

### Режим моделирования: выделение объектов и предпросмотр симметрии (`Sym X Ghost`)
![Режим моделирования и симметрия](docs/screenshots/editor_symmetry.png)

### Менеджер сохранённых карт (`Maps Manager`)
![Менеджер карт](docs/screenshots/maps_manager.png)

---

## Требования

- Компилятор с поддержкой **C++17** (Clang / GCC / MSVC)
- **CMake** ≥ 3.16
- Видеокарта с поддержкой **OpenGL 3.3 Core**
- Внешние библиотеки:
  - **SFML 3** (`Window`, `Audio`, `System`)
  - **Box2D v3**
  - **GLM**

---

## Зависимостей и сборка

### macOS (Homebrew)

1. Зависимости:
   ```bash
   brew install cmake sfml box2d glm
   ```
2. Сборка:
   ```bash
   cmake -B build
   cmake --build build -j4
   ```
3. Запустите приложение из корня проекта:
   ```bash
   ./build/bin/game
   ```

---

### Windows (Visual Studio + vcpkg)

1. должен быть установлен **Visual Studio 2022** (с компонентом *Desktop development with C++*), **CMake** и **vcpkg**.
2. Установите библиотеки через `vcpkg`:
   ```powershell
   vcpkg install sfml box2d glm
   ```
3. Сборка (укажите свой путь к `vcpkg.cmake`):
   ```powershell
   cmake -B build -DCMAKE_TOOLCHAIN_FILE=C:/path/to/vcpkg/scripts/buildsystems/vcpkg.cmake
   cmake --build build --config Release
   ```
4. Перейдите в папку со собранным файлом и запустите его (папка `assets/` копируется туда автоматически):
   ```powershell
   cd build/bin/Release
   .\game.exe
   ```

---

### Linux (Ubuntu / Debian)

1. Инструменты сборки и системные зависимости OpenGL/аудио:
   ```bash
   sudo apt update
   sudo apt install build-essential cmake git curl zip unzip tar pkg-config \
       libgl1-mesa-dev libxrandr-dev libxcursor-dev libxi-dev libudev-dev \
       libopenal-dev libflac-dev libvorbis-dev
   ```
2. Установка **SFML 3**, **Box2D v3** и **GLM** через `vcpkg` (в репозиториях `apt` обычно лежат устаревшие версии 2.x):
   ```bash
   git clone https://github.com/microsoft/vcpkg.git ~/vcpkg
   ~/vcpkg/bootstrap-vcpkg.sh
   ~/vcpkg/vcpkg install sfml box2d glm
   ```
3. Сборка и запуск:
   ```bash
   cmake -B build -DCMAKE_TOOLCHAIN_FILE=~/vcpkg/scripts/buildsystems/vcpkg.cmake
   cmake --build build -j$(nproc)
   ./build/bin/game
   ```

---

## Важно при запуске

Исполняемый файл загружает шейдеры, текстуры, звуки и карты по относительному пути `assets/...`.
Запускайте программу либо **из корня репозитория** (`./build/bin/game`), либо **из папки `build/bin`** (`./game`), где рядом лежит скопированная папка `assets/`.

---

---

## Структура проекта

```text
.
├── assets/          # Шейдеры GLSL, текстуры, звуки, demo_scene.json и сохранённые карты (scenes/)
├── engine/          # Статическая библиотека (Core, Renderer, ECS, Physics, Audio, ImGuiLayer)
├── game/            # Исполняемый файл (src/main.cpp)
├── third_party/     # GLAD 2, Dear ImGui, nlohmann/json, stb_image
└── CMakeLists.txt   # Корневой файл сборки CMake
```
