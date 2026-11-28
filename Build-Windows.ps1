param([string]$Workspace = "")
$ErrorActionPreference = "Stop"
$root = $PSScriptRoot
if (!$Workspace) { $Workspace = Join-Path $root "_build" }
$template = Join-Path $Workspace "union-plugin-template"
$templateCommit = "42a8a0cb61a5390696cdbcfe1a918c9e1b25b6f8"
$build = Join-Path $Workspace "compiled"
$release = Join-Path $root "release"
$project = "G2NR_GD3D11ExitFix"
New-Item -ItemType Directory -Force -Path $Workspace, $release | Out-Null

function Check($Message) {
    if ($LASTEXITCODE -ne 0) { throw "$Message (exit code $LASTEXITCODE)" }
}

if (!(Test-Path (Join-Path $template ".git"))) {
    git clone --no-checkout --depth 1 https://github.com/Patrix9999/union-plugin-template.git $template
    Check "Could not fetch the Union template"
}
git -C $template cat-file -e "$templateCommit^{commit}" 2>$null
if ($LASTEXITCODE -ne 0) {
    git -C $template fetch --depth 1 origin $templateCommit
    Check "Could not fetch the pinned template version"
}
git -C $template checkout --detach --force $templateCommit
Check "Could not check out the pinned template version"
git -C $template submodule update --init --recursive
Check "Could not fetch Union dependencies"

Copy-Item (Join-Path $root "src/Plugin.ipp") (Join-Path $template "src/Plugin.ipp") -Force
Copy-Item (Join-Path $root "src/exit_patch.hpp") (Join-Path $template "src/exit_patch.hpp") -Force

$cmake = Join-Path $template "CMakeLists.txt"
$body = [IO.File]::ReadAllText($cmake)
if (!$body.Contains("project(UnionPlugin") -or !$body.Contains("set(GENERATE_UNION_API_DLL ON)")) {
    throw "Unexpected Union template options"
}
$body = $body.Replace("project(UnionPlugin", "project($project")
$body = $body.Replace("set(GENERATE_UNION_API_DLL ON)", "set(GENERATE_UNION_API_DLL OFF)")
[IO.File]::WriteAllText($cmake, $body)

$vdfScript = Join-Path $template "vdf/build.vm"
$scriptBody = [IO.File]::ReadAllText($vdfScript)
[IO.File]::WriteAllText($vdfScript, ($scriptBody -replace '(?m)^Comment=[^\r\n]*', 'Comment='))

cmake -S $template -B $build -G "Visual Studio 17 2022" -A Win32 '-DGOTHIC_API_G2A=ON' '-DPROJECT_VERSION:STRING=0.1.0.0'
Check "CMake configure failed"
cmake --build $build --config Release --parallel 2
Check "Plugin or VDF build failed"

$vdf = Join-Path $build "vdf/$project.vdf"
if (!(Test-Path $vdf)) { throw "Missing $vdf" }
$bytes = [IO.File]::ReadAllBytes($vdf)
if ($bytes.Length -lt 272 -or [Text.Encoding]::ASCII.GetString($bytes, 0, 256).Trim([char[]]@(0, 26, 32)).Length) {
    throw "The VDF comment field must be empty"
}
$dlls = @(Get-ChildItem (Join-Path $build "vdf/System/Autorun") -Filter "*.dll")
if ($dlls.Count -ne 1 -or $dlls[0].Name -ne "$project.dll") {
    throw "The VDF must contain only the exit fix DLL"
}
Copy-Item $vdf (Join-Path $release "$project.vdf") -Force
