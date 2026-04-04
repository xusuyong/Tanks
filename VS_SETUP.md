# Visual Studio Setup Instructions

## Option 1: Using vcpkg (Recommended)

1. Install vcpkg if not already installed:
```powershell
git clone https://github.com/Microsoft/vcpkg.git
cd vcpkg
.\bootstrap-vcpkg.bat
```

2. Install SDL2 libraries:
```powershell
.\vcpkg install sdl2:x64-windows sdl2-image:x64-windows sdl2-ttf:x64-windows sdl2-mixer:x64-windows
```

3. In Visual Studio:
   - Right-click project → Properties
   - Go to VC++ Directories
   - Add include path: `$(VCPKG_ROOT)\installed\x64-windows\include`
   - Add library path: `$(VCPKG_ROOT)\installed\x64-windows\lib`

4. Update Tanks.vcxproj to use vcpkg paths:
```xml
<AdditionalIncludeDirectories>$(ProjectDir)src;$(VCPKG_ROOT)\installed\x64-windows\include;%(AdditionalIncludeDirectories)</AdditionalIncludeDirectories>
<AdditionalLibraryDirectories>$(VCPKG_ROOT)\installed\x64-windows\lib;%(AdditionalLibraryDirectories)</AdditionalLibraryDirectories>
```

## Option 2: Manual (Prebuilt MSVC Libraries)

1. Download prebuilt SDL2 libraries for MSVC:
   - SDL2: https://github.com/libsdl-org/SDL/releases
   - SDL2_image: https://github.com/libsdl-org/SDL_image/releases
   - SDL2_ttf: https://github.com/libsdl-org/SDL_ttf/releases
   - SDL2_mixer: https://github.com/libsdl-org/SDL_mixer/releases

2. Extract to project root:
   - Put includes in `include/SDL2/`
   - Put `.lib` files in `lib/`
   - Put `.dll` files in `build/bin/`

## Running the Game

After building:
1. Open `build/bin/Tanks.exe`
2. Resources are auto-copied by post-build event

## Troubleshooting

- If you get "Cannot find SDL2.dll", ensure DLLs are in the output directory
- If link errors occur, verify library paths in project properties
- Use x64 platform (not x86) for this project
