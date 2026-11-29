@echo off
REM Start the reconstructed LobbyDaemon in text console mode.
REM The shipped lobbyd.config.xml uses the production absolute paths/ports.
start "" "%~dp0LobbyDaemon.exe" --text --conf="%~dp0.."
