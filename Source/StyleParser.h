#pragma once
#include "StyParser.h"

enum class StyleVendor {
    Auto = 0,
    Yamaha = 1,
    Korg = 2,
    Roland = 3,
    GeneralMidi = 4
};

class StyleParser : public StyParser {
public:
    StyleVendor detectedVendor = StyleVendor::Auto;

    bool loadFromFile(const juce::File& file, StyleVendor preferred = StyleVendor::Auto) {
        detectedVendor = preferred;
        const juce::String ext = file.getFileExtension().toLowerCase();
        if (preferred == StyleVendor::Auto) {
            if (ext == ".sty" || ext == ".prs" || ext == ".pcs")
                detectedVendor = StyleVendor::Yamaha;
            else if (ext == ".ksc" || ext == ".sng")
                detectedVendor = StyleVendor::Korg;
            else if (ext == ".stl")
                detectedVendor = StyleVendor::Roland;
            else
                detectedVendor = StyleVendor::GeneralMidi;
        }
        const bool ok = StyParser::loadFromFile(file);
        if (ok) {
            lastDiagnostic += " [Profil: " + vendorName(detectedVendor) + "]";
        }
        return ok;
    }

    static juce::String vendorName(StyleVendor v) {
        switch (v) {
            case StyleVendor::Yamaha:      return "Yamaha SFF";
            case StyleVendor::Korg:        return "Korg";
            case StyleVendor::Roland:      return "Roland";
            case StyleVendor::GeneralMidi: return "GM/SMF";
            default:                       return "Auto";
        }
    }
};
