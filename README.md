# Alpha Bass8

**Bassline generator + bass synthesizer** for macOS and Windows — VST3, AU, CLAP and Standalone.

Pick a genre, a key and a chord progression (or simply play your chords into it), press **GENERATE**, shape the line with a few knobs, edit it in the built-in piano roll and **drag it into your DAW as MIDI**. The built-in bass engine plays it straight away, so you hear the result in context.

Alpha Bass8 includes **four Bachata bass styles** — Tradicional, Moderna / Urbana, Sensual and Derecho / Mambo — alongside 25 other genres.

![Alpha Bass8](docs/screenshot.png)

---

## Features

- **29 genres**, grouped by family
  - **Bachata:** Tradicional, Moderna / Urbana, Sensual, Derecho / Mambo
  - **Urban:** Hip Hop, Trap, Drill, Lo-Fi, R&B, Neo Soul
  - **Pop:** Pop, Future Pop, Synthwave
  - **Dance:** House, Deep House, Tech House, Techno, Drum & Bass, Dubstep, Future Bass
  - **Groove:** Funk, Disco
  - **Latin & Caribbean:** Reggaeton, Salsa Tumbao, Dancehall, Afrobeats
  - **Band:** Rock, Metal
  - **Atmospheric:** Ambient
- **Real Bachata bass:** the Bachata styles play the idiomatic syncopated groove — *1, 2-and, 3, 4* (counted *1 e 3 4, 5 e 7 8*) — with root on the downbeat and fifth on beat 3. Each style has its own vocabulary of grooves and phrase-ending fills (walks, arpeggios, octave pops, runs, approach notes), combined at random so every generation is different. Complexity widens the vocabulary.
- **Genre-aware generator:** every genre has its own rhythm patterns, register, note choices (root, fifth, octave, third, seventh, passing and approach notes), anticipations, slides and swing. The same seed and settings always give the same line, so the knobs *morph* the current bassline instead of replacing it.
- **Generator controls:** Complexity, Density, Octave jumps, Slides, Swing, Length (1 / 2 / 4 / 8 bars), Variation, Undo / Redo, transpose ±1.
- **Chords:** 21 progressions (including six Bachata progressions), a per-bar chord lane you can click to set any chord, and **Chord Listen**: play chords into the plugin and it detects them (and the key) automatically.
- **Smart transpose:** changing the key moves the line and the chords by the shortest interval.
- **Piano roll editor:** add, delete, move and resize notes, toggle slides, fine grid.
- **MIDI out + drag-and-drop:** drag the **DRAG MIDI** tile into FL Studio, Ableton Live, Logic, Cubase, Studio One, Reaper… or click it to save a `.mid` file. Notes are also sent on the plugin's MIDI output.
- **Bass engine with 3 sound sources**
  - **Analog:** two poly-BLEP oscillators (sine, triangle, saw, square, pulse), detuned Reese voices, noise
  - **String:** physical model of an electric bass — ideal for Bachata, Funk, Rock, Salsa
  - **Sampler:** load your own one-shot (WAV, AIFF, FLAC, OGG, MP3) or drop it on the window
  - Sub oscillator, 12/24 dB low-pass, band-pass and high-pass filter with envelope, amp envelope, 808 pitch drop, glide, drive
  - FX: stereo chorus and reverb on the upper band only (the low end stays mono), glue compressor, width, safety soft clipper
- **41 factory sounds** in 8 categories (Bachata, 808, Sub, Analog, Reese, Acid, Dance, Pluck, Sampler), random sound button, sound lock, and **user presets** saved in `Documents/Alpha Bass8/Presets`.
- **Resizable** black-and-red hardware-style interface (60 % – 160 %).

## Download

Get the latest installers from the [**Releases**](../../releases/latest) page.

| Platform | File | Formats |
|---|---|---|
| macOS 10.13+ (Apple Silicon + Intel) | `Alpha-Bass8-vX-macOS.pkg` or `.zip` | VST3, AU, CLAP, Standalone app |
| Windows 10 / 11 (64-bit) | `Alpha-Bass8-vX-Windows-Setup.exe` or `.zip` | VST3, CLAP, Standalone app |

### Installing on macOS
The builds are not notarized, so macOS asks once: **right-click the `.pkg` → Open** (or *System Settings → Privacy & Security → Open Anyway*). The installer puts the plugins in `/Library/Audio/Plug-Ins/…` and the app in `/Applications`.
For the zip version, copy the files manually and remove the download quarantine (see `INSTALL-macOS.txt`):
```bash
sudo xattr -dr com.apple.quarantine "/Library/Audio/Plug-Ins/VST3/Alpha Bass8.vst3"
sudo xattr -dr com.apple.quarantine "/Library/Audio/Plug-Ins/Components/Alpha Bass8.component"
```

### Installing on Windows
Run the setup. If SmartScreen appears, click **More info → Run anyway**. The VST3 goes to `C:\Program Files\Common Files\VST3`, the CLAP to `C:\Program Files\Common Files\CLAP`, and the standalone app to `C:\Program Files\Alpha Bass8`.

## Quick start

1. Load **Alpha Bass8** as an instrument on a new track.
2. Choose a **Genre**, a **Key** and a **Chord Progression**.
3. Press **GENERATE** until you like the groove; refine it with **Complexity / Density / Octaves / Slides / Swing** or **VARIATION**.
4. Press play in your DAW (or **PLAY** in the plugin) — the line follows the host tempo and position.
   In the standalone app set the tempo in the **TEMPO** box: drag up / down (4 pixels per BPM, hold Shift for 0.1 steps), use the mouse wheel or the arrows, or **double-click and type** an exact value (e.g. `128` or `127.5`) and press Enter.
5. Choose a sound from the **Sound Preset** display, or press **RANDOM**.
6. Drag the **DRAG MIDI** tile into your DAW when you are happy.

### Using your own chords (Chord Listen)
Set **MIDI Input** to *Chord Listen* (default) and play chords into the plugin:
- **Transport stopped:** each chord you play fills the next bar of the chord lane (the highlighted one). Click a bar in the chord lane to choose where the next chord goes.
- **Transport running:** play or sequence your chord track into the plugin and it captures one chord per bar.
Single notes are ignored in this mode, so a monophonic line is never mistaken for harmony.

### MIDI Input modes
| Mode | What incoming MIDI does |
|---|---|
| Chord Listen | Chords set the harmony. If **PATTERN** is off, notes play the bass sound instead. |
| Play Synth | Notes play the bass sound directly. |
| Transpose | A key transposes the pattern live, relative to the selected key. |

### Piano roll
| Action | Result |
|---|---|
| Double-click empty space | Add a note |
| Double-click / right-click a note | Delete it |
| Drag a note | Move it (time and pitch) |
| Drag the right edge | Change its length |
| Shift + click | Toggle slide (glide into the note) |
| Alt while dragging | Fine grid (1/64) |
| Mouse wheel | Scroll the visible pitch range |
| Click a chord in the chord lane | Change the chord of that bar |

## FL Studio tips

- Add it from **Channel rack → Add → Alpha Bass8** (it is listed as a generator / instrument).
- **Drag & drop:** drag **DRAG MIDI** onto the Playlist or into a Piano roll.
- **Playing the exported clip with the internal sound:** put the MIDI in Alpha Bass8's own piano roll and switch **PATTERN** off (or set MIDI Input to *Play Synth*).
- **Driving another instrument:** turn **SOUND** off, then in the plugin wrapper (gear icon → *VST wrapper settings*) set a **MIDI output port**, and set the same port as the **MIDI input port** of the target instrument.
- The pattern loops in sync with FL's song / pattern position, including in Pattern mode.

## Building from source

Requirements: CMake 3.22+, a C++17 compiler (Xcode 14+, Visual Studio 2022, GCC 11+ / Clang 14+). JUCE 8 and the CLAP extensions are downloaded automatically.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target AlphaBass8_VST3 AlphaBass8_Standalone AlphaBass8_CLAP
# macOS only:
cmake --build build --config Release --target AlphaBass8_AU
# Universal macOS binary:
cmake -B build -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
```

Linux needs the usual JUCE packages: `libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxext-dev libxcomposite-dev libfreetype-dev libfontconfig1-dev libasound2-dev`.

### Tests
```bash
cmake -B build -DALPHA_BUILD_TESTS=ON
cmake --build build --target AlphaBass8Tests
./build/AlphaBass8Tests_artefacts/Release/AlphaBass8Tests screenshots
```
The test harness checks every genre / length / setting combination, chord and key detection, all factory sounds, CPU use at 44.1–192 kHz, MIDI output, chord listening, undo, smart transpose, state save / load, MIDI export and **GUI paint times** (full repaint, playhead, scope, knob).

## Releases (automatic)

Every push to `main` builds and tests the plugin on Linux, macOS and Windows (GitHub Actions, `pluginval` strictness 5, `auval`). When the `VERSION` in `CMakeLists.txt` is new, a GitHub Release `vX.Y.Z` is created automatically with the macOS and Windows installers. To publish a new version, bump `project(AlphaBass8 VERSION …)` and push.

## Performance notes

The interface is built to stay smooth in every host, including at high resolutions:
- static artwork (panels, labels, logo, knob bodies, piano-roll grid and notes) is rendered once into cached images and only blitted afterwards;
- while playing, only the thin playhead strip, the scope and the meter repaint (≈ 0.02–0.1 ms each), at 30 frames per second; nothing repaints when idle;
- the audio thread never allocates or blocks: patterns and samples are handed over lock-free, and the whole engine uses well under 1 % of one CPU core at 48 kHz.

## License & credits

© Alpha. Built with [JUCE](https://juce.com) and [clap-juce-extensions](https://github.com/free-audio/clap-juce-extensions).
Fonts: Anton, Anonymous Pro and Fira Sans — SIL Open Font License (see `Resources/fonts`).
