<#
.SYNOPSIS
Builds and tests a release of this repository with the game data, then pushes its tag: GitHub publishes it (docs/PUBLISHING.md).

.DESCRIPTION
The release is the commit that is checked out: its number is DW4_PC_RELEASE in CMakeLists.txt, its notes are
docs\changelog\<release>.txt. It goes to the GitHub repository of the remote `origin`, and the published game looks for its
updates there. Nothing leaves this PC before every check, test and the package are done and the question at the end is answered.

.EXAMPLE
powershell -ExecutionPolicy Bypass -File scripts\publish.ps1 -DryRun
Everything but the publishing; the package lies in dist\release\<release>.
#>
param(
    [switch]$DryRun,
    # The disc image the tests play (default: the only .iso, .gcm or .rvz in dist\DW4_PC). It is never packaged.
    [string]$GameData,
    # Publish without the question at the end.
    [switch]$Yes,
    [ValidateRange(1, 64)][int]$Jobs = 8,
    [ValidateRange(1, 64)][int]$TestJobs = 6
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
. (Join-Path $PSScriptRoot 'release_notes.ps1')
Set-Location -LiteralPath $root

function Invoke-Git {
    $output = & git @args
    if ($LASTEXITCODE -ne 0) { throw "git $($args -join ' ') failed." }
    return $output
}

# 1. What is released, and where to.
$cmake = [System.IO.File]::ReadAllText((Join-Path $root 'CMakeLists.txt'))
if ($cmake -notmatch '(?m)^set\(DW4_PC_RELEASE "(\d+\.\d+\.\d+)"\)') { throw 'CMakeLists.txt names no DW4_PC_RELEASE.' }
$release = $Matches[1]
$tag = "v$release"
$origin = [string](Invoke-Git config --get remote.origin.url)
if ($origin -notmatch '^(?:https://(?:[^/@]+@)?github\.com/|git@github\.com:|ssh://git@github\.com/)([A-Za-z0-9-]+/[A-Za-z0-9._-]+?)(?:\.git)?/?$') {
    throw "The remote origin is no GitHub repository: $origin"
}
$repository = $Matches[1]
if ($repository -eq 'Dekirai/DW4_PC') { throw 'The remote origin is still the original project, Dekirai/DW4_PC. Point it at your fork (docs/PUBLISHING.md).' }
$branch = [string](Invoke-Git branch --show-current)
if (-not $branch) { throw 'No branch is checked out.' }
$changes = @(Invoke-Git status --porcelain)
if ($changes.Count -gt 0) { throw "Commit or remove these first:`n$($changes -join "`n")" }
$commit = [string](Invoke-Git rev-parse HEAD)
$notesPath = Join-Path $root "docs\changelog\$release.txt"
if (-not (Test-Path -LiteralPath $notesPath)) { throw "The release notes are missing: docs\changelog\$release.txt" }
$notes = [System.IO.File]::ReadAllText($notesPath)
$notesProblem = Get-ChangelogHeadProblem $notes $release
if ($notesProblem) { throw "docs\changelog\$release.txt: $notesProblem" }
if (-not $GameData) {
    $discs = @(Get-ChildItem -Path (Join-Path $root 'dist\DW4_PC\*') -Include '*.iso', '*.gcm', '*.rvz' -File -ErrorAction SilentlyContinue)
    if ($discs.Count -ne 1) { throw 'Name the disc image for the tests: -GameData <file>.' }
    $GameData = $discs[0].FullName
}
if (-not (Test-Path -LiteralPath $GameData)) { throw "$GameData does not exist." }
Write-Host "DW4_PC $release, commit $($commit.Substring(0, 8)) on $branch, for $repository"

# 2. What publishing needs, asked before the long part.
$tagCommit = [string](Invoke-Git tag --list $tag '--format=%(if)%(*objectname)%(then)%(*objectname)%(else)%(objectname)%(end)')
if ($tagCommit -and $tagCommit -ne $commit) { throw "The tag $tag names another commit: raise DW4_PC_RELEASE in CMakeLists.txt." }
if (-not $DryRun) {
    if (-not (Get-Command gh -ErrorAction SilentlyContinue)) { throw 'GitHub CLI is missing: winget install GitHub.cli, then gh auth login.' }
    & gh auth status --hostname github.com
    if ($LASTEXITCODE -ne 0) { throw 'Log in first: gh auth login' }
    $visibility = [string](& gh repo view $repository --json visibility --jq .visibility)
    if ($LASTEXITCODE -ne 0) { throw "GitHub does not show $repository." }
    if ($visibility -ne 'PUBLIC') { throw "$repository is $visibility. The game's updater reads public releases only." }
    $published = @(& gh release list --repo $repository --limit 200 --json tagName --jq '.[].tagName')
    if ($LASTEXITCODE -ne 0) { throw 'GitHub does not list the releases.' }
    if ($published -contains $tag) { throw "$tag is on GitHub already: raise DW4_PC_RELEASE in CMakeLists.txt." }
    # (A tag from an earlier run that stopped may be there, for this commit only.)
    $remote = @(Invoke-Git ls-remote origin "refs/tags/$tag" "refs/tags/$tag^{}")
    if ($remote.Count -gt 0 -and ($remote[-1] -split '\s+')[0] -ne $commit) { throw "origin has a tag $tag for another commit: raise DW4_PC_RELEASE." }
}

# 3. Build and test.
& (Join-Path $PSScriptRoot 'build.ps1') -Jobs $Jobs -TestJobs $TestJobs -GameData $GameData

# 4. The package (without the online server's pins: it plays offline and over LAN).
$output = Join-Path $root "dist\release\$release"
& (Join-Path $PSScriptRoot 'package_windows.ps1') -Version $release -OutputDirectory $output -NoPins -Force -Jobs $Jobs -CMakeArgs "-DDW4_PC_REPOSITORY=$repository"
$zip = Join-Path $output "DW4_PC-$release-windows-x64.zip"
$notesOut = Join-Path $output "CHANGELOG_$release.txt"
[System.IO.File]::WriteAllText($notesOut, $notes, (New-Object System.Text.UTF8Encoding($false)))

# 5. The packaged program itself: it starts, says which release commit it is and plays the first steps.
$check = Join-Path $root 'build\Package\check'
if (Test-Path -LiteralPath $check) { Remove-Item -LiteralPath $check -Recurse -Force }
Expand-Archive -LiteralPath $zip -DestinationPath $check
$log = Join-Path $check 'start.txt'
$start = Start-Process -FilePath (Join-Path $check 'DW4_PC.exe') -WorkingDirectory $check -PassThru -WindowStyle Hidden -RedirectStandardOutput $log `
    -ArgumentList @('--data', "`"$GameData`"", '--smoke-test', '300', '--mute')
$null = $start.Handle # (keeps the exit code readable)
if (-not $start.WaitForExit(120000)) { $start.Kill(); throw 'The packaged game did not finish its first steps in two minutes.' }
$said = [System.IO.File]::ReadAllText($log)
if ($start.ExitCode -ne 0 -or $said -notmatch 'math self-test: passed') { throw "The packaged game failed its start (exit code $($start.ExitCode)), see $log" }
Write-Host 'The packaged game starts and plays.'
Remove-Item -LiteralPath $check -Recurse -Force

if ((Invoke-Git rev-parse HEAD) -ne $commit -or @(Invoke-Git status --porcelain).Count -gt 0) { throw 'The checkout changed during the run.' }
if ($DryRun) {
    Write-Host "Dry run: nothing was published. The package: $zip"
    return
}

# 6. Publish: the branch and the tag. The tag starts .github/workflows/release.yml, which builds the public code again and
# makes the release with these notes.
Write-Host "Ready to push $branch and $tag to $repository. GitHub then publishes the release $release."
if (-not $Yes -and (Read-Host 'Publish it for everyone? Type yes') -ne 'yes') {
    Write-Host "Not published. The package: $zip"
    return
}
if (-not $tagCommit) { Invoke-Git tag -a $tag -m "DW4_PC $release" $commit | Out-Null }
Invoke-Git push origin "HEAD:refs/heads/$branch" "refs/tags/$tag" | Out-Host
Write-Host "GitHub builds it now: https://github.com/$repository/actions"
Write-Host "Then it is here: https://github.com/$repository/releases/tag/$tag"
