# Neon City: System Defense
A tower defense game built in C++ using SFML 3.0.0 for OOP course project.

## How to Compile and Run

### Requirements
- Visual Studio 2022
- SFML 3.0.0

### Installing SFML
1. Download SFML 3.0.0 from https://www.sfml-dev.org/download/sfml/3.0.0/
2. In Visual Studio, open Project Properties
3. Under C/C++ → General → Additional Include Directories, add: `path\to\SFML-3.0.0\include`
4. Under Linker → General → Additional Library Directories, add: `path\to\SFML-3.0.0\lib`
5. Under Linker → Input → Additional Dependencies, add:
   - For Debug: `sfml-graphics-d.lib`, `sfml-window-d.lib`, `sfml-system-d.lib`, `sfml-audio-d.lib`
   - For Release: `sfml-graphics.lib`, `sfml-window.lib`, `sfml-system.lib`, `sfml-audio.lib`
6. Copy all `.dll` files from `SFML-3.0.0\bin` into your project's output folder (where the .exe is)

### Running
- Open the `.sln` file in Visual Studio
- Make sure the `assets/` folder is in the same directory as the executable
- Build and run (F5)

## Gameplay
- Select a tower from the shop at the bottom
- Click a grid cell to place it
- Survive all 5 waves to win
- If 10 enemies reach the core, it's game over

## Known Issues / Limitations
- Window is fixed at 1280x720 and is not resizable
- Save file does not persist projectiles in flight: any projectiles active at the moment of saving are lost on load
- No difficulty settings: wave compositions and enemy stats are fixed
- All assets (images, fonts, audio) must be present in the assets/ folder at launch: any missing file will cause the game to fail to start
