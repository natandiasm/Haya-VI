@echo off
rem Builds the plugin, tests it in the simulator (without opening the game) and checks that Kerosene can see it.
rem Copies nothing to the game.
setlocal
cd /d "%~dp0"
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 || exit /b 1
cmake --build build --config Release || exit /b 1
echo.
echo === Simulator test (vhsim) ===
build\vhsim\vhsim.exe build\Release\HayaVI.asi --result PLAYER_PED_ID=7 --ticks 30 --expect "Haya VI/Enabled" --expect "toast: Haya VI needs ViceHook" || exit /b 1
echo.
echo === Entry points for the Kerosene menu ===
for %%E in (kerosene_addon_info kerosene_addon_init kerosene_addon_manifest) do (
  findstr /m /c:"%%E" build\Release\HayaVI.asi >nul || (echo MISSING %%E: Kerosene would not see the mod & exit /b 1)
  echo   %%E: found
)
echo.
echo Done: build\Release\HayaVI.asi
