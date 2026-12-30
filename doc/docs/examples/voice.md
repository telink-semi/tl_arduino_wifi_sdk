# Voice Examples

| Example | Focus |
| --- | --- |
| `voice_wakeup` | Wake-word state machine |
| `voice_collection` | Upload recorded voice |
| `ino_assistant` | Opus-compressed assistant protocol |

### voice_wakeup

`sdk/libraries/VoiceWakeup/examples/voice_wakeup/voice_wakeup.ino`

**Purpose:** run the wake-word state machine with the D25 coprocessor.

**Key APIs:** `System.d25Start()`, `VoiceWakeup.begin(labels, count, target,
model)`, `registerOnStartSpeak()`, `registerOnProcSpeak()`,
`registerOnStopSpeak()`, `playInterrupt()`.

**Behavior:** starts the voice FSM with categories `silence/unknown/yes/no`,
logs state transitions, and lets the button (GPIO4) interrupt the prompt.

**Notes:** pass `NULL` as `modelData` to use the built-in model; otherwise
provide the model blob expected by the firmware.

### voice_collection

`sdk/libraries/VoiceWakeup/examples/voice_collection/voice_collection.ino`

**Purpose:** stream recorded voice to a server over WebSocket for collection.

**Key APIs:** `Audio.begin(samples, rate)`, `Audio.startRecord()`,
`readRecordAsync()`, `Audio.dualTomono()`, `WebSocketClient::addHeader()`,
`StreamController`.

**Behavior:** hold the button to record. The sketch sends `<RST><PCM` tags,
streams mono PCM frames, appends `<END` on release. The server must accept the
`/voice-collection` path and the `user`/`apiKey` headers.

### ino_assistant

`sdk/libraries/InoAssistant/examples/ino_assistant/ino_assistant.ino`

**Purpose:** send microphone audio to the assistant server and play the reply,
with Opus-compressed uplink/downlink.

**Key APIs:** `Opus.encodeInit()`, `Opus.encode()`, `Opus.decodeInit()`,
`Opus.decode()`, tags `<OPS`/`<TXT`/`<PLY`/`<STP`, `StreamController`,
`RingBuffer`.

**Behavior:** records 16 kHz mono frames and encodes each 20 ms frame to Opus,
then wraps every frame as `0xAA | len | opus | sum | 0x55` before sending it.
Incoming `<OPS` data is parsed with the same packet format (re-sync on `0xAA`,
drop the frame when the tail or checksum mismatches) and played through the
audio ring; `<TXT` text is printed, `<PLY` starts playback and `<STP` stops it.

## See also

- [Examples index](README.md)
- [Developer Guide](../developer_guide.md)
- [Audio and Voice API](../api_reference/audio_voice.md)
