# Generate a legacy save from the actual v0.3.0 test route, without opening
# a player's files, checking out a different branch or starting either game.
[CmdletBinding()]
param([Parameter(Mandatory)][string]$Output)
$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent $PSScriptRoot
$Revision = 'f052415ae1458c8ff50475d2276d8d91849bab96'
& git -C $Root cat-file -e "$Revision^{commit}"
if ($LASTEXITCODE) { throw 'The v0.3.0 commit is unavailable. Use a clone containing the v0.3.0 history.' }
$Full = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Output)
if (Test-Path -LiteralPath $Full) { throw 'Use a new isolated directory for the old build.' }
$Work = (New-Item -ItemType Directory -Path $Full).FullName
$Archive = Join-Path $Work 'source.zip'
$Source = Join-Path $Work 'original'
& git -C $Root -c core.autocrlf=false archive --format=zip -o $Archive $Revision -- Source/RPG tests Tools/CheckVoyage.cmd Tools/Preview
if ($LASTEXITCODE) { throw 'Cannot export v0.3.0 sources.' }
[IO.Compression.ZipFile]::ExtractToDirectory($Archive,$Source)

# Add one output after passing all eight seas and the crowned king. The
# original assertions, gameplay code and victory conditions are unchanged.
$Crossing = Join-Path $Source 'tests\Crossing.inl'
$File = [IO.File]::ReadAllText($Crossing)
$Match = '        Game winner;'
if ([Regex]::Matches($File,[Regex]::Escape($Match)).Count -ne 1) { throw 'Missing victory check.' }
$Write = '        std::ofstream("victory.test",std::ios::binary)<<g.serialize();'
[IO.File]::WriteAllText($Crossing,$File.Replace($Match,$Write+[Environment]::NewLine+$Match),[Text.UTF8Encoding]::new($false))
& (Join-Path $Source 'Tools\CheckVoyage.cmd') all 60
if ($LASTEXITCODE) { throw "Legacy regression failed $LASTEXITCODE" }
$InputFile = Join-Path $Source 'victory.test'
if (![IO.File]::ReadAllText($InputFile).StartsWith('ASH5 1 3 ')) { throw 'Not the expected legacy format.' }
$Fixture = Join-Path $Work 'victory.test'
[IO.File]::Copy($InputFile,$Fixture,$false)
Write-Output "Created isolated legacy fixture $Fixture"
