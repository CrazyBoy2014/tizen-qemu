@ECHO OFF
SET EMULATOR_BIN_PATH=%~dp0
rem remove all tap devices
"%EMULATOR_BIN_PATH%\devcon.exe" remove OemWin2k.inf tap0901
