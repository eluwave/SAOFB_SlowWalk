# Build and install SlowWalk

Use the Win64 version of Fatal Bullet with UE4SS revision `17e30d5c`. SlowWalk checks the game build and all four movement instructions before applying any changes. It does nothing if they don't match. No Cheat Engine installation is required.

## Build

Install Git and Visual Studio with the MSVC x64 C++ tools and Windows SDK. Check out [RE-UE4SS](https://github.com/UE4SS-RE/RE-UE4SS) at `17e30d5c` with its Unreal submodule initialized. Use the matching UE4SS DLL from your game installation.

From the repository root in PowerShell, adjust both paths and run:

```powershell
.\build.ps1 -Ue4ssSource 'C:\src\RE-UE4SS' -Ue4ssDll 'C:\game\SAOFB\Binaries\Win64\ue4ss\UE4SS.dll'
```

The script downloads pinned header dependencies into `build` and creates `dist\SlowWalk.zip`.

## Install

Close the game. Extract the ZIP into `SAOFB\Binaries\Win64\ue4ss\Mods`. Check that `SlowWalk\enabled.txt` and `SlowWalk\dlls\main.dll` are directly under that Mods folder. Remove the SlowWalk folder to uninstall.

Hold either Alt key while moving with the keyboard. Don't run the Cheat Engine walk script at the same time: it changes the same instructions.

## Optional test

From an x64 Native Tools Command Prompt, run:

```bat
cl /nologo /std:c++17 /EHsc tests.cpp /Fobuild\tests.obj /Febuild\tests.exe
build\tests.exe "C:\game\SAOFB\Binaries\Win64\SAOFB-Win64-Shipping.exe"
```

The test uses a private mapping of the executable. It checks mismatch rejection, movement scaling, release, adjacent axes and restoration without launching the game or modifying the file on disk.
