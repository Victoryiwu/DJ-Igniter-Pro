# DJ Igniter Pro — Complete Product Specification

## Product goal
Build an original, Windows-first professional DJ workstation with a workflow and capability target comparable to a mature professional DJ platform. This is a product target, not a claim that every feature is already implemented.

## Product principles
- Local music playback must work without an internet connection.
- Four decks are the default workspace; the engine and UI should not hard-code a four-deck maximum.
- Audio processing must be real-time safe: no file I/O, heap allocation, blocking locks, or network requests on the audio callback.
- Every online provider integration must use its approved API/SDK and comply with its playback, caching, territory, and account rules.
- Hardware support must use documented MIDI/HID/OSC protocols and vendor SDKs where required.
- AI functions must be optional and must not interrupt live audio.
- Features must be testable independently and exposed through a consistent user interface.

## Feature target

### Decks and mixing
- Four-deck default layout, scalable deck count, independent transport and channel controls.
- Waveforms, beatgrid editor, BPM and musical-key analysis, variable-tempo beatgrids.
- Pitch/tempo control, key lock, beat sync, quantization, jog-wheel interaction and scratching.
- Hot cues, saved loops, loop rolls, beatjump, cue preview and headphone cueing.
- Channel EQ, filters, gain, crossfader curves, master output, limiter and audio-device routing.
- Sandbox/pre-listen mode and per-deck audio routing.

### Stems and performance
- Vocal, drums, bass and instrument stem separation with optional analysis cache.
- Stem level controls, stem-specific effects and stem-to-sampler capture.
- Performance pad pages: hot cues, loops, rolls, slicer, beatjump, stems and sampler.
- Scratch training/visualization tools.

### Effects and sampler
- Built-in effect host with tempo sync, parameter control, effect chains and user presets.
- VST3 hosting subject to plugin licensing and platform compatibility.
- Multi-bank sampler for one-shots, loops and supported media.
- Sample quantization, sync, gain, routing and recording.

### Library and preparation
- Local library indexing for internal drives, USB drives and external disks.
- Metadata, artwork, playlists, smart crates, search, filters and duplicate detection.
- BPM/key/beatgrid/POI/tag editors and track preparation.
- USB export with compatible metadata where target hardware formats permit.
- Optional cloud sync for library data, playlists and cue metadata.

### Online music
- Provider adapter architecture for approved streaming catalogs.
- Search, browse, account linking and playback only where each provider permits.
- Offline availability only where the provider explicitly authorizes it; never bypass DRM or download restrictions.
- Provider availability, territories, subscriptions and APIs may change.

### Video, karaoke and lighting
- Video deck pipeline, transitions, shaders and visualizers.
- Karaoke formats, lyrics display, singer rotation and pitch/key controls.
- DMX and supported smart-lighting integrations through documented protocols and compatible hardware.

### Hardware and connectivity
- MIDI learn and mapping editor, supported HID devices and controller profiles.
- OSC input/output, DVS/timecode support where compatible interfaces and licensing permit.
- Ableton Link or other documented tempo-sync integrations.
- Audio interfaces, ASIO/WASAPI device configuration and multi-output routing.

### Live, remote and AI
- Audio recording, track splitting and supported output formats.
- Broadcast output through supported streaming protocols/services.
- Mobile/tablet remote interface, guest song-request QR page and local network pairing.
- AI-assisted set building, track suggestions, voice drops, lyric transcription/censoring and karaoke generation.
- AI-generated mapping assistance with validation and a safe preview before applying mappings.

## Delivery and acceptance
A feature is complete only when it has implementation, UI, error handling, tests or a documented hardware/provider validation procedure, and a Windows build. A screen or placeholder alone does not count as implementation.

## Current status
The existing 0.1.0 executable is an early local-audio playback prototype. The specification above defines the intended complete product; it is not a list of currently available features.
