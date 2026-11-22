@echo off
setlocal
pushd "%~dp0.."
if not exist build\tests mkdir build\tests
set "combatSources=tests\server_worker_test.cpp TP_2023192003\TP_2023192003\game_session.cpp TP_2023192003\TP_2023192003\session_packets.cpp TP_2023192003\TP_2023192003\session_registry.cpp TP_2023192003\TP_2023192003\world_map.cpp TP_2023192003\TP_2023192003\pathfinder.cpp"
set "combatFlags=/nologo /EHsc /MD /std:c++17 /permissive- /DGMSEV_MULTIWORKER_TEST /DGMSEV_WORLD_TEST /DGMSEV_COMBAT_BACKLOG_TEST"
cl %combatFlags% %combatSources% /Fo:build\tests\ /Fe:build\tests\server_combat_backlog_test.exe /link /LIBPATH:TP_2023192003\TP_2023192003
if errorlevel 1 goto failed
if not errorlevel 0 goto failed
for /l %%N in (1,1,10) do (
 build\tests\server_combat_backlog_test.exe > build\tests\combat-backlog-%%N.log 2>&1
 if errorlevel 1 goto failed
 if not errorlevel 0 goto failed
)
cl %combatFlags% /DGMSEV_COMBAT_MISSING_FENCE_TEST %combatSources% /Fo:build\tests\ /Fe:build\tests\server_combat_missing_test.exe /link /LIBPATH:TP_2023192003\TP_2023192003
if errorlevel 1 goto failed
if not errorlevel 0 goto failed
build\tests\server_combat_missing_test.exe > build\tests\combat-missing-fence.log 2>&1
if "%errorlevel%"=="0" goto failed
findstr /c:"completed=0" build\tests\combat-missing-fence.log >nul
if errorlevel 1 goto failed
findstr /c:"Assertion failed: completed" build\tests\combat-missing-fence.log >nul
if errorlevel 1 goto failed
echo Combat boundary: backlog160 x10 PASS; missing-token negative oracle rejected PASS. No live DB.
popd
exit /b 0
:failed
echo Combat boundary FAILED. Inspect build/tests/combat-*.log
popd
exit /b 1
