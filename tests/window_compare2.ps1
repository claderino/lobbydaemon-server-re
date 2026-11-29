$ErrorActionPreference = 'SilentlyContinue'
$root = 'C:\serverside_re\lobby'
$orig = "$root\tests\window_orig"
$ours = "$root\tests\window_ours"
$python = 'C:\Program Files\Python311\python.exe'
$env:PYTHONIOENCODING = 'utf-8'

Get-Process -Name LobbyDaemon -ErrorAction SilentlyContinue |
    Where-Object { $_.Path -like 'C:\serverside_re\*' } | ForEach-Object { Stop-Process -Id $_.Id -Force }
Get-CimInstance Win32_Process -Filter "name = 'python.exe'" |
    Where-Object { $_.CommandLine -match 'np_proxy|fake_peer' } | ForEach-Object { Stop-Process -Id $_.ProcessId -Force }
foreach ($run in @($orig, $ours)) { Remove-Item "$run\log\*" -Force -Recurse }
Start-Sleep -Seconds 2
# One shared helper set for both daemons.
Start-Process -FilePath $python -ArgumentList 'C:\serverside_re\accountinventory\tests\e2e\np_proxy.py',"$orig\np_capture.log" -WindowStyle Hidden | Out-Null
Start-Process -FilePath $python -ArgumentList "$root\tests\fake_peer_ack.py",'22701',"$orig\ai_capture.log" -WindowStyle Hidden | Out-Null
Start-Process -FilePath $python -ArgumentList "$root\tests\fake_peer_ack.py",'22900',"$orig\po_capture.log" -WindowStyle Hidden | Out-Null
Start-Sleep -Seconds 2

$o = Start-Process -FilePath "$orig\bin\LobbyDaemon.exe" -WorkingDirectory $orig -PassThru
$u = Start-Process -FilePath "$ours\bin\LobbyDaemon.exe" -WorkingDirectory $ours -PassThru
Write-Output "started orig=$($o.Id) ours=$($u.Id)"
Start-Sleep -Seconds 120
Write-Output '--- after 120s ---'
Get-Process -Id $o.Id, $u.Id -ErrorAction SilentlyContinue | Select-Object Id, ProcessName, MainWindowHandle, MainWindowTitle | Format-Table -AutoSize
& $python "$root\tests\capture_window.py" $o.Id "$root\analysis\window_original.png"
& $python "$root\tests\capture_window.py" $u.Id "$root\analysis\window_ours.png"
foreach ($run in @($orig, $ours)) {
    $f = Get-ChildItem "$run\log\*.log" | Sort-Object LastWriteTime | Select-Object -Last 1
    Write-Output "$run lines=$((Get-Content $f.FullName | Measure-Object -Line).Lines)"
}
Get-Process -Name LobbyDaemon -ErrorAction SilentlyContinue |
    Where-Object { $_.Path -like 'C:\serverside_re\*' } | ForEach-Object { Stop-Process -Id $_.Id -Force }
