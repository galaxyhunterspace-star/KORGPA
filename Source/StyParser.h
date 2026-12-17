#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <map>
#include <vector>
#include <algorithm>
#include <cmath>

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
    juce::String lastDiagnostic = "OK";

    bool loadFromFile(const juce::File& file) {
        sections.clear();
        lastDiagnostic = "OK";

        if (!file.existsAsFile()) {
            lastDiagnostic = "Plik nie istnieje";
            return false;
        }

        juce::FileInputStream stream(file);
        if (!stream.openedOk()) {
            lastDiagnostic = "Nie mozna otworzyc pliku";
            return false;
        }

        juce::MidiFile midiFile;
        bool readOk = midiFile.readFrom(stream);
        juce::String headerNote;

        if (!readOk) {
            const juce::int64 totalSize = stream.getTotalLength();
            const juce::int64 searchLimit = std::min<juce::int64>(totalSize, 262144);
            stream.setPosition(0);

            juce::MemoryBlock rawBuf;
            rawBuf.setSize(static_cast<size_t>(std::max<juce::int64>(0, searchLimit)));
            const size_t bytesRead = stream.read(rawBuf.getData(), static_cast<int>(rawBuf.getSize()));
            const auto* bytes = static_cast<const uint8_t*>(rawBuf.getData());

            juce::int64 mthdOffset = -1;
            for (size_t i = 0; i + 4 <= bytesRead; ++i) {
                if (bytes[i] == 'M' && bytes[i + 1] == 'T' && bytes[i + 2] == 'h' && bytes[i + 3] == 'd') {
                    mthdOffset = static_cast<juce::int64>(i);
                    break;
                }
            }

            if (mthdOffset >= 0) {
                stream.setPosition(mthdOffset);
                readOk = midiFile.readFrom(stream);
                headerNote = " [MThd@" + juce::String(mthdOffset) + "]";
            }
        }

        if (!readOk) {
            lastDiagnostic = "Nieprawidlowy naglowek SMF/STY (brak naglowka MThd)";
            return false;
        }

        double tpq = static_cast<double>(midiFile.getTimeFormat());
        if (tpq <= 0.0) tpq = 480.0;

        struct Marker { double beat; SectionType type; };
        std::vector<Marker> markers;

        for (int t = 0; t < midiFile.getNumTracks(); ++t) {
            const auto* track = midiFile.getTrack(t);
            if (track == nullptr) continue;

            for (int i = 0; i < track->getNumEvents(); ++i) {
                const auto* holder = track->getEventPointer(i);
                if (holder == nullptr) continue;
                const auto& msg = holder->message;

                if (msg.isMetaEvent() &&
                    (msg.getMetaEventType() == 0x06 || msg.getMetaEventType() == 0x01 ||
                     msg.getMetaEventType() == 0x03 || msg.getMetaEventType() == 0x04)) {
                    SectionType type;
                    if (mapMarkerToSection(msg.getTextFromTextMetaEvent(), type)) {
                        markers.push_back({ std::max(0.0, msg.getTimeStamp() / tpq), type });
                    }
                }
            }
        }

        if (markers.empty()) {
            StyleSection fallbackSec;
            double maxBeat = 4.0;
            bool foundAny = false;

            for (int pass = 0; pass < 2 && !foundAny; ++pass) {
                for (int t = 0; t < midiFile.getNumTracks(); ++t) {
                    const auto* track = midiFile.getTrack(t);
                    if (track == nullptr) continue;
                    for (int i = 0; i < track->getNumEvents(); ++i) {
                        const auto* holder = track->getEventPointer(i);
                        if (holder == nullptr) continue;
                        const auto& msg = holder->message;
                        int ch = msg.getChannel();
                        bool chMatch = (pass == 0) ? (ch >= 9 && ch <= 16) : (ch >= 1 && ch <= 16);
                        if (chMatch && (msg.isNoteOnOrOff() || msg.isController() || msg.isProgramChange())) {
                            double beat = std::max(0.0, msg.getTimeStamp() / tpq);
                            fallbackSec.events.push_back({ beat, msg });
                            if (beat > maxBeat) maxBeat = beat;
                            foundAny = true;
                        }
                    }
                }
            }

            if (!foundAny) {
                lastDiagnostic = "Brak zdarzen MIDI w stylu" + headerNote;
                return false;
            }

            fallbackSec.lengthInBeats = std::max(4.0, std::ceil(maxBeat / 4.0) * 4.0);
            for (auto& ev : fallbackSec.events) {
                ev.beatOffset = std::fmod(ev.beatOffset, fallbackSec.lengthInBeats);
            }
            sections[SectionType::MainA] = std::move(fallbackSec);
            lastDiagnostic = "Tryb awaryjny (bez markerow sekcji)" + headerNote;
            return true;
        }

        std::sort(markers.begin(), markers.end(),
                  [](const Marker& a, const Marker& b) { return a.beat < b.beat; });

        for (size_t m = 0; m < markers.size(); ++m) {
            double start = std::max(0.0, markers[m].beat);
            double end = (m + 1 < markers.size()) ? std::max(start + 4.0, markers[m + 1].beat) : (start + 4.0);

            StyleSection sec;
            sec.lengthInBeats = std::max(4.0, std::ceil((end - start) / 4.0) * 4.0);

            for (int t = 0; t < midiFile.getNumTracks(); ++t) {
                const auto* track = midiFile.getTrack(t);
                if (track == nullptr) continue;
                for (int i = 0; i < track->getNumEvents(); ++i) {
                    const auto* holder = track->getEventPointer(i);
                    if (holder == nullptr) continue;
                    const auto& msg = holder->message;
                    double beat = msg.getTimeStamp() / tpq;
                    int ch = msg.getChannel();
                    if (ch >= 1 && ch <= 16 && beat >= start && beat < end &&
                        (msg.isNoteOnOrOff() || msg.isController() || msg.isProgramChange())) {
                        sec.events.push_back({ beat - start, msg });
                    }
                }
            }

            if (sec.events.empty()) {
                for (int t = 0; t < midiFile.getNumTracks(); ++t) {
                    const auto* track = midiFile.getTrack(t);
                    if (track == nullptr) continue;
                    for (int i = 0; i < track->getNumEvents(); ++i) {
                        const auto* holder = track->getEventPointer(i);
                        if (holder == nullptr) continue;
                        const auto& msg = holder->message;
                        int ch = msg.getChannel();
                        if (ch >= 1 && ch <= 16 && (msg.isNoteOnOrOff() || msg.isController())) {
                            double b = std::fmod(std::max(0.0, msg.getTimeStamp() / tpq), sec.lengthInBeats);
                            sec.events.push_back({ b, msg });
                        }
                    }
                }
            }

            sections[markers[m].type] = std::move(sec);
        }

        if (sections.find(SectionType::MainA) == sections.end() && !sections.empty()) {
            sections[SectionType::MainA] = sections.begin()->second;
        }

        if (sections.empty()) {
            lastDiagnostic = "Nie udalo sie zbudowac sekcji stylu" + headerNote;
            return false;
        }

        lastDiagnostic = "OK (" + juce::String(static_cast<int>(sections.size())) + " sekcji)" + headerNote;
        return true;
    }

private:
    static juce::String normalizeMarkerName(const juce::String& name) {
        juce::String s = name.trim().toLowerCase();
        s = s.replaceCharacter('_', ' ').replaceCharacter('-', ' ').replaceCharacter('/', ' ');
        while (s.contains("  "))
            s = s.replace("  ", " ");
        return s.trim();
    }

    static bool mapMarkerToSection(const juce::String& name, SectionType& out) {
        const auto n = normalizeMarkerName(name);
        if (n.isEmpty()) return false;

        if (n == "intro a" || n == "intro 1" || n == "intro i" || n == "prologue" ||
            n.startsWith("intro 1") || n.startsWith("intro a")) {
            out = SectionType::Intro1; return true;
        }
        if (n == "intro b" || n == "intro 2" || n == "intro ii" || n == "intro c" || n == "intro 3" ||
            n.startsWith("intro 2") || n.startsWith("intro b") || n.startsWith("intro c")) {
            out = SectionType::Intro2; return true;
        }

        if (n == "main a" || n == "var 1" || n == "variation 1" || n.startsWith("main a")) {
            out = SectionType::MainA; return true;
        }
        if (n == "main b" || n == "var 2" || n == "variation 2" || n.startsWith("main b")) {
            out = SectionType::MainB; return true;
        }
        if (n == "main c" || n == "var 3" || n == "variation 3" || n.startsWith("main c")) {
            out = SectionType::MainC; return true;
        }
        if (n == "main d" || n == "var 4" || n == "variation 4" || n.startsWith("main d")) {
            out = SectionType::MainD; return true;
        }

        if (n == "fill in aa" || n == "fill a" || n == "fill 1" || n == "fill ba" ||
            n.startsWith("fill in aa") || n.startsWith("fill a")) {
            out = SectionType::FillA; return true;
        }
        if (n == "fill in bb" || n == "fill b" || n == "fill 2" || n == "fill ab" ||
            n.startsWith("fill in bb") || n.startsWith("fill b")) {
            out = SectionType::FillB; return true;
        }
        if (n == "fill in cc" || n == "fill c" || n == "fill 3" || n == "break" ||
            n.startsWith("fill in cc") || n.startsWith("fill c")) {
            out = SectionType::FillC; return true;
        }
        if (n == "fill in dd" || n == "fill d" || n == "fill 4" ||
            n.startsWith("fill in dd") || n.startsWith("fill d")) {
            out = SectionType::FillD; return true;
        }

        if (n == "ending a" || n == "ending 1" || n == "outro 1" || n == "outro a" ||
            n.startsWith("ending a") || n.startsWith("ending 1")) {
            out = SectionType::Outro1; return true;
        }
        if (n == "ending b" || n == "ending c" || n == "ending 2" || n == "ending 3" ||
            n == "outro 2" || n == "outro b" || n.startsWith("ending b") ||
            n.startsWith("ending 2") || n.startsWith("ending c")) {
            out = SectionType::Outro2; return true;
        }

        return false;
    }
};
