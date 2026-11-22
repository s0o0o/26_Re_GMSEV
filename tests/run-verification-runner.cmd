@echo off
setlocal
pushd "%~dp0.."
cl /nologo /EHsc tests\verification_exit_fixture.cpp /Fo:build\tests\ /Fe:build\tests\verification_exit_fixture.exe
if errorlevel 1 goto failed
if not errorlevel 0 goto failed
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tests\verification_steps_test.ps1
if errorlevel 1 goto failed
if not errorlevel 0 goto failed
popd
exit /b 0
:failed
popd
exit /b 1
