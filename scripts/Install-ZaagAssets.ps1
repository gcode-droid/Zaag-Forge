param(
    [Parameter(Mandatory = $true)]
    [string]$ZipPath
)
$ErrorActionPreference = "Stop"
$repoRoot = Split-Path -Parent $PSScriptRoot
$assetDir = Join-Path $repoRoot "Source/Assets"
$tempDir = Join-Path $env:TEMP ("zaag-assets-" + [guid]::NewGuid().ToString("N"))
if (-not (Test-Path -LiteralPath $ZipPath)) { throw "ZIP not found: $ZipPath" }
New-Item -ItemType Directory -Force -Path $assetDir | Out-Null
New-Item -ItemType Directory -Force -Path $tempDir | Out-Null
try {
    Expand-Archive -LiteralPath (Resolve-Path $ZipPath) -DestinationPath $tempDir -Force
    $map = @{
        "00_cemetery_background.png" = "background.png"
        "01_zaag_loopa_logo.png" = "logo.png"
        "02_gravedigger_character.png" = "gravedigger.png"
        "05_ornamental_chain_trim.png" = "chain_trim.png"
        "30_skull_large.png" = "skull_large.png"
        "34_angel_statue_left.png" = "angel_left.png"
        "35_angel_statue_right.png" = "angel_right.png"
    }
    foreach ($sourceName in $map.Keys) {
        $source = Join-Path $tempDir $sourceName
        if (-not (Test-Path -LiteralPath $source)) { throw "Required PNG missing from ZIP: $sourceName" }
        Copy-Item -LiteralPath $source -Destination (Join-Path $assetDir $map[$sourceName]) -Force
    }
    Write-Host "ZAAG LOOPA artwork installed into Source/Assets." -ForegroundColor Green
    Write-Host "Reconfigure CMake and rebuild the VST3 to embed the artwork."
}
finally {
    Remove-Item -LiteralPath $tempDir -Recurse -Force -ErrorAction SilentlyContinue
}
