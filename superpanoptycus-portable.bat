@echo off
rem Startet SuperPanoptycus im portablen Modus: Einstellungen und Spielstand liegen im Ordner data\
cd /d "%~dp0"
superpanoptycus.exe --local %*
