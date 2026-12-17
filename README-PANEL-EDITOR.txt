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

PANEL RESIZING / LAYOUT REFINEMENT
---------------------------------
Panel resizing now changes the frame geometry without scaling the individual
controls. Buttons, labels, sliders and track selectors keep their intended
control dimensions; their positions are recalculated inside each panel. The
mixer strips are redistributed across the available width, the main display
reflows its screen content, and the keyboard keeps a fixed key-bed height while
using the available panel width. Minimum panel dimensions protect controls from
being compressed into overlapping or unreadable layouts. Drag deltas are
normalized against the plug-in window scale so frame movement and resizing
remain consistent at different editor sizes.


Arranger start modes
--------------------
- START: BUTTON: playback is controlled by START / STOP (or DAW sync).
- HOLD TO PLAY: the first left-hand key starts playback; it stops only when the
  last held left-hand key is released. Holding a multi-note chord keeps it playing.
- PLAY UNTIL STOP: the first left-hand key starts playback; releasing keys does
  not stop it. Playback continues until STOP is pressed.
Right-hand notes never trigger arranger start or stop.


MIXER FADER LAYOUT UPDATE
The 16 mixer faders now expand vertically with the mixer panel height. Each strip keeps compact track-name, SOLO/MUTE and voice-selection controls, while the fader rails and adjacent LED meters use the remaining vertical space. The mixer panel starts taller to provide longer faders immediately.


Per-track octave transpose: each of the 16 mixer strips has a selector (- OCT / 0 / + OCT). It shifts that arranger part by -12, 0, or +12 semitones. Channel 10 percussion is intentionally left unchanged to preserve drum-note mapping.

Per-track octave transpose: each of the 16 mixer strips has a selector (- OCT / 0 / + OCT). It shifts pitched arranger parts by -12, 0, or +12 semitones. RHY1 and RHY2 are kept unchanged to preserve their drum-note maps.


SPLIT POINT MARKER
- The rotary SPLIT control has been removed from the Master panel.
- A draggable triangular split marker is now placed immediately above the on-screen keyboard.
- Drag the triangle horizontally to choose the first note assigned to the right hand; notes below it belong to the left hand.
- The current split note is displayed beside the marker and updates the processor split point immediately.
- The marker follows the keyboard when the keyboard panel is moved or resized.
