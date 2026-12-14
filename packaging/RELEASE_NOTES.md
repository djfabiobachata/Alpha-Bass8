## Alpha Bass8

Bassline generator with a built-in bass synth. Pick a genre, a key and a chord progression (or play your chords into it), press **GENERATE**, shape the line, then drag it into your DAW as MIDI.

**New in Alpha Bass8:** four **Bachata** bass styles - Tradicional, Moderna / Urbana, 808 and Derecho / Mambo - next to 25 other genres.

### What's new in 1.2.2
- **Fixed: the sound could disappear after a while.** After some minutes of use the instrument could go silent until it was removed from the track and inserted again. The cause was an invalid value (NaN / Inf) getting stuck inside the sound engine. Now, if anything goes wrong inside, it resets itself within one audio block and keeps playing.

### What's new in 1.2.1
- The *Bachata Sensual* style is now called **Bachata 808** (Sensual is a dance style, not a musical one), with a new **Bachata 808** sound: sine 808 with a short pitch drop, glide and light drive. The previous sub sound is still there as *Bachata Deep Sub*.

### What's new in 1.2.0
- **Much more variation in the Bachata styles.** Every generation is different while staying in the style:
  - 6-7 groove variations per style (instead of one), mixed inside the phrase around a main groove that comes back;
  - 6-9 different phrase-ending fills per style (walk down, walk up, arpeggio, octave pops, 16th-note runs, minimal approach...), sometimes a lighter fill in the middle of the phrase;
  - note choices are drawn at random every time: beat 4 can be root, fifth, octave, third or an approach note; pickups and approach notes come chromatic, diatonic, from above or from the fifth.
- Complexity widens the vocabulary (more grooves, busier fills); the 1, 2-and, 3 syncopation is always kept.

### What's new in 1.1.0
- **Bachata bass rewritten:** Tradicional, Moderna, 808 and Derecho now play the real syncopated groove *1, 2-and, 3, 4* (*1 e 3 4, 5 e 7 8*): root on the downbeat, root again on 2-and, fifth on 3, root / fifth / octave on 4, and a walking fill at the end of each 4-bar phrase that leads into the next chord. Low and medium complexity keep the basic groove; higher complexity adds pickups and passing notes.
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
