## Alpha Bass8

Bassline generator with a built-in bass synth. Pick a genre, a key and a chord progression (or play your chords into it), press **GENERATE**, shape the line, then drag it into your DAW as MIDI.

**New in Alpha Bass8:** four **Bachata** bass styles - Tradicional, Moderna / Urbana, Sensual and Derecho / Mambo - next to 25 other genres.

### What's new in 1.1.0
- **Bachata bass rewritten:** Tradicional, Moderna, Sensual and Derecho now play the real syncopated groove *1, 2-and, 3, 4* (*1 e 3 4, 5 e 7 8*): root on the downbeat, root again on 2-and, fifth on 3, root / fifth / octave on 4, and a walking fill at the end of each 4-bar phrase that leads into the next chord. Low and medium complexity keep the basic groove; higher complexity adds pickups and passing notes.
- **Tempo box:** precise dragging (4 pixels per BPM, Shift for 0.1), mouse wheel, arrow buttons, and **double-click to type the exact BPM** (decimals allowed).
- Changing genre no longer changes your tempo.
- New progression: *Bachata: VI - VII - i - V*.

### Downloads
| Platform | File | Formats |
|---|---|---|
| macOS (Apple Silicon + Intel) | `Alpha-Bass8-vX-macOS.pkg` (installer) or `.zip` | VST3 + AU + CLAP + Standalone app |
| Windows 10/11 x64 | `Alpha-Bass8-vX-Windows-Setup.exe` (installer) or `.zip` | VST3 + CLAP + Standalone app |

The builds are not code-signed. On **macOS**, right-click the `.pkg` and choose *Open* (or *System Settings → Privacy & Security → Open Anyway*). On **Windows**, click *More info → Run anyway* if SmartScreen appears. See `INSTALL-*.txt` inside the zip files.

Every build passed **pluginval** (strictness 5) on macOS, Windows and Linux, `auval` on macOS, and the GUI paint-time tests.
