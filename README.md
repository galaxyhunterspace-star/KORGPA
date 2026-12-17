# Tyros Arranger VST

## Latest changes
- Loading a VST instrument now opens the instrument's own plug-in editor window automatically, when the plug-in provides one.
- The track plug-in menu includes an option to reopen the instrument editor so presets/patches can be changed later.
- Closing the instrument window hides it; it remains available from the track menu.
- Plug-in discovery is restricted to VST3 modules. Only descriptions explicitly marked by JUCE as instruments (`PluginDescription::isInstrument`) are added to the instrument list; audio-effect descriptions are discarded immediately.
- VST2 `.dll` scanning is disabled. JUCE's VST2 discovery has to load DLL code to identify the plug-in category, which can hang or destabilize a DAW when an effect or a faulty plug-in is encountered. The project CMake configuration also does not enable VST2 hosting.
- Scanning no longer holds the plug-in loading lock for the whole directory walk. The discovered instrument list is published in one short locked section.

## Notes
- VST3 class metadata is queried to distinguish instruments from effects. Effect classes are never added to the instrument browser or instantiated by the scan. As with any in-process VST3 metadata query, a malformed third-party VST3 module may still fail during its own factory query; such failures are caught and skipped where the plug-in format permits.
- Some plug-ins do not provide a custom graphical editor. Such plug-ins can load, but their own preset browser cannot be displayed by the host.
- The current CMake configuration enables JUCE VST3 hosting. VST2 `.dll` hosting is not enabled by this project configuration.

Build with the GitHub Actions workflow in `.github/workflows/build.yml` or configure with CMake and JUCE 8.0.4.

## Live MIDI performance and track recording

- Route your MIDI keyboard to Tyros Arranger from the DAW's MIDI track/input.
- Set the keyboard split point with the SPLIT control. Notes below the split are used for arranger chord detection; notes at/above the split are sent to the selected LIVE MIDI TRACK.
- Load a VSTi on that track, select it in LIVE MIDI TRACK, and enable REC ARM. The selected hosted instrument receives the live right-hand notes and its audio is mixed into the plug-in output.
- Use EXPORT MIDI to save the recorded right-hand performance for the selected track as a Standard MIDI file. Recording is held in memory for the current plug-in session; export it before closing the project.
- Left-hand chord recognition remains active independently of REC ARM and controls arranger transposition.

The plug-in receives MIDI from its host. In a DAW, make sure the MIDI track is routed to Tyros Arranger and that input monitoring is enabled. Standalone MIDI-device routing depends on the JUCE standalone wrapper/device configuration and has not been validated in this build environment.

### Asynchronous instrument loading

VST3 instrument creation and `prepareToPlay()` are performed on a dedicated background worker, not on the DAW/editor message thread. The audio callback uses a short-lived instance-lifetime lock while processing or replacing an instrument, preventing an instance from being destroyed while it is in use. The instrument is assigned to its track when initialization completes. Its optional graphical editor is opened separately by the track menu, so a faulty or slow plug-in editor does not block the instrument-loading operation.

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
- VST2 scanning/hosting remains disabled in this package. Enabling it requires a compatible VST2 SDK setup for JUCE and a build configured for VST2 hosting; merely adding a DLL folder cannot activate it.


## VSTi per-track routing update
- Hosted VSTi instances retain their own declared audio bus layout; the host no longer forces every instrument to 0-in/2-out or enables every auxiliary bus.
- Audio processing allocates the JUCE input-plus-output channel buffer from the instance's actual channel counts and mixes mono/stereo outputs safely into the host output.
- Each arranger lane sends its own MIDI to its hosted single-part instrument on MIDI channel 1. This addresses common VSTi presets that only listen on channel 1 while the arranger's external MIDI output preserves the original style/live MIDI channels.
- Style Note On/Off, Program Change, controllers, pitch wheel, aftertouch and channel pressure are forwarded to the hosted instrument.
- The front panel uses a more restrained professional keyboard palette, clearer channel-bay labeling and retains the wide low-profile layout, physical-style faders, adjacent vertical LED meters and five-octave keyboard.

These changes are source-level updates. They still require a Windows/JUCE build and real DAW tests with mono, stereo and multi-bus VSTi instruments.
