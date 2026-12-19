param([Parameter(Mandatory=$true)][string]$HostExe)
$h=(Resolve-Path -LiteralPath $HostExe).Path
$repo=(Resolve-Path "$PSScriptRoot/..").Path
$a=$repo
$ErrorActionPreference="Stop"
$dir=Join-Path ([IO.Path]::GetTempPath()) ("test200-"+[guid]::NewGuid().ToString('N').Substring(0,7))
$exe=(Resolve-Path $h).Path
$asi=(Resolve-Path "$repo/build/SprintJumpMantle.asi").Path
foreach($kind in 'fresh','upgrade','custom','existing'){
 $base=Join-Path $dir $kind
 $pl=Join-Path $base plugins
 New-Item -Type Directory $pl | Out-Null
 Copy-Item $asi $pl
 $ini="$pl/SprintJumpMantle.ini"
 if($kind -eq 'upgrade' -or $kind -eq 'custom'){
   $old=Get-Content "$repo/tests/fixtures/v130.ini" -Raw
   if($kind -eq 'custom'){$old=$old.Replace('ToggleKey = 0x78','ToggleKey = 0x79').Replace('Weapons = 1','Weapons = 0').Replace('Gear = 1','Gear = 0').Replace('Notifications = 1','Notifications = 0')}
   Set-Content $ini $old -NoNewline -Encoding ascii
   $before=(Get-FileHash $ini).Hash
 }
 if($kind -eq 'existing'){
   (Get-Content "$a/SprintJumpMantle.ini" -Raw).Replace('Everywhere = 1','Everywhere = 0').Replace('LogRules = 1','LogRules = 0').Replace('NotificationSize = 1.00','NotificationSize = 1.50') | Set-Content $ini -Encoding ascii
   $before=(Get-FileHash $ini).Hash
 }
 for($i=0;$i -lt 2;$i++){
   & $exe "$pl/SprintJumpMantle.asi" | Out-Null
   if($LASTEXITCODE){throw "Host failed $kind"}
   $hash=(Get-FileHash $ini).Hash
   if($i -eq 1 -and $hash -ne $first){throw "second run altered INI"}
   $first=$hash
 }
 $cfg=Get-Content $ini -Raw
 $log=Get-Content "$pl/SprintJumpMantle.log" -Raw
 if($log -notmatch '2.0.0 reconstruction' -or $log -notmatch 'VISE shutdown'){throw 'plugin identity'}
 if($kind -eq 'upgrade' -or $kind -eq 'custom'){
    if((Get-FileHash "$base/SprintJumpMantle.ini.v130-before-200").Hash -ne $before){throw "backup failed"}
    if($cfg -notmatch 'Everywhere\s*=\s*1' -or $cfg -notmatch 'Missions\s*=\s*0' -or $cfg -notmatch 'WeaponSelection\s*=\s*1'){throw "migration failed"}
    if($kind -eq 'custom' -and ($log -notmatch 'toggle=0x79' -or $log -notmatch 'gear=0 weapons=0' -or $cfg -notmatch 'Notifications\s*=\s*0')){throw 'custom settings'}
 }
 if($kind -eq 'fresh' -and $cfg.Trim() -ne (Get-Content "$repo/SprintJumpMantle.ini" -Raw).Trim()){throw 'defaults differ'}
 if($kind -eq 'existing' -and ($hash -ne $before -or (Test-Path "$pl/SprintJumpMantle-rules.log"))){throw 'existing settings'}
 "$kind passed (two launches)"
}
$dir
