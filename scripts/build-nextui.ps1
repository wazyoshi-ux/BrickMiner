$ErrorActionPreference = 'Stop'
$Root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
if (-not (Get-Command docker -ErrorAction SilentlyContinue)) { throw 'Install and start Docker Desktop first.' }
$Image = 'ghcr.io/loveretro/tg5040-toolchain:latest'
docker pull $Image
if ($LASTEXITCODE -ne 0) { throw 'Toolchain download failed.' }
docker run --rm -v "${Root}:/root/workspace/game" -w /root/workspace/game $Image make handheld
if ($LASTEXITCODE -ne 0) { throw 'Cross compilation failed.' }
Write-Host "Pak: $Root\build\Brick Miner.pak"
