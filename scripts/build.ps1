param(
    [string]$Preset = "windows-debug"
)
$ErrorActionPreference = "Stop"
cmake --preset $Preset
cmake --build --preset $Preset
