#pragma once
#include <juce_core/juce_core.h>
#include <set>
#include <vector>

enum class ChordRecognitionMode {
    SingleFinger = 0,
    Fingered = 1,
    FullKeyboard = 2
};

struct DetectedChord {
    int root = 0;           // 0 = C, 1 = C#, ... 11 = B
    int bass = 0;           // Najnizsza nuta (dla akordow slash)
    juce::String name = "-";
    bool valid = false;
};

class ChordDetector {
public:
    DetectedChord detect(const std::set<int>& heldNotes,
                         ChordRecognitionMode mode = ChordRecognitionMode::SingleFinger) const {
        DetectedChord result;
        if (heldNotes.empty()) return result;

        result.bass = (*heldNotes.begin()) % 12;
        std::set<int> pitchClasses;
        for (int n : heldNotes) pitchClasses.insert(n % 12);

        static const char* noteNames[] = {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};

        if (pitchClasses.size() == 1) {
            result.root = *pitchClasses.begin();
            result.bass = result.root;
            result.valid = true;
            result.name = juce::String(noteNames[result.root]);
            return result;
        }

        if (mode == ChordRecognitionMode::SingleFinger && pitchClasses.size() == 2) {
            const int first = *pitchClasses.begin();
            const int second = *std::next(pitchClasses.begin());
            const int interval = (second - first + 12) % 12;
            result.root = first;
            result.bass = result.bass;
            result.valid = true;
            if (interval == 3 || interval == 9) {
                result.name = juce::String(noteNames[first]) + "m";
            } else if (interval == 5) {
                result.name = juce::String(noteNames[first]) + "sus4";
            } else {
                result.name = juce::String(noteNames[first]);
            }
            if (result.bass != result.root)
                result.name += "/" + juce::String(noteNames[result.bass]);
            return result;
        }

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

        for (int root : pitchClasses) {
            for (const auto& p : patterns) {
                bool match = true;
                for (int iv : p.intervals) {
                    if (pitchClasses.find((root + iv) % 12) == pitchClasses.end()) {
                        match = false;
                        break;
                    }
                }
                if (match && (mode == ChordRecognitionMode::FullKeyboard || pitchClasses.size() == p.intervals.size())) {
                    result.root = root;
                    result.valid = true;
                    result.name = juce::String(noteNames[root]) + p.suffix;
                    if (result.bass != result.root)
                        result.name += "/" + juce::String(noteNames[result.bass]);
                    return result;
                }
            }
        }

        // Fallback for FullKeyboard / non-standard voicings: lowest note as root
        result.root = result.bass;
        result.valid = true;
        result.name = juce::String(noteNames[result.root]);
        return result;
    }
};
