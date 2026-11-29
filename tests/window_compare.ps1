$ErrorActionPreference = 'SilentlyContinue'
$root = 'C:\serverside_re\lobby'
$orig = "$root\tests\window_orig"
$ours = "$root\tests\window_ours"
$python = 'C:\Program Files\Python311\python.exe'
$env:PYTHONIOENCODING = 'utf-8'

Get-Process -Name LobbyDaemon -ErrorAction SilentlyContinue |
    Where-Object { $_.Path -like 'C:\serverside_re\*' } |
    ForEach-Object { Stop-Process -Id $_.Id -Force }
Get-CimInstance Win32_Process -Filter "name = 'python.exe'" |
    Where-Object { $_.CommandLine -match 'np_proxy|fake_peer' } |
    ForEach-Object { Stop-Process -Id $_.ProcessId -Force }
Start-Sleep -Seconds 2

foreach ($run in @($orig, $ours)) {
    Remove-Item "$run\log\*" -Force -Recurse -ErrorAction SilentlyContinue
    Remove-Item "$run\np_capture.log" -Force -ErrorAction SilentlyContinue
    Start-Process -FilePath $python -ArgumentList 'C:\serverside_re\accountinventory\tests\e2e\np_proxy.py',"$run\np_capture.log" -WindowStyle Hidden | Out-Null
    Start-Process -FilePath $python -ArgumentList "$root\tests\fake_peer_ack.py",'22701',"$run\ai_capture.log" -WindowStyle Hidden | Out-Null
    Start-Process -FilePath $python -ArgumentList "$root\tests\fake_peer_ack.py",'22900',"$run\po_capture.log" -WindowStyle Hidden | Out-Null
}
Start-Sleep -Seconds 2

# True double-click equivalent: no arguments, no hidden window.
$o = Start-Process -FilePath "$orig\bin\LobbyDaemon.exe" -WorkingDirectory $orig -PassThru
$u = Start-Process -FilePath "$ours\bin\LobbyDaemon.exe" -WorkingDirectory $ours -PassThru
Write-Output "started orig=$($o.Id) ours=$($u.Id)"

Start-Sleep -Seconds 120

Write-Output '--- processes after 2 minutes ---'
Get-Process -Id $o.Id, $u.Id -ErrorAction SilentlyContinue |
    Select-Object Id, ProcessName, MainWindowHandle, MainWindowTitle, CPU | Format-Table -AutoSize

& $python "$root\tests\capture_window.py" $o.Id "$root\analysis\window_original.png"
& $python "$root\tests\capture_window.py" $u.Id "$root\analysis\window_ours.png"

Write-Output '--- log line counts ---'
foreach ($run in @($orig, $ours)) {
    $f = Get-ChildItem "$run\log\*.log" -ErrorAction SilentlyContinue | Sort-Object LastWriteTime | Select-Object -Last 1
    Write-Output "$run log=$($f.Name) lines=$((Get-Content $f.FullName | Measure-Object -Line).Lines)"
}
Get-Process -Name LobbyDaemon -ErrorAction SilentlyContinue |
    Where-Object { $_.Path -like 'C:\serverside_re\*' } |
    ForEach-Object { Stop-Process -Id $_.Id -Force }
