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
