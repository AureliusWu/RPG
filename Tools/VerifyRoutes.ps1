# Run after CheckVoyage.cmd. Each invocation creates a new, isolated results directory.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Results,
    [switch]$Record,
    [switch]$Extra
)
$ErrorActionPreference = 'Stop'
$Repo = Split-Path -Parent $PSScriptRoot
$Tool = (Resolve-Path -LiteralPath (Join-Path $Repo 'Intermediate\Voyage\routecheck.exe')).Path
if (Test-Path -LiteralPath $Results) { throw 'Choose a fresh results directory.' }
$Results = (New-Item -ItemType Directory -Path $Results).FullName
$Steps = [ordered]@{
    'main' = 'main 60 bells'
    'study' = 'main 60 bells study'
    'all' = 'all 60 bells lights vigil'
    'alt' = 'all 60 bells alternate lights vigil'
    'short' = 'all 60 bells lights'
    'relay' = 'all 60 bells lights school relay vigil'
    'home' = 'all 60 bells lights school relay vigil home'
    'home-alt' = 'all 60 bells alternate lights home'
    'emergency' = 'all 60 bells lights relay vigil emergency pace 150'
    'borrow' = 'all 60 bells lights vigil home school relay trymasks'
    'echoes' = 'all 60 bells alternate lights vigil masks'
    'dream' = 'all 60 bells lights vigil home school relay trymasks dream pictures'
    'legacy-dream' = 'all 60 bells resume dream home relay masks'
    'rain' = 'all 60 bells alternate lights nightplus masks waking pictures'
    'skill' = 'main 60 bells dream'
    'alternate-dream' = 'main 60 bells alternate dream'
    'borrow-reload' = 'all 60 bells resume masks'
    'storm' = 'all 60 bells lights nightplus'
    'long' = 'all 60 bells'
    'school' = 'main 60 bells lights school'
    'legacy' = 'all 60 bells legacy'
    'reload' = 'all 60 bells resume'
    'alternate' = 'main 60 bells alternate'
    'slow' = 'main 30 bells'
    'fast' = 'all 144 bells lights'
    'fps120' = 'main 120 bells'
    'jitter' = 'all 60 bells jitter'
    'gentle' = 'all 60 bells lights gentle'
    'pause150' = 'all 60 bells pace 150'
    'hammer' = 'all 60 bells hammer'
    'twins' = 'all 60 bells twins'
}
foreach ($i in 0..4) { $Steps["arm$i"] = "main 60 bells arm $i" }
if ($Extra) {
    foreach ($hz in 30,60,144) {
        $Steps["vigil-$hz"] = "main $hz bells lights vigil"
        $Steps["relay-$hz"] = "main $hz bells school relay jitter"
        $Steps["home-$hz"] = "all $hz bells lights relay jitter home"
        $Steps["dream-$hz"] = "all $hz bells lights jitter dream masks pictures"
        $Steps["borrow-$hz"] = "all $hz bells lights jitter masks"
        $Steps["storm-$hz"] = "all $hz bells lights jitter nightplus"
        $Steps["school-$hz"] = "main $hz bells school jitter"
        $Steps["all-$hz"] = "all $hz bells lights jitter"
        $Steps["alt-$hz"] = "all $hz bells lights alternate"
        $Steps["resume-$hz"] = "all $hz bells lights resume"
        $Steps["legacy-$hz"] = "all $hz bells legacy alternate"
    }
}
$Summary = [System.Collections.Generic.List[object]]::new()
function Invoke-RouteCheck {
    param([string]$Name, [string[]]$Options)
    $Output = Join-Path $Results "$Name.log"
    & $Tool @Options *> $Output
    $Code = $LASTEXITCODE
    if ($Code) { Get-Content -LiteralPath $Output -Tail 15; throw "$Name failed with exit $Code" }
    $Lines = Get-Content -LiteralPath $Output
    $Notes = $Lines | Where-Object {$_ -match '^(?: *ENDING|BELLS total|REWIND |RAIL |SHIPS |VAULTS |LAMPS |RELAY |HOUSE |VIGIL |OLD DREAMS |MASK |Verified .+ frames)'}
    $Summary.Add([pscustomobject]@{Case=$Name; Controls=$Options -join ' '; Exit=$Code; Result=$Notes -join ' | '})
    $Summary | ConvertTo-Csv | Where-Object {$_ -notlike '#TYPE *'} | Set-Content -LiteralPath (Join-Path $Results 'checks.csv') -Encoding UTF8
    Write-Output ("PASS {0,-13} {1}" -f $Name, ($Notes | Where-Object {$_ -like 'BELLS total*'}))
}
Invoke-RouteCheck -Name 'disk' -Options @('disk', (Join-Path $Results 'slots'))
& $Tool balance | Set-Content -LiteralPath (Join-Path $Results 'balance.csv') -Encoding Ascii
if ($LASTEXITCODE) { throw 'Comparison fixture failed' }
$Fights = Import-Csv -LiteralPath (Join-Path $Results 'balance.csv')
if ($Fights.Count -ne 980) { throw 'Incomplete comparison set' }
if($Extra){
    & $Tool pairs | Set-Content -LiteralPath (Join-Path $Results 'pairs.csv') -Encoding Ascii
    if ($LASTEXITCODE) { throw 'Paired comparison fixture failed' }
    if ((Import-Csv -LiteralPath (Join-Path $Results 'pairs.csv')).Count -ne 3920) { throw 'Incomplete paired comparison' }
    & $Tool aspects | Set-Content -LiteralPath (Join-Path $Results 'aspects.csv') -Encoding Ascii
    if ($LASTEXITCODE -or (Import-Csv -LiteralPath (Join-Path $Results 'aspects.csv')).Count -ne 7840) { throw 'Incomplete shape comparison' }
}
foreach ($Name in $Steps.Keys) {
    $Options = $Steps[$Name].Split(' ')
    if ($Record -and $Name -in 'main','study','all','long','alt','school','short','storm','relay','home','emergency','borrow','echoes','dream','rain','skill') {
        $Options += @('record', (Join-Path $Results "$Name.replay"))
    }
    Invoke-RouteCheck -Name $Name -Options $Options
}
Write-Output ("Verified {0} routes, disk recovery and {1} boss fixtures." -f $Steps.Count,$Fights.Count)
