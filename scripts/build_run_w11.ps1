param()

$ErrorActionPreference = "Stop"

$RootDir = Split-Path -Parent $PSScriptRoot
. (Join-Path $PSScriptRoot "lib\w11_env.ps1")

& (Join-Path $PSScriptRoot "build_w11.ps1")

# The installed exe sits next to its Qt DLLs; a loose copy elsewhere would not start.
& (Join-Path $RootDir "dist\w11\$(Get-HostArch)\nmr5-rtu-bitbyte-cpp\bin\nmr5-rtu-bitbyte-cpp.exe")
