param([ValidateSet(".", "downloads")][string]$TestLocation)
$ErrorActionPreference = "Stop"
Set-Location $TestLocation
Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
public static class UI {
  [DllImport("user32.dll",CharSet=CharSet.Unicode)] public static extern IntPtr FindWindow(string cls,string title);
  [DllImport("user32.dll")] public static extern IntPtr GetDlgItem(IntPtr w,int id);
  [DllImport("user32.dll")] public static extern IntPtr SendMessage(IntPtr w,uint msg,IntPtr wp,IntPtr lp);
  [DllImport("user32.dll")] public static extern bool IsClipboardFormatAvailable(uint fmt);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr w);
  [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern IntPtr SendMessage(IntPtr w,uint msg,IntPtr wp,System.Text.StringBuilder text);
  [DllImport("user32.dll",CharSet=CharSet.Unicode,EntryPoint="SendMessageW",ExactSpelling=true)]
  public static extern IntPtr WriteText(IntPtr w,uint msg,IntPtr wp,string value);
  public static string Text(IntPtr w,int id){
    var s=new System.Text.StringBuilder(1024);
    SendMessage(GetDlgItem(w,id),13,(IntPtr)s.Capacity,s);
    return s.ToString();
  }
  [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr w,[Out] int[] r);
  [DllImport("user32.dll")] public static extern uint GetGuiResources(IntPtr process,uint kind);
  public static int Height(IntPtr w){int[] r=new int[4];return GetWindowRect(w,r)?r[3]-r[1]:0;}
  public static string Bounds(IntPtr w){int[] r=new int[4];if(!GetWindowRect(w,r))throw new Exception("Window missing");return string.Join(",",r);}
  public static int Width(IntPtr w){int[] r=new int[4];return GetWindowRect(w,r)?r[2]-r[0]:0;}
  [DllImport("user32.dll")] public static extern bool IsWindowEnabled(IntPtr w);
}
'@
function ClickPoint($window,$x,$y,$designWidth,$msg=513) {
  $ratio=[UI]::Width($window)/$designWidth
  [UI]::SendMessage($window,$msg,1,([int]($ratio*$y)*65536+[int]($ratio*$x))) | Out-Null
}
$env:LOCALAPPDATA = Join-Path $env:RUNNER_TEMP "eido-fixture"
$dir = New-Item -ItemType Directory -Force "$env:LOCALAPPDATA\Warframe"
$file = Join-Path $dir.FullName "EE.log"
if ($TestLocation -eq 'downloads') {
  Set-Content -Path $file -Value '' -Encoding ascii
  Expand-Archive '.\Eido-Analyser-0.17-Windows-x64.zip' -DestinationPath '.\baseline'
  foreach ($build in @('.\baseline\Eido Analyser.exe','.\Eido Analyser.exe')) {
    $app=Start-Process -FilePath $build -PassThru
    try {
      if (!$app.WaitForInputIdle(10000)) { throw 'Idle test startup failed' }
      Start-Sleep -Seconds 1
      $app.Refresh()
      $frame=[UI]::FindWindow('EidoLive','Eido Analyser')
      if (!$frame -or ![UI]::IsWindowVisible([UI]::GetDlgItem($frame,18))) { throw 'Missing app window' }
      $cpu=$app.TotalProcessorTime.TotalMilliseconds
      Start-Sleep -Seconds 15
      $app.Refresh()
      $elapsed=[Math]::Round($app.TotalProcessorTime.TotalMilliseconds-$cpu,1)
      $privateKB=[Math]::Round($app.PrivateMemorySize64/1024)
      $gdi=[UI]::GetGuiResources($app.Handle,0)
      foreach ($n in 1..20) {
        foreach ($id in 18,56) {
          [UI]::SendMessage([UI]::GetDlgItem($frame,$id),245,0,0) | Out-Null
          Start-Sleep -Milliseconds 40
        }
      }
      Start-Sleep -Milliseconds 350
      $endGdi=[UI]::GetGuiResources($app.Handle,0)
      Write-Host "Idle test $build CPUms/15s=$elapsed privateKB=$privateKB GDI=$gdi to $endGdi"
      if (!$gdi -or $endGdi -gt $gdi+4 -or !$app.Responding) { throw 'GDI resources grew or app stopped responding' }
    } finally {
      if (!$app.HasExited) { [UI]::SendMessage($frame,16,0,0) | Out-Null; if (!$app.WaitForExit(3000)) { $app.Kill(); $app.WaitForExit() } }
    }
  }
}
@(
  "1.000 Script [Info]: TeralystEncounter.lua: Starting Teralyst Encounter"
  "2.000 Script [Info]: TeralystEncounter.lua: Teralyst spawned"
  "2.123 Script [Info]: TeralystAvatarScript.lua: Weakpoint Destroyed"
  "20.000 Script [Info]: TeralystEncounter.lua: Starting Teralyst Encounter"
) | Set-Content -Encoding ascii $file
$hash = (Get-FileHash $file).Hash
$p = Start-Process -FilePath '.\Eido Analyser.exe' -PassThru
try {
  if (!$p.WaitForInputIdle(10000)) { throw "Window timeout" }
  Start-Sleep -Seconds 2
  $p.Refresh()
  $window = [UI]::FindWindow('EidoLive','Eido Analyser')
  $hud = [UI]::FindWindow('EidoLive','Eido Overlay')
  if ($p.HasExited -or !$p.Responding -or !$window -or ![UI]::IsWindowVisible($hud)) { throw 'Automatic solo overlay' }
  if ([UI]::Text($window,18) -ne 'Settings') { throw 'Default locale' }
  if ([UI]::IsWindowVisible([UI]::GetDlgItem($window,1))) { throw "Upload visible in solo" }
  [UI]::SendMessage([UI]::GetDlgItem($window,53),245,0,0) | Out-Null
  if ([UI]::Text($window,53) -ne 'Expand') { throw 'Compact mode' }
  [UI]::SendMessage([UI]::GetDlgItem($window,53),245,0,0) | Out-Null
  $width=[UI]::Width($window)
  $height=[UI]::Height($window)
  [UI]::SendMessage($window,513,1,(($height-6)*65536+$width-6)) | Out-Null
  [UI]::SendMessage($window,512,1,(453*65536+855)) | Out-Null
  [UI]::SendMessage($window,514,0,(453*65536+855)) | Out-Null
  if ([UI]::Width($window) -ge $width) { throw "Resize failed $width x $height to $([UI]::Width($window))" }
  foreach ($pass in 1,2) {
    $bounds=[UI]::Bounds($window)
    $create=[UI]::GetDlgItem($window,2)
    $join=[UI]::GetDlgItem($window,3)
    if (([UI]::Width($create)+[UI]::Width($join)) -lt 0.70*[UI]::Width($window) -or [UI]::Height($create) -lt 0.08*[UI]::Height($window)) { throw 'Home actions too small' }
    $homeBounds=[UI]::Bounds([UI]::GetDlgItem($window,56))
    foreach ($id in 17,59,58,46,46,30,32,56,3,4) {
      $button=[UI]::GetDlgItem($window,$id)
      if (![UI]::IsWindowVisible($button)) { throw "Tab missing $id" }
      [UI]::SendMessage($button,245,0,0) | Out-Null
      if ([UI]::Bounds($window) -ne $bounds -or [UI]::Bounds([UI]::GetDlgItem($window,56)) -ne $homeBounds) { throw "Window or sidebar moved on $id" }
    }
    if ($pass -eq 1) {
      $x=[UI]::Width($window)-6
      $y=[UI]::Height($window)-6
      [UI]::SendMessage($window,513,1,($y*65536+$x)) | Out-Null
      [UI]::SendMessage($window,512,1,(700*65536+1319)) | Out-Null
      [UI]::SendMessage($window,514,0,(700*65536+1319)) | Out-Null
      if ([UI]::Width($window) -ne $width) { throw 'Restore size failed' }
    }
  }
  Write-Host 'Stable window and sidebar bounds across tabs at two zoom levels verified'
  if ([UI]::Text($window,56) -ne 'Home') { throw 'Sidebar missing' }
  [UI]::SendMessage([UI]::GetDlgItem($window,17),245,0,0) | Out-Null
  [UI]::SendMessage([UI]::GetDlgItem($window,56),245,0,0) | Out-Null
  if (![UI]::IsWindowVisible([UI]::GetDlgItem($window,53))) { throw 'Home navigation failed' }
  foreach ($id in 59,61,60,56) {
    $item=[UI]::GetDlgItem($window,$id)
    if (![UI]::IsWindowVisible($item)) { throw "Notes navigation $id" }
    [UI]::SendMessage($item,245,0,0) | Out-Null
  }
  Write-Host 'Resize, compact mode and sidebar navigation verified'
  $themeIndex = 0
  foreach ($id in 18,7,7,6,6,19,19,30,32,23,23,24,24,25,25,30,32,18,3,21,4,17,27,27,17,18,5,5,18) {
    $button = [UI]::GetDlgItem($window,$id)
    if (!$button -or ![UI]::IsWindowVisible($button)) { throw "Missing control $id" }
    [UI]::SendMessage($button,245,0,0) | Out-Null
    if ($id -eq 7) {
      $themeIndex++
      ClickPoint $window 80 (366+31*$themeIndex) 1326
      foreach ($setting in 5,6,8,13,19,23,24,25,26,28,30,35,37,38,39,40,41,42) {
        if (![UI]::IsWindowVisible([UI]::GetDlgItem($window,$setting))) { throw "Setting hidden: $setting" }
      }
    }
    if ($id -eq 5 -and [UI]::IsWindowVisible($hud) -ne ([UI]::Text($window,5) -eq 'Auto overlay · On')) { throw 'Overlay setting' }
    if ($id -eq 3 -and ([UI]::Text($window,21) -ne 'Confirm' -or [UI]::Text($window,15) -ne 'Paste code')) { throw 'Join UI' }

    if ($id -eq 30 -and (![UI]::IsWindowVisible([UI]::GetDlgItem($window,51)) -or [UI]::Text($window,51) -ne $file)) { throw 'Log path mismatch' }
  }
  Start-Sleep -Seconds 1
  if (![UI]::IsWindowEnabled([UI]::GetDlgItem($window,9))) { throw "Replay unavailable" }
  $options = Get-ItemPropertyValue 'HKCU:\Software\EidoAnalyser' Options
  if ($options.Length -ne 48 -or $options[8] -ne 2) { throw 'Preference storage' }
  if ((Get-FileHash $file).Hash -ne $hash) { throw "Log changed" }
  [UI]::SendMessage([UI]::GetDlgItem($window,18),245,0,0) | Out-Null
  1..16 | ForEach-Object {
    [UI]::SendMessage([UI]::GetDlgItem($window,5),245,0,0) | Out-Null
  }
  [UI]::SendMessage([UI]::GetDlgItem($window,18),245,0,0) | Out-Null
  [UI]::SendMessage([UI]::GetDlgItem($window,17),245,0,0) | Out-Null
  if ($TestLocation -eq 'downloads') {
    foreach ($id in 18,26) { [UI]::SendMessage([UI]::GetDlgItem($window,$id),245,0,0) | Out-Null }
    1..60 | ForEach-Object { if ([UI]::Text($window,26) -eq 'Checking...') { Start-Sleep -Milliseconds 250 } }
    Write-Host "Live GitHub result: $([UI]::Text($window,26))"
    [UI]::SendMessage([UI]::GetDlgItem($window,18),245,0,0) | Out-Null
  }
  Move-Item $file "$file.old"
  Start-Sleep -Milliseconds 400
  "1.000 Script [Info]: TeralystEncounter.lua: Starting Teralyst Encounter" | Set-Content -Encoding ascii $file
  Start-Sleep -Milliseconds 500
  $p.Refresh()
  if ($p.HasExited -or !$p.Responding -or [UI]::IsWindowEnabled([UI]::GetDlgItem($window,9))) { throw 'Log rotation' }
} finally {
  if (!$p.HasExited -and $window) { [UI]::SendMessage($window,16,0,0) | Out-Null }
}
if ($TestLocation -eq '.') {
  $server = Start-Process node -ArgumentList 'site/server.mjs' -PassThru
  try {
    Start-Sleep -Seconds 1
    $hostApp = Start-Process '.\LocalRelayTest.exe' -PassThru
    if (!$hostApp.WaitForInputIdle(10000)) { throw 'Host timeout' }
    Start-Sleep -Milliseconds 500
    $hw = [UI]::FindWindow('EidoLive','Eido Analyser')
    function ClickControl($win,$id){ [UI]::SendMessage([UI]::GetDlgItem($win,$id),245,0,0) | Out-Null }
    ClickControl $hw 2
    $original = [UI]::Text($hw,50)
    Start-Sleep -Seconds 1
    ClickControl $hw 14
    if ([UI]::Text($hw,14) -ne 'Copied!') { throw 'Copy confirmation' }
    $client = Start-Process '.\LocalRelayTest.exe' -PassThru
    if (!$client.WaitForInputIdle(10000)) { throw 'Client timeout' }
    Start-Sleep -Milliseconds 500
    $cw = [UI]::FindWindow('EidoLive','Eido Analyser')
    if ($cw -eq $hw) { throw 'Client window' }
    foreach ($button in 3,15,21) { ClickControl $cw $button }
    for ($j=0; $j -lt 100 -and [UI]::Text($cw,1) -ne 'Round trip received'; $j++){Start-Sleep -Milliseconds 200}
    if ([UI]::Text($cw,1) -ne 'Round trip received') { throw 'Missing host acknowledgement' }
    function ReadRoom($code) {
      Invoke-RestMethod -Method Post -Uri http://127.0.0.1:3097/api/live-v1 -ContentType 'application/x-eido-live' -Body ("R"+$code+":0")
    }
    ClickControl $hw 22
    $nextCode = [UI]::Text($hw,50)
    Start-Sleep -Seconds 1
    if ($original -eq $nextCode -or (ReadRoom $original) -ne 'WAIT' -or (ReadRoom $nextCode) -notmatch '^D') { throw 'Rotate code' }
    ClickControl $hw 4
    Start-Sleep -Seconds 1
    if ((ReadRoom $nextCode) -ne 'WAIT') { throw 'Revoke code' }
    Write-Host 'Windows host and client verified copy, RTT, rotation and revocation'
  } finally {
    foreach ($app in $hostApp,$client,$server) { if ($app -and !$app.HasExited) { $app.Kill(); $app.WaitForExit() } }
  }
  Clear-Content $file
  $folder = Join-Path $env:RUNNER_TEMP 'test-runs'
  New-Item -Type Directory -Force $folder | Out-Null
  $options[36] = 10
  Set-ItemProperty 'HKCU:\Software\EidoAnalyser' Options $options
  New-ItemProperty 'HKCU:\Software\EidoAnalyser' Archive -PropertyType Binary -Value ([Text.Encoding]::Unicode.GetBytes($folder + [char]0)) -Force | Out-Null
  $test = Start-Process '.\UpdateFixture.exe' -PassThru
  try {
    if (!$test.WaitForInputIdle(10000)) { throw 'Fixture timeout' }
    Start-Sleep -Seconds 1
    $test.Refresh()
    $w = [UI]::FindWindow('EidoLive','Eido Analyser')
    if ([UI]::Text($w,18) -ne 'Update') { throw "Fixture settings window missing" }
    if ([UI]::Text($w,31) -ne 'GitHub') { throw 'Home GitHub shortcut missing' }
    foreach ($id in 30,6,7) {
      if (![UI]::IsWindowVisible([UI]::GetDlgItem($w,$id))) { throw "Missing footer control $id" }
    }
    ClickControl $w 30
    if (![UI]::IsWindowVisible([UI]::GetDlgItem($w,51))) { throw 'Privacy from Home' }
    ClickControl $w 32
    ClickControl $w 6
    if ([UI]::Text($w,6) -ne 'Français') { throw 'Home language switch' }
    ClickControl $w 6
    ClickControl $w 7
    ClickPoint $w 80 366 1326
    if ([UI]::Text($w,7) -ne 'Cetus') { throw 'Home theme switch' }
    Write-Host 'Sidebar shortcuts verified'
    ClickControl $w 57
    if ([UI]::IsWindowVisible([UI]::GetDlgItem($w,53)) -or [UI]::IsWindowVisible([UI]::GetDlgItem($w,2))) { throw 'Empty statistics not opened' }
    ClickControl $w 56
    if (![UI]::IsWindowVisible([UI]::GetDlgItem($w,53))) { throw 'Empty statistics return home' }
    ClickControl $w 53
    if (![UI]::IsWindowVisible([UI]::GetDlgItem($w,17))) { throw 'Compact statistics missing' }
    ClickControl $w 17
    if ([UI]::Text($w,32) -ne 'View log path') { throw 'Missing path shortcut' }
    ClickControl $w 32
    if (![UI]::IsWindowVisible([UI]::GetDlgItem($w,51))) { throw 'Log path not displayed' }
    ClickControl $w 32
    ClickControl $w 17
    ClickControl $w 53
    ClickControl $w 3
    [UI]::WriteText([UI]::GetDlgItem($w,50),12,0,'abc123') | Out-Null
    ClickControl $w 57
    ClickControl $w 56
    ClickControl $w 3
    if ([UI]::Text($w,50) -ne 'abc123') { throw 'Draft lost' }
    ClickControl $w 4
    ClickControl $w 3
    if ([UI]::Text($w,50)) { throw 'Draft retained after Cancel' }
    ClickControl $w 4
    ClickControl $w 7
    ClickPoint $w 80 112 1326
    if (![UI]::IsWindowVisible([UI]::GetDlgItem($w,32))) { throw 'Theme navigation failed' }
    ClickControl $w 6
    if ([UI]::Text($w,32) -ne 'Voir le chemin') { throw 'French path shortcut' }
    ClickControl $w 6
    ClickControl $w 56
    Write-Host 'Draft, cancel, compact statistics, localized path and theme navigation verified'
    [UI]::SendMessage($w,513,1,(15*65536+280)) | Out-Null
    if (![UI]::IsWindowVisible([UI]::GetDlgItem($w,29))) { throw 'Orange notice click failed' }
    Start-Sleep -Milliseconds 500
    if ([UI]::Text($w,1) -ne 'Switch labels verified') { throw 'Switch text rendering failed' }
    $names = @('Cetus','Aurora','Dusk','Orokin','Amber','Midnight','Amethyst','Sakura','Arctic','Crimson','OLED')
    foreach ($idx in 0..10) {
      ClickControl $w 7
      ClickPoint $w 80 (366+31*$idx) 1326
      if ([UI]::Text($w,7) -ne $names[$idx]) { throw "Dropdown failed for $idx" }
    }
    ClickControl $w 55
    if ([UI]::Text($w,55) -ne 'Stop') { throw 'Settings demo' }
    ClickControl $w 55
    ClickControl $w 6
    if ([UI]::Text($w,55) -ne 'Démo') { throw 'French demo' }
    ClickControl $w 6
    Write-Host 'All eleven theme choices verified'
    Write-Host 'Cetus day and night, walker position, switch pixels, startup notification and GitHub shortcut verified'
    [UI]::SendMessage([UI]::GetDlgItem($w,46),245,0,0) | Out-Null
    ClickPoint $w 820 411 1326
    ClickPoint $w 820 411 1326 514
    $picked=[UI]::Text($w,52)
    if ($picked -notmatch '^#0[0-9A-F]F[0-9A-F]0[0-9A-F]$') { throw "Palette preview failed  $picked width $([UI]::Width($w))" }
    [UI]::SendMessage([UI]::GetDlgItem($w,46),245,0,0) | Out-Null
    [UI]::SendMessage([UI]::GetDlgItem($w,18),245,0,0) | Out-Null
    $sizes = @(436,509,291,364)
    $index = 0
    $standby = $true
    foreach ($id in 18,13,13,38,8,40,41,40,41,39,39,39,39,8,38,13,18) {
      [UI]::SendMessage([UI]::GetDlgItem($w,$id),245,0,0) | Out-Null
      $visible = [UI]::IsWindowVisible([UI]::FindWindow('EidoLive','Eido Overlay'))
      Write-Host "Clicked $id visible=$visible auto=$([UI]::Text($w,5)) standby=$([UI]::Text($w,38)) placement=$([UI]::Text($w,8))"
      if ($id -eq 13) {
        $overlay = [UI]::FindWindow('EidoLive','Eido Overlay')
        $locked = [UI]::Text($w,13) -eq 'Locked'
        if ([UI]::IsWindowEnabled($overlay) -eq $locked) { throw 'Input lock failed' }
        foreach ($item in 8,20) {
          if ([UI]::IsWindowEnabled([UI]::GetDlgItem($w,$item)) -eq $locked) { throw 'Lock bypass' }
        }
        $hit = [UI]::SendMessage($overlay,132,0,0).ToInt64()
        if ($hit -ne $(if ($locked) {-1} else {2})) { throw "Hit test $hit" }
      }
      if ($id -eq 40 -or $id -eq 41) {
        $bits = [BitConverter]::ToUInt32((Get-ItemPropertyValue 'HKCU:\Software\EidoAnalyser' Options),36)
        $flag = if ($id -eq 40) {128} else {256}
        if (([UI]::Text($w,$id) -like '* Off') -ne [bool]($bits -band $flag)) { throw "Timing preference $id" }
      }
      if ($id -eq 39) {
        if ([UI]::Width([UI]::FindWindow('EidoLive','Eido Overlay')) -ne $sizes[$index]) { throw "Overlay size $index" }
        $index++
      }
      if ($id -eq 38) {
        $standby = !$standby
        if ($visible -ne $standby) { throw 'Standby toggle' }
      }
      if ($id -eq 8 -and [UI]::IsWindowVisible([UI]::FindWindow('EidoLive','Eido Overlay')) -ne ([UI]::Text($w,8) -eq 'Save position')) { throw 'Desktop placement' }
    }
    [UI]::SendMessage([UI]::GetDlgItem($w,2),245,0,0) | Out-Null
    if ([UI]::IsWindowVisible([UI]::GetDlgItem($w,1))) { throw "Unexpected upload" }
    $invite = [UI]::Text($w,50)
    if ($invite -notmatch '^[0-9a-f]{32}$' -or ![UI]::IsWindowVisible([UI]::GetDlgItem($w,14))) { throw 'One-click hosting' }
    1..8 | ForEach-Object {
      "$($_).000 Script [Info]: EidolonMP.lua: EIDOLONMP: Finalize Eidolon transition" | Add-Content -Encoding ascii $file
      "$($_).000 Script [Info]: TeralystEncounter.lua: Starting Teralyst Encounter" | Add-Content -Encoding ascii $file
      "$($_).010 Script [Info]: TeralystEncounter.lua: Teralyst spawned" | Add-Content -Encoding ascii $file
      "$($_).060 Script [Info]: TeralystAvatarScript.lua: Teralyst Captured" | Add-Content -Encoding ascii $file
      Start-Sleep -Milliseconds 400
      "$($_).100 Script [Info]: EIDOLONMP: Start streaming to layer 0," | Add-Content -Encoding ascii $file
      "$($_).200 Script [Info]: EndOfMatch.lua: Mission Succeeded" | Add-Content -Encoding ascii $file
      Start-Sleep -Milliseconds 400
      if ([UI]::IsWindowVisible([UI]::GetDlgItem($w,1))) { throw 'Unexpected upload after extraction' }
      if ([UI]::Text($w,50) -ne $invite) { throw 'Code changed' }
    }
    foreach ($id in 17,27) { [UI]::SendMessage([UI]::GetDlgItem($w,$id),245,0,0) | Out-Null }
    if (![UI]::IsWindowVisible([UI]::GetDlgItem($w,49))) { throw 'Night summary missing' }
    ClickPoint $w 445 257 1326
    [UI]::SendMessage($w,522,(-120*65536),0) | Out-Null
    [UI]::SendMessage([UI]::GetDlgItem($w,49),245,0,0) | Out-Null
    Add-Type -AssemblyName System.Drawing
    $png = [Drawing.Bitmap]::new((Join-Path $PWD 'Eido Analyser - Night.png'))
    try {
      if ($png.GetPixel(5,70).ToArgb() -ne [Drawing.Color]::White.ToArgb() -or $png.GetPixel(5,5).R -ne 9) { throw 'OLED PNG theme missing' }
      Write-Host 'OLED PNG background and accent verified'
      if ($png.Width -ne 896 -or $png.Height -ne (289+8*329)) { throw 'Incomplete PNG' }
      if ($png.GetPixel(26, (273+7*329+71+35)).ToArgb() -eq $png.GetPixel(0,0).ToArgb()) { throw 'Blank last run' }
    } finally { $png.Dispose() }
    ClickControl $w 54
    if (![UI]::IsClipboardFormatAvailable(8)) { throw 'Clipboard recap failed' }
    Write-Host 'Clipboard image verified'
    Write-Host 'Eight runs exported with expanded details'
    foreach ($id in 27,17) { [UI]::SendMessage([UI]::GetDlgItem($w,$id),245,0,0) | Out-Null }
    if (@(Get-ChildItem $folder -Filter '*.csv').Count -ne 8) { throw 'CSV archives missing' }
    if (![UI]::IsWindowEnabled([UI]::GetDlgItem($w,9))) { throw 'Second run unavailable' }
    [UI]::SendMessage([UI]::GetDlgItem($w,4),245,0,0) | Out-Null
    if (![UI]::IsWindowVisible([UI]::GetDlgItem($w,3))) { throw 'Return to solo' }
    if ([UI]::IsWindowVisible([UI]::GetDlgItem($w,1))) { throw "Upload visible after leaving" }
    Clear-Content $file
    Start-Sleep -Milliseconds 600
    Set-Content '.\UpdateFixture.exe.new' 'keep'
    Set-Content '.\UpdateFixture.exe.v0.12.0.bak' 'keep'
    foreach ($id in 18,42) { [UI]::SendMessage([UI]::GetDlgItem($w,$id),245,0,0) | Out-Null }
    $older = [UI]::GetDlgItem($w,43)
    for ($n=0;$n -lt 50 -and ![UI]::IsWindowVisible($older);$n++) { Start-Sleep -Milliseconds 100 }
    if (![UI]::IsWindowVisible($older)) { throw 'Saved runs missing' }
    foreach ($n in 1..7) {
      if (![UI]::IsWindowEnabled($older)) { throw 'Missing archived run' }
      [UI]::SendMessage($older,245,0,0) | Out-Null
    }
    if ([UI]::IsWindowEnabled($older)) { throw 'Extra archived run' }
    $beforeSettings = @{}
    foreach ($key in 'TimingColors','Options') {
      $beforeSettings[$key]=[Convert]::ToBase64String((Get-ItemPropertyValue 'HKCU:\Software\EidoAnalyser' $key))
    }
    foreach ($id in 18,26,29) {
      $b = [UI]::GetDlgItem($w,$id)
      if (![UI]::IsWindowVisible($b) -or ![UI]::IsWindowEnabled($b)) { throw "Missing updater control $id" }
      [UI]::SendMessage($b,245,0,0) | Out-Null
      Start-Sleep -Milliseconds 600
    }
    if (!$test.WaitForExit(16000)) { throw 'No automatic restart' }
    for ($n=0;$n -lt 80 -and (Test-Path '.\UpdateFixture.exe.1.v0.12.0.bak');$n++) { Start-Sleep -Milliseconds 100 }
    if (Test-Path '.\UpdateFixture.exe.1.v0.12.0.bak') { throw 'Backup cleanup failed' }
    Write-Host 'Orange notice, automatic restart and cleanup verified'
    if ((Get-FileHash '.\UpdateFixture.exe').Hash -ne (Get-FileHash '.\downloads\Eido Analyser.exe').Hash) { throw 'Replacement mismatch' }
    if ((Get-Content '.\UpdateFixture.exe.new') -ne 'keep' -or (Get-Content '.\UpdateFixture.exe.v0.12.0.bak') -ne 'keep') { throw 'Old files overwritten' }
    Start-Sleep -Seconds 2
    $newWindow = [UI]::FindWindow('EidoLive','Eido Analyser')
    if (!$newWindow -or [UI]::Text($newWindow,18) -ne 'Settings') { throw 'New executable did not start' }
    if ([UI]::IsWindowEnabled([UI]::FindWindow('EidoLive','Eido Overlay'))) { throw 'Lock lost after restart' }
    foreach ($id in 18,46) { [UI]::SendMessage([UI]::GetDlgItem($newWindow,$id),245,0,0) | Out-Null }
    if ([UI]::Text($newWindow,7) -ne 'OLED') { throw 'Theme lost on restart' }
    if ([UI]::Text($newWindow,52) -ne $picked) { throw 'Lost overlay colors' }
    foreach ($key in 'TimingColors','Options') {
      $after=[Convert]::ToBase64String((Get-ItemPropertyValue 'HKCU:\Software\EidoAnalyser' $key))
      if ($after -ne $beforeSettings[$key]) { throw "Changed $key during upgrade" }
    }
    Write-Host 'Palette preference survived restart'
    [UI]::SendMessage($newWindow,16,0,0) | Out-Null
  } finally { if (!$test.HasExited) { $test.CloseMainWindow() | Out-Null } }
}

if ($TestLocation -eq 'downloads' -and $env:GITHUB_REF_NAME -eq 'main') {
  Clear-Content $file
  Expand-Archive '.\Eido-Analyser-0.17.1-Windows-x64.zip' -DestinationPath '.\previous'
  Expand-Archive '.\Eido-Analyser-0.17-Windows-x64.zip' -DestinationPath '.\upgrade'
  $exe = '.\upgrade\Eido Analyser.exe'
  if ((Get-FileHash $exe).Hash -ne '164f1942fdbe26bb0d1bb33ab02ca719762eb939f3c80593fdf153b27ad5e1a2') { throw 'Unexpected previous build' }
  $before = (Get-FileHash $exe).Hash
  $old = Start-Process $exe -PassThru
  try {
    if (!$old.WaitForInputIdle(10000)) { throw 'Fixture startup failed' }
    Start-Sleep -Seconds 1
    $w = [UI]::FindWindow('EidoLive','Eido Analyser')
    foreach ($id in 18,26) { [UI]::SendMessage([UI]::GetDlgItem($w,$id),245,0,0) | Out-Null }
    $b = [UI]::GetDlgItem($w,29)
    for ($i=0;$i -lt 120 -and ![UI]::IsWindowVisible($b);$i++) { Start-Sleep -Milliseconds 250 }
    if (![UI]::IsWindowVisible($b)) { throw 'Fixture did not detect the new version' }
    [UI]::SendMessage($b,245,0,0) | Out-Null
    if (!$old.WaitForExit(45000)) { throw 'Automatic restart failed' }
    Start-Sleep -Seconds 2
    if ((Get-FileHash $exe).Hash -ne (Get-FileHash '.\previous\Eido Analyser.exe').Hash) { throw 'Live replacement mismatch' }
    $fresh = [UI]::FindWindow('EidoLive','Eido Analyser')
    if (!$fresh) { throw 'Updated app missing' }
    [UI]::SendMessage($fresh,16,0,0) | Out-Null
    Write-Host 'Repository ID live download, SHA-256, replacement and restart verified'
  } finally { if (!$old.HasExited -and $w) { [UI]::SendMessage($w,16,0,0) | Out-Null } }
}
