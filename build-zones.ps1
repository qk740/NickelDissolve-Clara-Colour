param([ValidateSet("docker","podman")][string]$Engine="docker")
$ErrorActionPreference="Stop"
$root=$PSScriptRoot
$build='set -eu
mkdir -p /work
cp -R /source/. /work/
cd /work
tc=/tc/arm-nickel-linux-gnueabihf
tools=$tc/arm-nickel-linux-gnueabihf/sysroot/usr/bin
make clean all strip koboroot CROSS_COMPILE=$tc/bin/arm-nickel-linux-gnueabihf- MOC=$tools/moc RCC=$tools/rcc VERSION=v0.7-zones11
tar tzf KoboRoot.tgz
cp KoboRoot.tgz /out/'
$out=Join-Path $root "artifacts"
New-Item -ItemType Directory -Force -Path $out | Out-Null
& $Engine run --rm --network=none --entrypoint sh -v "${root}:/source:ro" -v "${out}:/out" ghcr.io/pgaskin/nickeltc:1.0 -lc ($build.Replace("`r",""))
if($LASTEXITCODE){throw 'ARM build failed'}
Get-FileHash (Join-Path $out 'KoboRoot.tgz')
