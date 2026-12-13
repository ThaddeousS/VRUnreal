# Creates VRUnreal.uproject from Epic's VR template, then builds the test level.
# Safe to rerun: an existing project or test level is never overwritten.
param([string]$EnginePath)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$project = Join-Path $root 'VRUnreal.uproject'

# 1. Find the newest UE5: the launcher's list first, then the usual folders
if (-not $EnginePath) {
    $found = @()
    $dat = "$env:ProgramData\Epic\UnrealEngineLauncher\LauncherInstalled.dat"
    if (Test-Path $dat) {
        $found += (Get-Content $dat -Raw | ConvertFrom-Json).InstallationList |
            Where-Object { $_.AppName -match '^UE_5\.\d+$' } | ForEach-Object { $_.InstallLocation }
    }
    foreach ($dir in "$env:USERPROFILE\Epic Games", "$env:ProgramFiles\Epic Games", 'D:\Epic Games') {
        $found += Get-ChildItem "$dir\UE_5.*" -Directory -ErrorAction SilentlyContinue | ForEach-Object { $_.FullName }
    }
    $EnginePath = $found | Where-Object { Test-Path "$_\Engine\Build\Build.version" } |
        Sort-Object { (Get-Content "$_\Engine\Build\Build.version" -Raw | ConvertFrom-Json).MinorVersion } -Descending |
        Select-Object -First 1
    if (-not $EnginePath) { throw 'No UE5 install found. Install it from the Epic launcher, or pass -EnginePath.' }
}
$editor = Join-Path $EnginePath 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
if (-not (Test-Path $editor)) { throw "Editor not found (is the install finished?): $editor" }
Write-Host "Engine: $EnginePath"

# 2. Create the project from the VR template
if (Test-Path $project) {
    Write-Host 'Project already exists; keeping it.'
} else {
    $template = Join-Path $EnginePath 'Templates\TP_VirtualRealityBP'
    if (-not (Test-Path $template)) { throw "VR template not found: $template (enable 'Templates and Feature Packs' in the engine install options)" }
    foreach ($dir in 'Config', 'Content') {
        if (Test-Path "$root\$dir") { throw "$dir already exists without a project file; move it away first." }
    }
    Copy-Item "$template\Config" $root -Recurse
    # Since 5.9 the template has no content of its own, only shared packs
    if (Test-Path "$template\Content") { Copy-Item "$template\Content" $root -Recurse }

    # Templates pull some content from shared packs, listed in TemplateDefs.ini
    $defs = "$root\Config\TemplateDefs.ini"
    if (Test-Path $defs) {
        foreach ($m in [regex]::Matches((Get-Content $defs -Raw), 'MountName\s*=\s*"([^"]+)"')) {
            $name = $m.Groups[1].Value
            $pack = Get-ChildItem "$EnginePath\Templates\TemplateResources\*\$name\Content" -Directory |
                Sort-Object { $_.FullName -notmatch '\\Standard\\' } | Select-Object -First 1
            if (-not $pack) { throw "Shared content pack not found: $name" }
            New-Item -ItemType Directory -Force "$root\Content\$name" | Out-Null
            Copy-Item "$($pack.FullName)\*" "$root\Content\$name" -Recurse -Force
        }
        Remove-Item $defs
        if (Test-Path "$root\Config\config.ini") { Remove-Item "$root\Config\config.ini" }
    }

    # Project file is written last, so a failed copy is not mistaken for a finished one
    $source = Get-ChildItem "$template\*.uproject" | Select-Object -First 1
    $json = Get-Content $source.FullName -Raw | ConvertFrom-Json
    $plugins = @($json.Plugins | Where-Object { $_ -and $_.Name -notin 'PythonScriptPlugin', 'EditorScriptingUtilities' })
    foreach ($name in 'PythonScriptPlugin', 'EditorScriptingUtilities') {
        $plugins += [pscustomobject]@{ Name = $name; Enabled = $true }
    }
    $json | Add-Member -NotePropertyName Plugins -NotePropertyValue $plugins -Force
    if (Test-Path "$root\Source") {
        $json | Add-Member -NotePropertyName Modules -NotePropertyValue @([pscustomobject]@{ Name = 'VRUnreal'; Type = 'Runtime'; LoadingPhase = 'Default' }) -Force
    }
    $version = Get-Content "$EnginePath\Engine\Build\Build.version" -Raw | ConvertFrom-Json
    $json.EngineAssociation = "$($version.MajorVersion).$($version.MinorVersion)"
    [IO.File]::WriteAllText($project, ($json | ConvertTo-Json -Depth 10))
    Write-Host "Created $project"
}

# 3. Compile the C++ module (game mode with desktop fallback)
if (Test-Path "$root\Source") {
    Write-Host 'Compiling C++...'
    & "$EnginePath\Engine\Build\BatchFiles\Build.bat" VRUnrealEditor Win64 Development "-Project=$project" -WaitMutex | Out-Host
    if ($LASTEXITCODE -ne 0) { throw 'C++ build failed (see output above).' }
}

# 4. Build the test level
$marker = Join-Path $root 'Saved\TestLevelBuilt.txt'
if (Test-Path $marker) { Remove-Item $marker }
$python = (Join-Path $PSScriptRoot 'build_test_level.py') -replace '\\', '/'
Write-Host 'Building test level (the first run compiles shaders and can take a while)...'
& $editor $project "-ExecutePythonScript=$python" -unattended -nosplash -nohmd -stdout | Out-Host
if (-not (Test-Path $marker)) { throw "Test level was not built. See $root\Saved\Logs\VRUnreal.log" }

# 5. Open it by default
$ini = Join-Path $root 'Config\DefaultEngine.ini'
$map = '/Game/Maps/VRTestLevel.VRTestLevel'
$text = [IO.File]::ReadAllText($ini)
foreach ($key in 'EditorStartupMap', 'GameDefaultMap') {
    if ($text -match "(?m)^$key=") { $text = $text -replace "(?m)^$key=[^\r\n]*", "$key=$map" }
    else { $text += "`r`n[/Script/EngineSettings.GameMapsSettings]`r`n$key=$map`r`n" }
}
[IO.File]::WriteAllText($ini, $text)
Write-Host "Done. Open $project, then choose Play > VR Preview."
