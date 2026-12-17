#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <map>
#include <vector>
#include <algorithm>

enum class SectionType {
    Intro1, Intro2,
    MainA, MainB, MainC, MainD,
    FillA, FillB, FillC, FillD,
    Outro1, Outro2,
    Count
};

struct StyleEvent {
    double beatOffset = 0.0;
    juce::MidiMessage message;
};

struct StyleSection {
    double lengthInBeats = 4.0;
    std::vector<StyleEvent> events;
};

class StyParser {
public:
    std::map<SectionType, StyleSection> sections;

    bool loadFromFile(const juce::File& file) {
        sections.clear();
        juce::FileInputStream stream(file);
        if (!stream.openedOk()) return false;

        juce::MidiFile midiFile;
        if (!midiFile.readFrom(stream)) return false;

        double tpq = static_cast<double>(midiFile.getTimeFormat());
        if (tpq <= 0.0) tpq = 480.0;

        struct Marker { double beat; SectionType type; };
        std::vector<Marker> markers;

        for (int t = 0; t < midiFile.getNumTracks(); ++t) {
            const auto* track = midiFile.getTrack(t);
            for (int i = 0; i < track->getNumEvents(); ++i) {
                const auto& msg = track->getEventPointer(i)->message;
                if (msg.isMetaEvent() && msg.getMetaEventType() == 0x06) {
                    SectionType type;
                    if (mapMarkerToSection(msg.getTextFromTextMetaEvent(), type)) {
                        markers.push_back({ msg.getTimeStamp() / tpq, type });
                    }
                }
            }
        }

        if (markers.empty()) return false;

        std::sort(markers.begin(), markers.end(),
                  [](const Marker& a, const Marker& b) { return a.beat < b.beat; });

        for (size_t m = 0; m < markers.size(); ++m) {
            double start = markers[m].beat;
            double end = (m + 1 < markers.size()) ? markers[m + 1].beat : start + 4.0;
            StyleSection sec;
            sec.lengthInBeats = std::max(4.0, end - start);

            for (int t = 0; t < midiFile.getNumTracks(); ++t) {
                const auto* track = midiFile.getTrack(t);
                for (int i = 0; i < track->getNumEvents(); ++i) {
                    const auto& msg = track->getEventPointer(i)->message;
                    double beat = msg.getTimeStamp() / tpq;
                    int ch = msg.getChannel();
                    if (ch >= 9 && ch <= 16 && beat >= start && beat < end && (msg.isNoteOnOrOff() || msg.isController())) {
                        sec.events.push_back({ beat - start, msg });
                    }
                }
            }
            sections[markers[m].type] = std::move(sec);
        }
        return !sections.empty();
    }

private:
    static bool mapMarkerToSection(const juce::String& name, SectionType& out) {
        auto n = name.trim().toLowerCase();
        if (n == "intro a")    { out = SectionType::Intro1; return true; }
        if (n == "intro b")    { out = SectionType::Intro2; return true; }
        if (n == "main a")     { out = SectionType::MainA;  return true; }
        if (n == "main b")     { out = SectionType::MainB;  return true; }
        if (n == "main c")     { out = SectionType::MainC;  return true; }
        if (n == "main d")     { out = SectionType::MainD;  return true; }
        if (n == "fill in aa") { out = SectionType::FillA;  return true; }
        if (n == "fill in bb") { out = SectionType::FillB;  return true; }
        if (n == "fill in cc") { out = SectionType::FillC;  return true; }
        if (n == "fill in dd") { out = SectionType::FillD;  return true; }
        if (n == "ending a")   { out = SectionType::Outro1; return true; }
        if (n == "ending b")   { out = SectionType::Outro2; return true; }
        return false;
    }
};
