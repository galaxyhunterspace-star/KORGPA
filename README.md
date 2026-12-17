# Tyros Arranger VST3 (Yamaha Tyros Style + VST3 & VST2 .dll Hosting)

- Rozpoznaje markery stylów Yamahy Tyros / PSR oraz posiada tryb awaryjny dla plików MIDI/STY bez markerów.
- Obsługuje 16 ścieżek, transpozycję STT oraz skanowanie i ładowanie zarówno instrumentów VST3, jak i starszych wtyczek VST2 (.dll) z wielu lokalizacji (w tym z katalogów używanych w PreSonus Studio One).
- Uwaga: dla kompilacji obsługi VST2 w JUCE 8 na runnerze GitHub Actions wymagany jest nagłówek `pluginterfaces/vst2.x/aeffect.h` (z VST2 SDK) udostępniony np. przez zmienną środowiskową / ścieżkę include (`JUCE_VST2_SDK_PATH` lub `VST2SDKPATH`) albo lokalny katalog `ThirdParty/VST2_SDK`.
