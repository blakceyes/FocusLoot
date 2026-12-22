#requires -Version 7.2
[CmdletBinding()]
param([string]$ViceHookSdk = $env:VICEHOOK_SDK)

$ErrorActionPreference = 'Stop'
if (!$ViceHookSdk) { $ViceHookSdk = Join-Path $PSScriptRoot 'SDK' }
$inc = Join-Path $ViceHookSdk 'inc'
$lib = Join-Path $ViceHookSdk 'lib\ViceHook.lib'
foreach ($file in "$inc\main.h", "$inc\nativecaller.h", "$inc\types.h", $lib) {
    if (!(Test-Path -LiteralPath $file -PathType Leaf)) {
        throw "Missing $file. Pass -ViceHookSdk with the path to a ViceHook SDK directory (0.14.2 or 0.29.2)."
    }
}
$src = Join-Path $PSScriptRoot 'src'
$out = Join-Path $PSScriptRoot 'build'
New-Item -ItemType Directory -Path $out -Force | Out-Null
$flags = @('-std=c++17','-O2','-static','-Wall','-Wextra','-Werror','-Wno-class-memaccess',
    '-finput-charset=UTF-8','-fexec-charset=UTF-8','-DNDEBUG','-s','-Wl,--no-insert-timestamp',
    '-I',$inc,'-I',$src)
foreach ($suite in 'test','routing_test','hud_test','menu_test','layers_test','hotkey_test','wall_test') {
    g++.exe @flags "$PSScriptRoot\tests\$suite.cpp" -o "$out\$suite.exe"
    if ($LASTEXITCODE) { throw "Compilation failed for $suite" }
    & "$out\$suite.exe"
    if ($LASTEXITCODE) { throw "Failed tests in $suite" }
}
$plugin = Join-Path $out 'FocusLoot.asi'
# Keep the preferred image base of the original 3.1 build across checkout paths.
g++.exe @flags -shared "$src\FocusLoot.cpp" $lib '-Wl,--image-base,0x68940000' -o $plugin
if ($LASTEXITCODE) { throw 'FocusLoot compilation failed.' }
Get-FileHash -LiteralPath $plugin -Algorithm SHA256 | Format-List
