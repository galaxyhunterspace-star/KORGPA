Tyros Arranger – movable/resizable panel layout

This source revision replaces content-zoom grips with six independent panel frames:
1. Master / Performance
2. 16-part Mixer
3. Main Display
4. Voice / Tempo / Registration
5. Style Control / Arranger Sections
6. Performance Keyboard

Drag the small handle at the top-left of a panel to move the complete panel.
Drag the bottom-right corner handle to change that panel's width and height.
Controls are repositioned and resized relative to their panel frame.

Build using the repository's existing GitHub Actions workflow or:
cmake --build build --config Release --target TyrosArrangerVST_VST3

Source archive only; Windows/MSBuild compilation has not been run here.

Arranger start trigger
----------------------
The right-side START mode selector offers:
- START: BUTTON (default): style playback starts with START / STOP.
- START: KEYBOARD: the first left-hand key press below the SPLIT point starts
  style playback automatically. Right-hand melody notes do not trigger start.
The START / STOP button remains available in either mode, and DAW MIDI Start
continues to work when DAW SYNC is enabled.
