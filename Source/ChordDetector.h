#pragma once
#include <juce_core/juce_core.h>
#include <set>
#include <vector>

struct DetectedChord {
    int root = 0;           // 0 = C, 1 = C#, ... 11 = B
    int bass = 0;           // Najnizsza nuta (dla akordow slash)
    juce::String name = "-";
    bool valid = false;
};

class ChordDetector {
public:
    DetectedChord detect(const std::set<int>& heldNotes) const {
        DetectedChord result;
        if (heldNotes.empty()) return result;

        result.bass = (*heldNotes.begin()) % 12;
        std::set<int> pitchClasses;
        for (int n : heldNotes) pitchClasses.insert(n % 12);

        struct Pattern { std::vector<int> intervals; const char* suffix; };
        const std::vector<Pattern> patterns = {
            {{0, 4, 7, 11}, "maj7"},
            {{0, 4, 7, 10}, "7"},
            {{0, 3, 7, 10}, "m7"},
            {{0, 3, 6, 10}, "m7b5"},
            {{0, 4, 7, 9},  "6"},
            {{0, 3, 7, 9},  "m6"},
            {{0, 4, 7},     ""},
            {{0, 3, 7},     "m"},
            {{0, 3, 6},     "dim"},
            {{0, 4, 8},     "aug"},
            {{0, 2, 7},     "sus2"},
            {{0, 5, 7},     "sus4"}
        };

        static const char* noteNames[] = {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};

        // Single-finger arranger input: one key establishes a major chord
        // whose root and bass are the played note. Without this case the
        // detector only accepted three- and four-note chord shapes.
        if (pitchClasses.size() == 1) {
            result.root = *pitchClasses.begin();
            result.bass = result.root;
            result.valid = true;
            result.name = juce::String(noteNames[result.root]);
            return result;
        }

        for (int root : pitchClasses) {
            for (const auto& p : patterns) {
                bool match = true;
                for (int iv : p.intervals) {
                    if (pitchClasses.find((root + iv) % 12) == pitchClasses.end()) {
                        match = false;
                        break;
                    }
                }
                if (match && pitchClasses.size() == p.intervals.size()) {
                    result.root = root;
                    result.valid = true;
                    result.name = juce::String(noteNames[root]) + p.suffix;
                    if (result.bass != result.root)
                        result.name += "/" + juce::String(noteNames[result.bass]);
                    return result;
                }
            }
        }
        return result;
    }
};
