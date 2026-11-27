param(
    [string]$Preset = "windows-debug"
)
$ErrorActionPreference = "Stop"

python scripts/check-includes.py
python scripts/check-fixtures.py
python scripts/init-db.py --db kernex.db
python scripts/verify-db.py --db kernex.db
cmake --preset $Preset
cmake --build --preset $Preset
ctest --preset $Preset --output-on-failure
