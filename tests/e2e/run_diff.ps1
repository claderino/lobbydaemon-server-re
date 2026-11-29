# Differential e2e: original vs reconstruction on the same private ports.
$ErrorActionPreference = 'SilentlyContinue'
$root = 'C:\serverside_re\lobby'
$orig = "$root\tests\orig_run"
$ours = "$root\tests\ours_run"
$launcher = 'C:\serverside_re\accountinventory\analysis\oracle\console_launch.exe'
$python = 'C:\Program Files\Python311\python.exe'
$env:PYTHONIOENCODING = 'utf-8'

function Stop-TestDaemons {
    Get-Process -Name LobbyDaemon -ErrorAction SilentlyContinue |
        Where-Object { $_.Path -like 'C:\serverside_re\*' } |
        ForEach-Object { Stop-Process -Id $_.Id -Force }
    Start-Sleep -Seconds 1
}
function Stop-Helpers {
    Get-CimInstance Win32_Process -Filter "name = 'python.exe'" |
        Where-Object { $_.CommandLine -match 'np_proxy|fake_peer' } |
        ForEach-Object { Stop-Process -Id $_.ProcessId -Force -ErrorAction SilentlyContinue }
    Start-Sleep -Seconds 1
}
function Start-Helpers($npLog) {
    Stop-Helpers
    Remove-Item $npLog -Force -ErrorAction SilentlyContinue
    Start-Process -FilePath $python -ArgumentList 'C:\serverside_re\accountinventory\tests\e2e\np_proxy.py',$npLog -WindowStyle Hidden | Out-Null
    Start-Process -FilePath $python -ArgumentList "$root\tests\fake_peer_ack.py",'22701',"$orig\ai_capture.log" -WindowStyle Hidden | Out-Null
    Start-Process -FilePath $python -ArgumentList "$root\tests\fake_peer_ack.py",'22900',"$orig\po_capture.log" -WindowStyle Hidden | Out-Null
    Start-Sleep -Seconds 2
}
function Append-JobLogs($dir, $out) {
    $f = Get-ChildItem "$dir\log\*.log" -ErrorAction SilentlyContinue | Sort-Object LastWriteTime | Select-Object -Last 1
    if (-not $f) { return }
    Get-Content $f.FullName |
        Where-Object {
            $_ -match 'handle logout notify|handle kick ok|handle create character ok|handle delete character ok' -or
            $_ -match 'accepted manager session' -or
            $_ -match 'unknown handler type, cmd:(5|8|11|14)\b'
        } |
        ForEach-Object {
            ($_ -replace '^\d{4}/\d\d/\d\d-\d\d:\d\d:\d\d\.\d+,','') -replace '0x[0-9A-Fa-f]{8,}','0xSID'
        } |
        Sort-Object |
        Add-Content $out
}
function Run-Probes($out) {
    $probes = @('probe_job_init.py','probe_manage_jobs.py','probe_correct.py',
                'probe_business.py','probe_hello.py','probe_lobbygate_hello.py',
                'probe_waitqueue.py','probe_gamed_services.py')
    for ($i = 0; $i -lt $probes.Count; $i++) {
        $mode = if ($i -eq 0) { '>' } else { '>>' }
        if ($i -eq 0) { & $python "$root\tests\$($probes[$i])" > $out 2>&1 }
        else { & $python "$root\tests\$($probes[$i])" >> $out 2>&1 }
        Start-Sleep -Milliseconds 700
    }
}
function Start-Daemon($dir, $exe, $useLauncher) {
    if ($useLauncher) {
        Start-Process -FilePath $launcher -ArgumentList "`"$dir\bin\$exe`"","--text","--conf=`"$dir`"" -WorkingDirectory $dir -WindowStyle Hidden -RedirectStandardOutput "$dir\stdout.txt" -RedirectStandardError "$dir\stderr.txt" | Out-Null
    } else {
        Start-Process -FilePath "$dir\bin\console_launch.exe" -ArgumentList "`"$dir\bin\$exe`"","--text","--conf=`"$dir`"" -WorkingDirectory $dir -WindowStyle Hidden -RedirectStandardOutput "$dir\stdout.txt" -RedirectStandardError "$dir\stderr.txt" | Out-Null
    }
}

Stop-TestDaemons

# --- main probe suite: original ---
Start-Helpers "$orig\np_capture.log"
Remove-Item "$orig\log\*" -Force -Recurse -ErrorAction SilentlyContinue
Start-Daemon $orig 'LobbyDaemon.exe' $true
Start-Sleep -Seconds 8
Run-Probes "$root\analysis\e2e_original.txt"
Append-JobLogs $orig "$root\analysis\e2e_original.txt"
Stop-TestDaemons

# --- main probe suite: reconstruction ---
Start-Helpers "$ours\np_capture.log"
Remove-Item "$ours\log\*" -Force -Recurse -ErrorAction SilentlyContinue
Start-Daemon $ours 'LobbyDaemon.exe' $false
Start-Sleep -Seconds 6
Run-Probes "$root\analysis\e2e_ours.txt"
Append-JobLogs $ours "$root\analysis\e2e_ours.txt"
Stop-TestDaemons

# --- isolated full client session on fresh daemons ---
Start-Helpers "$orig\np_capture.log"
Remove-Item "$orig\log\*" -Force -Recurse -ErrorAction SilentlyContinue
Start-Daemon $orig 'LobbyDaemon.exe' $true
Start-Sleep -Seconds 8
& $python "$root\tests\probe_full_session.py" > "$root\analysis\e2e_session_original.txt" 2>&1
Stop-TestDaemons

Start-Helpers "$ours\np_capture.log"
Remove-Item "$ours\log\*" -Force -Recurse -ErrorAction SilentlyContinue
Start-Daemon $ours 'LobbyDaemon.exe' $false
Start-Sleep -Seconds 6
& $python "$root\tests\probe_full_session.py" > "$root\analysis\e2e_session_ours.txt" 2>&1
Stop-TestDaemons

$sd = Compare-Object (Get-Content "$root\analysis\e2e_session_original.txt") (Get-Content "$root\analysis\e2e_session_ours.txt")
if ($sd) { Write-Output 'FULL CLIENT SESSION DIFFERS:'; $sd | Format-Table -AutoSize; exit 3 }
Write-Output 'FULL CLIENT SESSION IDENTICAL (connect + hello + service + teardown)'

# --- NP STS handshake comparison ---
& $python "$root\tests\e2e\compare_np.py" "$orig\np_capture.log" "$ours\np_capture.log" > "$root\analysis\e2e_np.txt" 2>&1
$npResult = Get-Content "$root\analysis\e2e_np.txt" -Tail 1
Write-Output "NP STS: $npResult"
if ($npResult -ne 'MATCH') { Get-Content "$root\analysis\e2e_np.txt"; exit 2 }

# --- wire / log comparison ---
$d = Compare-Object (Get-Content "$root\analysis\e2e_original.txt") (Get-Content "$root\analysis\e2e_ours.txt")
if ($d) { Write-Output 'DIFFERENCES:'; $d | Format-Table -AutoSize; exit 1 }
Write-Output 'ALL WIRE REPLIES IDENTICAL (original vs reconstruction)'
Get-Content "$root\analysis\e2e_ours.txt"
