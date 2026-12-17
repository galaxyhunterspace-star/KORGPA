# Tyros Arranger VST

## Latest changes
- Loading a VST instrument now opens the instrument's own plug-in editor window automatically, when the plug-in provides one.
- The track plug-in menu includes an option to reopen the instrument editor so presets/patches can be changed later.
- Closing the instrument window hides it; it remains available from the track menu.
- Plug-in discovery supports VST3 and optional VST2 hosting. Only descriptions explicitly marked by JUCE as instruments (`PluginDescription::isInstrument`) are added to the instrument list; audio-effect descriptions are discarded.
- VST2 `.dll` hosting is opt-in because JUCE 8 no longer includes the legacy VST2 SDK headers. It is enabled at configure time with `-DTYROS_ENABLE_VST2=ON -DVST2_SDK_DIR=<SDK-root>` when the developer has an authorized legacy SDK.
- Scanning no longer holds the plug-in loading lock for the whole directory walk. The discovered instrument list is published in one short locked section.

## Notes
- VST3 class metadata is queried to distinguish instruments from effects. Effect classes are never added to the instrument browser or instantiated by the scan. As with any in-process VST3 metadata query, a malformed third-party VST3 module may still fail during its own factory query; such failures are caught and skipped where the plug-in format permits.
- Some plug-ins do not provide a custom graphical editor. Such plug-ins can load, but their own preset browser cannot be displayed by the host.
- The default CMake configuration enables JUCE VST3 hosting. VST2 hosting is optional and requires the legacy VST2 SDK headers to be supplied externally.

Build with the GitHub Actions workflow in `.github/workflows/build.yml` or configure with CMake and JUCE 8.0.4.

## Live MIDI performance and track recording

- Route your MIDI keyboard to Tyros Arranger from the DAW's MIDI track/input.
- Set the keyboard split point with the SPLIT control. Notes below the split are used for arranger chord detection; notes at/above the split are sent to the selected LIVE MIDI TRACK.
- Load a VSTi on that track, select it in LIVE MIDI TRACK, and enable REC ARM. The selected hosted instrument receives the live right-hand notes and its audio is mixed into the plug-in output.
- Use EXPORT MIDI to save the recorded right-hand performance for the selected track as a Standard MIDI file. Recording is held in memory for the current plug-in session; export it before closing the project.
- Left-hand chord recognition remains active independently of REC ARM and controls arranger transposition.

The plug-in receives MIDI from its host. In a DAW, make sure the MIDI track is routed to Tyros Arranger and that input monitoring is enabled. Standalone MIDI-device routing depends on the JUCE standalone wrapper/device configuration and has not been validated in this build environment.

### Asynchronous instrument loading

VST3/VST2 instrument creation and `prepareToPlay()` are performed on a dedicated background worker, not on the DAW/editor message thread. The audio callback uses a short-lived instance-lifetime lock while processing or replacing an instrument, preventing an instance from being destroyed while it is in use. The instrument is assigned to its track when initialization completes. Its optional graphical editor is opened separately by the track menu, so a faulty or slow plug-in editor does not block the instrument-loading operation.

## Piano keyboard and resizable interface

- The editor includes an interactive five-octave on-screen MIDI keyboard covering C2-C7.
- Pressing or dragging across keys sends MIDI note-on/note-off events through the arranger's existing live-input path.
- The complete interface can be resized smoothly. Its original layout proportions are preserved, and all controls, track strips, display elements, and the piano keyboard scale together.
- The editor keeps a fixed aspect ratio so the controls do not become stretched or distorted.


## Mixer monitoring and channel control
- Each of the 16 mixer strips has an independent SOLO and MUTE toggle. Multiple SOLO buttons can be active; when at least one SOLO is active, only soloed tracks reach the master output.
- Per-track peak meters show the actual generated/hosted audio level after the channel volume control, with a short release tail. Metering remains independent per track for the built-in synth and hosted VST instruments.
- Track labels remain visible above the controls.


## Aktualizacja interfejsu — panel keyboardowy 3D

Interfejs otrzymał ciemną, metaliczną obudowę w stylu profesjonalnego keyboardu, podświetlany ekran, wydzielone sekcje panelu sterowania oraz bardziej przestrzenne suwaki z metalicznymi nakładkami. Mierniki poziomu są pionowe i umieszczone obok suwaków; mają segmentowe diody LED w kolorach zielonym, żółtym i czerwonym oraz znacznik Peak Hold. Przyciski SOLO i MUTE mają odrębne podświetlenie stanów aktywnych.

To jest aktualizacja kodu źródłowego projektu. Kompilacja VST3/Standalone wymaga środowiska JUCE oraz kompilatora dla docelowego systemu.


## Meter and style voice setup update
- Channel meters convert measured linear peak amplitude to a -54 dBFS to 0 dBFS display range. The LED ladder fills from the bottom upward: green at low levels, amber at higher levels, red near full scale.
- Yamaha-style channel labels follow the common SFF part order: RHY1, RHY2, BASS, CHD1, CHD2, PAD, PHR1, PHR2.
- Program Change and bank-select controller events from the embedded MIDI stream are forwarded to hosted instruments and the plug-in MIDI output. Mixer labels show the detected Program Change number for each channel when present.
- Yamaha-specific CASM voice metadata is not decoded yet. A displayed Program Change is the MIDI program number from the embedded SMF stream, not a guaranteed Yamaha MegaVoice/Super Articulation preset name.
- VST2 scanning/hosting is conditional on the external legacy SDK. If enabled, JUCE enumerates `.dll` modules in the default and user-selected VST2 folders, classifies instrument/effect entries, and stores the resulting plug-in descriptions with VST3 entries. VST2 folders remain saved even in VST3-only builds. A marker file records the DLL being queried; if the host process is interrupted during a VST2 scan, that DLL is added to a persistent skip list on the next launch to avoid repeatedly crashing on the same module. This is crash-loop mitigation, not process isolation: a first-time faulty DLL can still terminate the DAW during an in-process scan.


## VSTi per-track routing update
- Hosted VSTi instances retain their own declared audio bus layout; the host no longer forces every instrument to 0-in/2-out or enables every auxiliary bus.
- Audio processing allocates the JUCE input-plus-output channel buffer from the instance's actual channel counts and mixes mono/stereo outputs safely into the host output.
- Each arranger lane sends its own MIDI to its hosted single-part instrument on MIDI channel 1. This addresses common VSTi presets that only listen on channel 1 while the arranger's external MIDI output preserves the original style/live MIDI channels.
- Style Note On/Off, Program Change, controllers, pitch wheel, aftertouch and channel pressure are forwarded to the hosted instrument.
- The front panel uses a more restrained professional keyboard palette, clearer channel-bay labeling and retains the wide low-profile layout, physical-style faders, adjacent vertical LED meters and five-octave keyboard.

These changes are source-level updates. They still require a Windows/JUCE build and real DAW tests with mono, stereo and multi-bus VSTi instruments.


## Optional VST2 DLL hosting

The default build remains VST3-only. To enable VST2, provide the legacy VST2 headers from an SDK you are authorized to use:

```powershell
cmake -B build -DCMAKE_BUILD_TYPE=Release -DTYROS_ENABLE_VST2=ON -DVST2_SDK_DIR="D:/SDKs/VST2"
cmake --build build --config Release --target TyrosArrangerVST_VST3
```

The SDK root must contain `pluginterfaces/vst2.x/aeffect.h` and `pluginterfaces/vst2.x/aeffectx.h`. The SDK is not bundled in this repository or distributed in the plugin package. 32-bit VST2 DLLs cannot be loaded by a 64-bit build. The VST2 settings window includes a control to clear the interrupted-scan DLL blacklist when you want to retry a skipped module.
