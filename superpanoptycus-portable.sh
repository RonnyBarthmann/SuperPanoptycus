#!/bin/sh
# Startet SuperPanoptycus im portablen Modus: Einstellungen und Spielstand liegen im Ordner data/.
cd "$(dirname "$0")" || exit 1
exec ./superpanoptycus --local "$@"
