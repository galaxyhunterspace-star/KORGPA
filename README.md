# Tyros Arranger VST

## Latest changes
- Loading a VST instrument now opens the instrument's own plug-in editor window automatically, when the plug-in provides one.
- The track plug-in menu includes an option to reopen the instrument editor so presets/patches can be changed later.
- Closing the instrument window hides it; it remains available from the track menu.
- Instrument filtering now relies on JUCE's explicit `PluginDescription::isInstrument` flag. Audio effects are removed from the selectable plug-in list.

## Notes
- The scanner must inspect plug-in binaries to discover their metadata. Effects may therefore be examined during scanning, but they are excluded from the final instrument list.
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
