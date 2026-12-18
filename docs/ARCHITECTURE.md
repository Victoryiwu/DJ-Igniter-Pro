# DJ Igniter Pro — Technical Architecture

## Proposed layers

1. **Application shell** — windowing, workspace/layout state, preferences, theme, localization and update flow.
2. **Audio engine** — device discovery, callback, deck graph, channel strips, routing, master bus, metering and recording taps.
3. **Deck domain** — track source, transport, tempo, pitch, beatgrid, cue points, loops, jog input and deck state.
4. **Analysis services** — metadata extraction, waveform peaks, BPM/key estimation, beatgrid and optional stem analysis. Run off the audio thread.
5. **Library service** — SQLite catalog, filesystem scanner, playlists, tags, artwork cache and removable-drive handling.
6. **Performance services** — effects graph, sampler, pad actions, MIDI/HID mapping and OSC.
7. **Media services** — audio, video, karaoke and visualizer pipelines.
8. **Integration adapters** — streaming providers, cloud sync, broadcast outputs, lighting, remote clients and AI providers.
9. **Presentation layer** — deck views, browser, mixer, pads, settings, editors and remote web UI.

## Core engineering rules
- The audio callback must not perform disk/network I/O, allocate memory, or wait on a mutex.
- UI and background services communicate with the audio engine through bounded command/state queues or atomics.
- Each provider/hardware integration is isolated behind an adapter interface.
- Persist user data and library metadata separately from transient playback state.
- Treat removable media disappearance, device changes and provider failures as normal recoverable conditions.
- Make optional advanced components independently disableable.

## Suggested repository layout
```
Source/
  App/             Application startup and windows
  Audio/           Device manager, graph, mixer, routing
  Deck/            Deck state, transport, cue/loop/beatgrid
  Analysis/        BPM, key, waveform and stem analysis
  Library/         SQLite catalog and filesystem indexing
  Effects/         Effect graph, presets and plugin hosting
  Sampler/         Sample banks and pad actions
  Video/           Video deck and visual output
  Karaoke/         Lyrics and singer rotation
  Lighting/        DMX and smart-light adapters
  Hardware/        MIDI, HID, OSC and DVS adapters
  Streaming/       Provider adapter interfaces
  Recording/       Local recording and broadcast
  Remote/          Local network remote-control service
  AI/              Optional AI-assisted workflows
  UI/              Workspaces, browser, decks and editors
  Core/            Shared domain types and utilities
Tests/
Resources/
docs/
```

## Third-party boundaries
- JUCE is the current application/audio foundation and has its own license.
- Streaming access must use official provider APIs/SDKs and honor contractual restrictions.
- VST3 support must follow Steinberg's SDK terms and each plugin's license.
- Controller/HID support must use public protocol documentation or authorized SDKs.
- AI and cloud features must be optional, with explicit user configuration for any external service.
