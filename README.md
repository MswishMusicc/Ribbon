# RIBBONS by W.I.S.H

A vintage ribbon microphone plugin with reverb and echo, in polished gold on pitch black. VST3 for Windows, VST3 and Audio Unit for Mac.

**Download:** open **Releases** on this page and get the Windows or Mac zip, then follow `INSTALL.txt`.

- **Microphones:** Vintage 44, Classic 77, Modern Active, Studio Gold, W.I.S.H Signature
- **Tone:** RIBBON, BODY, AIR / SILK, PRESENCE, PROXIMITY, INPUT, OUTPUT
- **Switches:** Figure-8 / Cardioid, Low Cut, -10 dB Pad, Phase Invert, Auto Gain, Zero Latency
- **Reverb:** Small Room, Vocal Booth, Concert Hall, Cathedral, Plate Gold
- **Echo:** tempo sync, feedback, filter, ping-pong

The microphones are original tone curves inspired by classic ribbon designs. They are not measurements of, or endorsed by, any microphone maker.

## Building
Every push to `main` builds, tests and publishes the plugin through GitHub Actions. To build it yourself: `cmake -S . -B build && cmake --build build --config Release`.

Built with [JUCE](https://juce.com) (AGPLv3 or a JUCE licence: check which one applies before selling). Fonts: Cinzel and Poppins, SIL Open Font License, in `Assets`.
