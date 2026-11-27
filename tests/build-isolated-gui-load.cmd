@echo off
setlocal
pushd "%~dp0.."
if not exist build\tests mkdir build\tests
set "src=TP_2023192003\TP_2023192003"
cl /nologo /O2 /EHsc /MD /std:c++17 /permissive- /DGMSEV_ISOLATED_GUI_SERVER "%src%\myserver.cpp" tests\isolated_gui_server_db.cpp "%src%\game_session.cpp" "%src%\session_packets.cpp" "%src%\session_registry.cpp" "%src%\world_map.cpp" "%src%\pathfinder.cpp" /Fo:build\tests\ /Fe:build\tests\isolated_gui_server.exe /link /LIBPATH:"%src%"
if errorlevel 1 exit /b 1
msbuild stress_test\STRESS_TEST\STRESS_TEST.vcxproj /nologo /v:minimal /p:Configuration=Release /p:Platform=x64 /p:OutDir="%CD%\build\tests\isolated-gui/"
exit /b %errorlevel%
