@echo off
setlocal
pushd "%~dp0.."
if not exist build\mass128 mkdir build\mass128
set "src=TP_2023192003\TP_2023192003"
cl /nologo /O2 /EHsc /MD /std:c++17 /permissive- /DGMSEV_ISOLATED_GUI_SERVER /DGMSEV_MASS_METRICS "%src%\myserver.cpp" tests\mass_world_db.cpp "%src%\game_session.cpp" "%src%\session_packets.cpp" "%src%\session_registry.cpp" "%src%\world_map.cpp" "%src%\pathfinder.cpp" /Fo:build\mass128\ /Fe:build\mass128\server.exe /link /LIBPATH:"%src%"
exit /b %errorlevel%
