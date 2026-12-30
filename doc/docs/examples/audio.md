# Audio Examples

| Example | Focus |
| --- | --- |
| `audio_play` | Play a PCM buffer |
| `audio_record_play` | Record and play back |
| `opus_test` | Opus encode/decode round trip |

### audio_play

`sdk/libraries/Audio/examples/audio_play/audio_play.ino`

**Purpose:** play a PCM buffer from flash.

**Key APIs:** `Audio.begin()`, `Audio.play(data, len, timeout_ms)`.

**Behavior:** every 4 seconds the board plays `test_pcm_data` (a header with
PCM samples) and logs `hello world`.

**Notes:** `play()` starts playback, streams the buffer with a timeout and
stops. For continuous streaming use `startPlay()` + `playAsync()` +
`stopPlay()`.

### audio_record_play

`sdk/libraries/Audio/examples/audio_record_play/audio_record_play.ino`

**Purpose:** record while a key is held and play the recording back.

**Key APIs:** `Audio.begin(20)`, `startRecord(AUDIO_MAX_LEN)`, `stopRecord()`,
`readRecordAsync()`, `startPlay()`, `playAsync()`, `SoftwareKey`.

**Behavior:** hold the button on `D0` to record into a 40 KB buffer; release to
stop. Every 4 seconds the buffer is played back through the async playback
path.

**Notes:** `recordAvailable()` tells you how much PCM is ready; never read more
than the buffer holds.

### opus_test

`sdk/libraries/Opus/examples/opus_test/opus_test.ino`

**Purpose:** encode a PCM test vector to Opus and decode it back.

**Key APIs:** `System.d25Start()`, `Opus.getVersion()`, `encodeInit()`,
`encode()`, `decodeInit()`, `decode()`, `Audio.dualTomono()` /
`Audio.monoTodual()`.

**Behavior:** the example encodes 20 ms frames of the test PCM, stores the
Opus packets, then decodes and plays them every 2 seconds.

**Notes:** the encoder/decoder must agree on 16 kHz, mono and 320 samples per
frame. `opus_test` uses `OPUS_APPLICATION_VOIP` and a 16 kbps target.

## See also

- [Examples index](README.md)
- [Developer Guide](../developer_guide.md)
- [Audio and Voice API](../api_reference/audio_voice.md)
