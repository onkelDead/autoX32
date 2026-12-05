# Controller-Referenz

Diese Referenz beschreibt die Steuerungen, die autoX32 aktuell für den
X-Touch-Controller belegt. Aktionen, für die ein Track ausgewählt sein muss,
haben ohne ausgewählten Track keine Wirkung.

Englische Fassung: [CONTROLLER.md](CONTROLLER.md).

## Tasten

| Taste | Aktion |
| --- | --- |
| **Play** | Schaltet die Wiedergabe ein oder aus. |
| **Stop** | Stoppt die Wiedergabe und beendet eine laufende Aufnahme; außerdem wird Cycle ausgeschaltet. |
| **Cycle** | Schaltet die Loop-Wiedergabe in Ardour ein oder aus. Beim Ausschalten wird zusätzlich Stop gesendet. |
| **Start** | Außerhalb des Marker-Modus wird zum Anfang des aktiven Loop-Bereichs gesprungen. Im Marker-Modus wird der Loop-Anfang auf die aktuelle Abspielposition gesetzt. |
| **End** | Außerhalb des Marker-Modus wird zum Ende des aktiven Loop-Bereichs gesprungen. Im Marker-Modus wird das Loop-Ende auf die aktuelle Abspielposition gesetzt. |
| **Marker** | Kurzes Drücken schaltet den Marker-Modus um. Ist er aktiv, legen Start und End die Loop-Grenzen fest. Langes Drücken hat derzeit keine Funktion. |
| **F1** | Schaltet den Teach-Sperrmodus um. Dadurch wechselt Teach zwischen Gedrückthalten und Drücken-zum-Umschalten. |
| **Teach** | Ohne Teach-Sperre: gedrückt halten, um Teach zu aktivieren; beim Loslassen wird Teach deaktiviert. Mit Teach-Sperre schaltet jeder Tastendruck Teach um. Teach zeichnet eingehende Mixer-Änderungen auf und kann Tracks anlegen. |
| **F2** | Wechselt die Schrittweite des Jog-Rads: grob (15 Sekunden), mittel (1 Sekunde) und fein (ein Frame bei 30 fps). |
| **F3** | Passt die Haupt-Timeline an den aktiven Loop-Bereich an. Im schmalen Timeline-Fenster wird die Ansicht auf diesen Bereich zentriert. |
| **F4** | Siehe [F4-Bereichsauswahl](#f4-bereichsauswahl). |
| **F5** | Derzeit nicht belegt. |
| **F6** | Kurzes Drücken speichert das Projekt. Länger als eine Sekunde halten, um das Beenden anzufordern; im Dienstmodus wird die Verarbeitung beendet und gespeichert. |
| **BPM/Time** | Schaltet die BPM-/Zeit-Anzeige des Controllers um. |
| **Master** | Schaltet die Master-Anzeige um. Eine weitere Funktion für den Master-Kanal ist derzeit nicht implementiert. |
| **Select** | Hebt die aktuelle Track-Auswahl auf. Im Drop-Modus wird stattdessen der ausgewählte Track gelöscht. |
| **Mute** | Mit ausgewähltem Track wird dessen Stummschaltung umgeschaltet. Ohne ausgewählten Track wird die Stummschaltung der Automationswiedergabe umgeschaltet. |
| **Rec** | Schaltet die Aufnahme für den ausgewählten Track um. |
| **Click** | Fügt am aktuellen Abspielpunkt des ausgewählten Tracks einen Automationspunkt hinzu; die Taste schaltet kein Metronom um. |
| **Drop** | Schaltet den gemeinsamen Löschmodus um, auch wenn kein Track ausgewählt ist. Im aktiven Modus löscht Select oder der Encoder-Knopf den ausgewählten Track oder F4 den ausgewählten gespeicherten Bereich. Nach erfolgreichem Löschen wird der Modus beendet. Drop erneut drücken, um den Modus ohne Löschen zu verlassen. |
| **Encoder-Knopf drücken** | Normalerweise ohne Funktion. Im Drop-Modus wird der ausgewählte Track gelöscht. |

## Navigation und Fader-Steuerung

| Steuerung | Aktion |
| --- | --- |
| **Cursor Up / Down** | Wählt den vorherigen / nächsten Track aus. |
| **Left / Right** | Wählt den vorherigen / nächsten gespeicherten Bereich aus und übernimmt ihn; am Anfang und Ende wird jeweils zum anderen Ende gewechselt. |
| **Gain-Encoder drehen** | Wählt ebenfalls den vorherigen / nächsten Track aus. |
| **Fader Prev / Next** | Springt zum vorherigen / nächsten Automationspunkt des ausgewählten Tracks und setzt die Abspielposition dorthin. |
| **Jog-Rad** | Bewegt die Abspielposition normalerweise abhängig von der mit F2 gewählten Schrittweite zurück / vor. |
| **Center** | Schaltet den Zoom-Modus des Jog-Rads um. Im Zoom-Modus verändert das Rad den horizontalen Timeline-Zoom, statt die Abspielposition zu bewegen. |
| **Scrub (gedrückt halten)** | Solange die Taste gehalten wird, zoomt das Jog-Rad heraus / hinein, statt die Abspielposition zu bewegen. |
| **Hauptfader** | Aktualisiert den gespeicherten Fader-Wert des ausgewählten Tracks. Während der Track aufnimmt, werden Änderungen an den Mixer gesendet und als Automation aufgezeichnet. Wird der Fader bei aktivem Teach bewegt, beginnt bei Bedarf die Aufnahme des ausgewählten Tracks. |
| **Fader berühren / loslassen** | Kennzeichnet den Fader als berührt. Beim Loslassen wird die Aufnahme des ausgewählten Tracks beendet, falls dieser gerade aufnimmt. |

## F4-Bereichsauswahl

- **Kurz antippen:** Ist kein F4-Auswahlzeitfenster aktiv oder sind dessen zwei Sekunden abgelaufen, wird die ID des aktuell ausgewählten Bereichs angezeigt – oder der erste gespeicherte Bereich, falls noch keiner ausgewählt ist – und der Bereichsdialog geöffnet. Diese Vorschau wendet den Bereich nicht an.
- **Innerhalb von zwei Sekunden erneut kurz antippen:** Wählt den nächsten gespeicherten Bereich aus und übernimmt dessen Loop-Grenzen. Die Abspielposition wird nicht versetzt und die Wiedergabe nicht gestoppt. Jeder Tastendruck startet das Zwei-Sekunden-Zeitfenster neu.
- **Nach Ablauf des Zeitfensters:** Beim nächsten kurzen Antippen wird der aktuelle Bereich erneut angezeigt und ein neues Zeitfenster gestartet, statt zum nächsten Bereich zu wechseln.
- **Länger als eine Sekunde halten:** Speichert den aktuellen Loop-Bereich mit einer automatisch vergebenen ID. Ein doppelter Bereich wird ignoriert.
- **Drop-Modus:** Ein kurzer oder langer Druck auf F4 löscht den aktuell ausgewählten gespeicherten Bereich ohne Bestätigung und beendet anschließend den Drop-Modus.

Der Bereichsdialog lässt sich über das Uhrsymbol in der Symbolleiste oder mit **Strg+R** öffnen. Er folgt der aktuellen Auswahl und wird normalerweise zwei Sekunden nach dem letzten F4-Tastendruck geschlossen. Mit den **Pfeiltasten nach oben/unten** kann ein anderer Bereich ausgewählt werden; bei dieser Navigation bleibt der Dialog geöffnet. Ist der Dialog sichtbar, mit **F2** auf der Tastatur die ID des ausgewählten Bereichs direkt bearbeiten; **Enter** übernimmt die Änderung, **Escape** verwirft sie. Beim Umbenennen bleibt der Dialog ebenfalls geöffnet.

Mit **Sort by start** werden die gespeicherten Bereiche im Dialog nach aufsteigender Startzeit sortiert; die aktuelle Auswahl bleibt erhalten.

Ein Klick auf einen Bereich im Dialog übernimmt dessen Loop-Grenzen, ohne die
Abspielposition zu versetzen oder die Wiedergabe zu stoppen.

## Hinweise zu den Modi

- Im normalen Jog-Modus entsprechen die drei mit F2 wählbaren Schrittweiten ungefähr 15 Sekunden, 1 Sekunde und einem Frame bei 30 fps.
- Der Zoom-Modus des Rads (Center) hat Vorrang vor der Schrittweite. Auch das Gedrückthalten von Scrub schaltet das Jog-Rad auf Zoom um.
- Der Drop-Modus kann mit oder ohne ausgewählten Track aktiviert werden. Wird die Track-Auswahl aufgehoben, wird auch Drop deaktiviert. F4 löscht den ausgewählten gespeicherten Bereich, der Encoder-Knopf den ausgewählten Track.
