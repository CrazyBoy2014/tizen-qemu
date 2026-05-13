$ROOT = Split-Path -Parent $MyInvocation.MyCommand.Path
$env:Path = "$ROOT\mingw64\bin;$env:Path"

& "$ROOT\emulator-x86_64.exe" $args
