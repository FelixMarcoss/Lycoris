# Compila e publica o Lycoris.exe (self-contained, 1 arquivo) em ..\Lycoris e gera dist\Lycoris_portatil.zip.
# O template\ DESTA pasta (codigo-fonte) vai embutido no .exe e e copiado para ..\Lycoris\template.
# tools\, env\ e work\ da pasta do programa nao sao tocados: este script so troca o .exe e o template.
$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot
$tplSrc = Join-Path $PSScriptRoot "template"
$exeDir = Join-Path (Split-Path $PSScriptRoot) "Lycoris"
if (-not (Test-Path (Join-Path $tplSrc "app"))) { throw "Falta template\ em $PSScriptRoot." }
New-Item -ItemType Directory -Force $exeDir | Out-Null

# template.zip embutido no .exe (extraido para template\ quando faltar)
New-Item -ItemType Directory -Force (Join-Path $PSScriptRoot "Resources") | Out-Null
$tz = Join-Path $PSScriptRoot "Resources\template.zip"
if (Test-Path $tz) { Remove-Item $tz -Force }
Add-Type -AssemblyName System.IO.Compression.FileSystem
[System.IO.Compression.ZipFile]::CreateFromDirectory($tplSrc, $tz, [System.IO.Compression.CompressionLevel]::Optimal, $false)

$tmp = Join-Path $env:TEMP "lycoris_publish"
if (Test-Path $tmp) { Remove-Item $tmp -Recurse -Force }

dotnet publish Lycoris.csproj -c Release -r win-x64 --self-contained true `
    -p:PublishSingleFile=true -p:IncludeNativeLibrariesForSelfExtract=true -p:EnableCompressionInSingleFile=true `
    -p:DebugType=None -p:DebugSymbols=false -o $tmp
if ($LASTEXITCODE -ne 0) { throw "dotnet publish falhou (exit $LASTEXITCODE)" }

Copy-Item (Join-Path $tmp "Lycoris.exe") $exeDir -Force
$tplDst = Join-Path $exeDir "template"
if (Test-Path $tplDst) { Remove-Item $tplDst -Recurse -Force }
Copy-Item $tplSrc $tplDst -Recurse
New-Item -ItemType Directory -Force (Join-Path $exeDir "work") | Out-Null
Remove-Item $tmp -Recurse -Force
Remove-Item (Join-Path $PSScriptRoot "Resources") -Recurse -Force -ErrorAction SilentlyContinue
Remove-Item (Join-Path $PSScriptRoot "bin"), (Join-Path $PSScriptRoot "obj") -Recurse -Force -ErrorAction SilentlyContinue

# zip portatil: so o .exe (template e ferramentas ele extrai/baixa sozinho)
$dist = Join-Path $PSScriptRoot "dist"
New-Item -ItemType Directory -Force $dist | Out-Null
$zip = Join-Path $dist "Lycoris_portatil.zip"
if (Test-Path $zip) { Remove-Item $zip -Force }
Compress-Archive -Path (Join-Path $exeDir "Lycoris.exe") -DestinationPath $zip -CompressionLevel Optimal
"exe -> {0}`nzip -> {1} ({2:N1} MB)" -f $exeDir, $zip, ((Get-Item $zip).Length / 1MB)
