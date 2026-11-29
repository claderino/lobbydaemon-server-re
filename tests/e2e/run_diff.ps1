# Differential e2e: run original and reconstruction sequentially on the SAME private ports,
# drive hello + business commands, and compare raw replies and NP STS frames byte-for-byte.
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
    & $python "$root\tests\probe_job_init.py"  > $out 2>&1
    & $python "$root\tests\probe_manage_jobs.py" >> $out 2>&1
    & $python "$root\tests\probe_correct.py"  >> $out 2>&1
    & $python "$root\tests\probe_business.py" >> $out 2>&1
    & $python "$root\tests\probe_hello.py"    >> $out 2>&1
    & $python "$root\tests\probe_lobbygate_hello.py" >> $out 2>&1
    & $python "$root\tests\probe_waitqueue.py" >> $out 2>&1
    & $python "$root\tests\probe_gamed_services.py" >> $out 2>&1
}

Stop-TestDaemons

# --- original ---
Start-Helpers "$orig\np_capture.log"
Remove-Item "$orig\log\*" -Force -Recurse -ErrorAction SilentlyContinue
$p = Start-Process -FilePath $launcher -ArgumentList "`"$orig\bin\LobbyDaemon.exe`"","--text","--conf=`"$orig`"" -WorkingDirectory $orig -WindowStyle Hidden -RedirectStandardOutput "$orig\stdout.txt" -RedirectStandardError "$orig\stderr.txt" -PassThru
Start-Sleep -Seconds 8
Run-Probes "$root\analysis\e2e_original.txt"
Append-JobLogs $orig "$root\analysis\e2e_original.txt"
Get-Process -Name LobbyDaemon -ErrorAction SilentlyContinue | Where-Object { $_.Path -like "$orig*" } | ForEach-Object { Stop-Process -Id $_.Id -Force }
Start-Sleep -Seconds 2

# --- reconstruction ---
Start-Helpers "$ours\np_capture.log"
Remove-Item "$ours\log\*" -Force -Recurse -ErrorAction SilentlyContinue
$p = Start-Process -FilePath "$ours\bin\console_launch.exe" -ArgumentList "`"$ours\bin\LobbyDaemon.exe`"","--text","--conf=`"$ours`"" -WorkingDirectory $ours -WindowStyle Hidden -RedirectStandardOutput "$ours\stdout.txt" -RedirectStandardError "$ours\stderr.txt" -PassThru
Start-Sleep -Seconds 6
Run-Probes "$root\analysis\e2e_ours.txt"
Append-JobLogs $ours "$root\analysis\e2e_ours.txt"
Get-Process -Name LobbyDaemon -ErrorAction SilentlyContinue | Where-Object { $_.Path -like "$ours*" } | ForEach-Object { Stop-Process -Id $_.Id -Force }

# --- NP STS handshake comparison ---
& $python "$root\tests\e2e\compare_np.py" "$orig\np_capture.log" "$ours\np_capture.log" > "$root\analysis\e2e_np.txt" 2>&1
$npResult = Get-Content "$root\analysis\e2e_np.txt" -Tail 1
Write-Output "NP STS: $npResult"
if ($npResult -ne 'MATCH') { Get-Content "$root\analysis\e2e_np.txt"; exit 2 }

# --- wire reply comparison ---
$d = Compare-Object (Get-Content "$root\analysis\e2e_original.txt") (Get-Content "$root\analysis\e2e_ours.txt")
if ($d) {
    Write-Output 'DIFFERENCES:'
    $d | Format-Table -AutoSize
    exit 1
} else {
    Write-Output 'ALL WIRE REPLIES IDENTICAL (original vs reconstruction)'
    Get-Content "$root\analysis\e2e_ours.txt"
}
