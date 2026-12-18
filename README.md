# DJ Igniter Pro

An original Windows-first, four-deck DJ application. This project does not use VirtualDJ code or assets.

## Prototype 0.1.0

- Four independent local-audio decks.
- Load audio files supported by JUCE's enabled audio format readers.
- Play and stop each deck independently.
- Individual deck level controls and a master level.
- Dark interface with DJ Igniter gold accents.
- Automated Windows installer packaging through GitHub Actions.

**This is an early playback prototype, not yet a complete professional DJ system.** BPM/key analysis, beat sync, jog wheels, scratching, hot cues, loops, beat jumps, waveforms, effects, sampler, recording, broadcasting, video/karaoke, lighting, MIDI/HID/OSC mappings, online services and mobile remote are future development work.

## Build on Windows

Requirements: Git, CMake 3.22+, Visual Studio 2022 C++ build tools (MSVC) and Windows SDK.

\`\`\`powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
\`\`\`

The first configure downloads JUCE 8.0.6. Internet access is needed for this initial download.

## Automated installer

Pushes to \`main\` run \`.github/workflows/windows-build.yml\`. When successful, open **Actions**, select the latest **Build DJ Igniter Pro for Windows** run, and download the \`DJ-Igniter-Pro-Windows-Installer\` artifact.

## Online music

Online search, streaming and offline caching are not included yet. Future integrations will use authorized provider APIs and respect their licensing and offline-use rules. Local-file playback is intended to remain available offline.

JUCE is a separate dependency with its own license: https://juce.com/legal/.
