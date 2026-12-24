<#
Edition:
##  24/12/2026 by Tsukini

File Name:
##  smoke.ps1

File Description:
##  Test of the setup on a real Windows (CI only: it installs and removes): a folder with other files refused, silent
##  install, PATH, --version, --help, a vault in a folder with a space and an accent, the MCP server, the window,
##  silent uninstall, nothing left of the program, the files of others kept
#>
[CmdletBinding()]
param([Parameter(Mandatory = $true)][string]$Setup)
$ErrorActionPreference = "Stop"

$folder = Join-Path $env:ProgramFiles "xsynapse"
$exe = Join-Path $folder "xsynapse.exe"
$menu = Join-Path $env:ProgramData "Microsoft\Windows\Start Menu\Programs\xsynapse"
$keys = "HKLM:\Software\Microsoft\Windows\CurrentVersion\Uninstall\xsynapse", "HKLM:\Software\xsynapse"
$vault = Join-Path $env:RUNNER_TEMP "smoke vault $([char]0xE9)"

function InPath {
    return ([Environment]::GetEnvironmentVariable("Path", "Machine") -split ";") -contains $folder
}

function Run([string[]]$Arguments) {
    $output = & $exe @Arguments
    if ($LASTEXITCODE -ne 0) { throw "xsynapse $Arguments failed ($LASTEXITCODE): $output" }
    return $output -join "`n"
}

# A folder holding something else is refused and left as it is (/D= comes last and is never quoted)
$foreign = Join-Path $env:RUNNER_TEMP "foreign folder"
New-Item -ItemType Directory -Force -Path $foreign | Out-Null
Set-Content -Path (Join-Path $foreign "keep.txt") -Value "not of xsynapse"
$refused = Start-Process -FilePath $Setup -ArgumentList "/S /D=$foreign" -Wait -PassThru
if ($refused.ExitCode -ne 2) { throw "a folder with other files is accepted ($($refused.ExitCode))" }
$content = @(Get-ChildItem -Force -Path $foreign).Name -join ", "
if ($content -ne "keep.txt") { throw "the refused setup changed the folder: $content" }

$install = Start-Process -FilePath $Setup -ArgumentList "/S" -Wait -PassThru
if ($install.ExitCode -ne 0) { throw "the setup failed ($($install.ExitCode))" }
if (-not (Test-Path $exe)) { throw "not installed: $exe" }
if (-not (InPath)) { throw "the folder is not in the PATH: $folder" }
Run "--version"
Run "--help" | Out-Null

# The core: a note written then found
Run "vault", "add", "smoke", $vault
Run "write", "# Smoke test`n== fact`nanswer: forty two"
$found = Run "find", "forty"
if ($found -notmatch "Smoke test") { throw "the note is not found: $found" }

$hello = '{"jsonrpc":"2.0","id":1,"method":"initialize","params":{"protocolVersion":"2025-06-18","capabilities":{},"clientInfo":{"name":"smoke","version":"1"}}}'
$answer = $hello | & $exe mcp
if ($LASTEXITCODE -ne 0 -or "$answer" -notmatch "serverInfo") { throw "the MCP server did not answer: $answer" }

# The window: still there after a few seconds (a missing dll or plugin ends it at once)
$window = Start-Process -FilePath $exe -ArgumentList "gui" -PassThru
Start-Sleep -Seconds 8
if ($window.HasExited) { throw "the window closed by itself ($($window.ExitCode))" }
Stop-Process -Id $window.Id -Force
$window.WaitForExit()

# A file added by the user in the folder of the program stays
Set-Content -Path (Join-Path $folder "keep.txt") -Value "not of xsynapse"

# The uninstaller runs from a copy of itself and returns at once: its last key is waited for
Start-Process -FilePath (Join-Path $folder "uninstall.exe") -ArgumentList "/S" -Wait
for ($i = 0; $i -lt 60 -and (Test-Path $keys[-1]); ++$i) { Start-Sleep -Seconds 1 }
$left = @($menu) + $keys | Where-Object { Test-Path $_ }
if ($left) { throw "left after the uninstall: $($left -join ', ')" }
$content = @(Get-ChildItem -Force -Path $folder).Name -join ", "
if ($content -ne "keep.txt") { throw "in the folder after the uninstall: $content" }
if (InPath) { throw "still in the PATH: $folder" }
if (-not (Test-Path $vault)) { throw "the uninstall removed the vault" }
Write-Host "setup ok: refusal, install, run, uninstall"
exit 0
