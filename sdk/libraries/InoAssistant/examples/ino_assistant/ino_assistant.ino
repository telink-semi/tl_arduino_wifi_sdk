#include "WiFiCommon.h"
#include "WebSocketCommon.h"
#include "StreamController.h"
#include "HardwareAudio.h"
#include "SoftwareKey.h"
#include "WiFiConfigure.h"
#include "OpusCommon.h"

#define SERVER_IP_ADDR "43.139.230.138"
#define SERVER_PORT    4567
#define KEY_CONTRL_PIN     GPIO4
#define KEY_VOL_UP_PIN     GPIO0
#define KEY_VOL_DOWN_PIN   GPIO1

#define SAMPLE_RATE       16000
#define SAMPLES_PER_FRAME 320 //20ms@16kHz
#define OPUS_BITRATE      16000

#define TAG_OPS "<OPS"
#define TAG_TXT "<TXT"
#define TAG_RST "<RST"
#define TAG_END "<END"
#define TAG_PLY "<PLY"
#define TAG_STP "<STP"
#define TAG_VOL "<VOL"

// software volume, 0.0 ~ 1.0
#define VOLUME_DEFAULT    0.1f
#define VOLUME_MIN        0.1f
#define VOLUME_MAX        1.0f
#define VOLUME_STEP       0.1f

// OPUS packet format (v0.1.0, uplink and downlink are the same):
// 0xAA | len(1 byte, opus frame length) | opus frame | sum(1 byte) | 0x55
#define OPUS_PACKET_HEAD      0xAA
#define OPUS_PACKET_TAIL      0x55
#define OPUS_PACKET_OVERHEAD  4     // head + len + sum + tail
#define OPUS_FRAME_MAX_LEN    255
#define OPUS_PACKET_MAX_LEN   (OPUS_FRAME_MAX_LEN + OPUS_PACKET_OVERHEAD)
// the encoder runs in VBR mode, a transient frame can exceed the average
// bitrate (OPUS_BITRATE * SAMPLES_PER_FRAME / SAMPLE_RATE / 8 = 40 bytes),
// so the buffer is sized for the largest frame the packet can carry
#define OPUS_DATA_LEN         OPUS_FRAME_MAX_LEN

typedef enum {
  RECORD_IDLE,
  RECORD_START,
  RECORD_SND_DATA,
  RECORD_END,
}record_state_t;

typedef struct {
  record_state_t state;
  uint32_t frameCnt;
}record_context_t;

uint32_t testTime;
WebSocketClient client;

StreamController streamCtl(1024);
record_context_t recordContext;
String playText;
SoftwareKey button(KEY_CONTRL_PIN);
SoftwareKey volUpKey(KEY_VOL_UP_PIN);
SoftwareKey volDownKey(KEY_VOL_DOWN_PIN);

uint8_t pcm_buffer[SAMPLES_PER_FRAME * 2 * 2]; // 2 bytes per channel, 2 channels
uint8_t opus_enc_buffer[OPUS_DATA_LEN];
uint8_t opus_packet_buffer[OPUS_PACKET_MAX_LEN];
uint16_t mono_write_index = 0;
RingBuffer opus_buffer(4096);

#define MONO_WRITE_MAX (sizeof(pcm_buffer) >> 1)

// pack the opus frame into the 0xAA packet, return the packet length, 0 means failed
static size_t opusPacketPack(const uint8_t *opus, size_t opus_len, uint8_t *packet, size_t packet_size) {
  if(!opus || !packet || (opus_len > OPUS_FRAME_MAX_LEN) || ((opus_len + OPUS_PACKET_OVERHEAD) > packet_size)) {
    return 0;
  }

  uint32_t sum = 0;
  packet[0] = OPUS_PACKET_HEAD;
  packet[1] = (uint8_t)opus_len;
  memcpy(&packet[2], opus, opus_len);
  for(size_t i = 0; i < opus_len; i++) {
    sum += opus[i];
  }
  packet[2 + opus_len] = (uint8_t)(sum & 0xFF);
  packet[3 + opus_len] = OPUS_PACKET_TAIL;

  return opus_len + OPUS_PACKET_OVERHEAD;
}

// parse one 0xAA packet from opus_buffer, the packet is kept in the buffer until it is popped by the caller.
// out of sync bytes are dropped, and an incomplete packet waits for the following data.
static bool opusPacketPeek(uint8_t *packet, size_t packet_size, size_t *packet_len) {
  size_t avail = opus_buffer.available();
  if(avail < (OPUS_PACKET_OVERHEAD + 1)) {
    return false;
  }

  if(avail > packet_size) avail = packet_size;
  size_t copyLen = opus_buffer.copy(packet, avail);
  if(copyLen < 2) return false;

  size_t skip = 0;
  while((skip < copyLen) && (packet[skip] != OPUS_PACKET_HEAD)) {
    skip++;
  }
  if(skip) {
    opus_buffer.pop(skip);
    return false;
  }

  size_t opus_len = packet[1];
  size_t frame_len = opus_len + OPUS_PACKET_OVERHEAD;
  if(copyLen < frame_len) {
    return false;
  }

  uint32_t sum = 0;
  for(size_t i = 0; i < opus_len; i++) {
    sum += packet[2 + i];
  }

  if((packet[frame_len - 1] != OPUS_PACKET_TAIL) || (packet[2 + opus_len] != (uint8_t)(sum & 0xFF))) {
    opus_buffer.pop(1);
    return false;
  }

  *packet_len = frame_len;
  return true;
}

static void onPLYBegin(void) {
  // log_i("onPLYBegin");
  opus_buffer.clear();
  if(!Opus.decodeInit(1, SAMPLE_RATE, SAMPLES_PER_FRAME)) {
    log_e("Opus.decodeInit failed");
  }
  Audio.startPlay(AUDIO_MAX_LEN);
}

static void onSTPBegin(void) {
  // log_i("onPCMEnd");
  Audio.stopPlay();
}

static size_t onVOLRecv(void *data, size_t len) {
  if((len == 1) && data) {
    uint8_t vol = *((uint8_t *)data);
    if(vol > 100) {
      vol = 100;
    }
    Audio.setVolume((float)vol / 100.0f);
    log_i("volume: %d%%", vol);
  }
  return len;
}

static size_t onOPSRecv(void *data, size_t len) {
  // log_d("onOPSRecv, len:%d, opus_buffer:%d", len, opus_buffer.freeSize());
  if(recordContext.state == RECORD_IDLE) {
    return opus_buffer.push(data, len);
  } 
  
  return len;
}

static void onTXTBegin(void) {
  // log_i("onTXTBegin");
  playText.clear();
}

static size_t onTXTRecv(void *data, size_t len) {
  // log_i("onPCMRecv");
  char buffer[256];
  char *ptr = (char *)data;
  size_t rw_len;
  size_t total_len = 0;
  while(len) {
    rw_len = (len > 255)? 255: len;
    memcpy(buffer, ptr, rw_len);
    buffer[rw_len] = '\0';
    playText += buffer;
    len -= rw_len;
    ptr += rw_len;
    total_len += rw_len;
  }
  return total_len;
}

static void onTXTEnd(void) {
  // log_i("onTXTEnd");
  log_i("%s", playText.c_str());
}

void recordHandle() {
  uint32_t recordLen;
  size_t outLen = 0;

  if(recordContext.state == RECORD_SND_DATA || recordContext.state == RECORD_END) {
    /* Drain every complete frame: one frame per loop() call would let the record
     * ring buffer overflow and drop audio. */
    while(true) {
      recordLen = sizeof(pcm_buffer);
      if((Audio.recordAvailable() < recordLen) || (client.availableForWrite() < (int)(recordLen >> 1))) break;
      recordLen = Audio.readRecordAsync(pcm_buffer, recordLen);
      recordLen = Audio.dualTomono(pcm_buffer, recordLen);
      if(!Opus.encode(pcm_buffer, recordLen, opus_enc_buffer, sizeof(opus_enc_buffer), &outLen)) {
        log_e("Opus.encode failed");
        break;
      }
      size_t packetLen = opusPacketPack(opus_enc_buffer, outLen, opus_packet_buffer, sizeof(opus_packet_buffer));
      if(packetLen == 0) {
        log_e("Opus packet pack failed, len:%d", outLen);
        break;
      }
      client.write(opus_packet_buffer, packetLen);
      recordContext.frameCnt += 1;
    }

    if(recordContext.state == RECORD_END) {
      recordLen = client.availableForWrite();
      if(recordLen >= TAG_LENGTH) {
        recordLen = TAG_LENGTH;
        client.write((uint8_t *)TAG_END, recordLen);
        recordContext.state = RECORD_IDLE;
        log_d("recordHandle -> total: %d", recordContext.frameCnt);
      }
    }

  } else if(recordContext.state == RECORD_START) {
    recordLen = client.availableForWrite();
    if(recordLen >= 2 * TAG_LENGTH) {
      recordLen = TAG_LENGTH;
      client.write((uint8_t *)TAG_RST, recordLen);
      client.write((uint8_t *)TAG_OPS, recordLen);
      recordContext.state = RECORD_SND_DATA;
      recordContext.frameCnt = 0;
      if(!Opus.encodeInit(1, SAMPLE_RATE, SAMPLES_PER_FRAME, OPUS_APPLICATION_RESTRICTED_LOWDELAY, OPUS_BITRATE, 4, true)) {
        log_e("Opus.encodeInit failed");
      }
    }
  }
}

void streamHandle(void *para) {
  (void)para;
  uint8_t buffer[256];
  uint32_t rwLen;
  while(client.available() > 0) {
    
    rwLen = streamCtl.freeSize();
    // log_i("client.available:<free:%d>, <available:%d>", rwLen, client.available());
    if(rwLen == 0) break;
    rwLen = (rwLen > sizeof(buffer))? sizeof(buffer): rwLen;
    rwLen = client.read(buffer, rwLen);
    if(rwLen == 0) break;

    streamCtl.input(buffer, rwLen);
  }

  streamCtl.handleLoop();
}

void playHandle() {
  static uint8_t packet[OPUS_PACKET_MAX_LEN];
  size_t packetLen = 0;

  if(recordContext.state == RECORD_IDLE) {
    if((Audio.playFreeSize() >= sizeof(pcm_buffer)) && opusPacketPeek(packet, sizeof(packet), &packetLen)) {
      opus_buffer.pop(packetLen);

      size_t opus_len = packet[1];
      size_t outLen = 0;
      // log_d("opus_packet_len:%d, %d %d %d", opus_len, packet[0], packet[1], packet[2]);
      if(Opus.decode(&packet[2], opus_len, pcm_buffer, sizeof(pcm_buffer), &outLen)) {
        Audio.pcmVolume(pcm_buffer, outLen);
        size_t rwLen = Audio.monoTodual(pcm_buffer, outLen, sizeof(pcm_buffer));
        Audio.playAsync(pcm_buffer, rwLen);
      } else {
        log_e("Opus.decode failed, len:%d", opus_len);
      }
    }
  } else {
    opus_buffer.clear();
  }
}

void audioLoop() {
  recordHandle();
  playHandle();
}

void keyDownProcess() {
  Audio.startRecord(AUDIO_MAX_LEN);
  Audio.stopPlay();
  recordContext.state = RECORD_START;
  recordContext.frameCnt = 0;
}

void keyUpProcess() {
  Audio.stopRecord();
  recordContext.state = RECORD_END;
}

// volume up/down keys: one step per press, a held key repeats
void volumeUp() {
  float volume = Audio.getVolume() + VOLUME_STEP;
  if(volume > VOLUME_MAX) {
    volume = VOLUME_MAX;
  }
  Audio.setVolume(volume);
  log_i("volume: %d%%", (int)(volume * 100));
}

void volumeDown() {
  float volume = Audio.getVolume() - VOLUME_STEP;
  if(volume < VOLUME_MIN) {
    volume = VOLUME_MIN;
  }
  Audio.setVolume(volume);
  log_i("volume: %d%%", (int)(volume * 100));
}

void setup() {
  logSystemInit(115200, LOG_LEVEL_INFO);

  WiFiConfigureClass wifiConfigure;
  wifiConfigure.run(KEY_CONTRL_PIN);

  if(!Audio.begin(SAMPLES_PER_FRAME, SAMPLE_RATE)) {
    log_e("Audio begin failed");
    delay(5000);
    System.restart();
  }
  Audio.setVolume(VOLUME_DEFAULT);

  System.d25Start();
  System.d25LogLevel(LOG_LEVEL_NONE);

  streamCtl.registerProcess(TAG_PLY, onPLYBegin, NULL, NULL);
  streamCtl.registerProcess(TAG_STP, onSTPBegin, NULL, NULL);
  streamCtl.registerProcess(TAG_OPS, NULL, onOPSRecv, NULL);
  streamCtl.registerProcess(TAG_TXT, onTXTBegin, onTXTRecv, onTXTEnd);
  streamCtl.registerProcess(TAG_VOL, NULL, onVOLRecv, NULL);
  streamCtl.registerProcess(TAG_END, NULL, NULL, NULL);

  Task.createTask(streamHandle, NULL);

  button.setDownCallback(keyDownProcess);
  button.setUpCallback(keyUpProcess);

  volUpKey.setDownCallback(volumeUp);
  volUpKey.setLongPressCallback(volumeUp);
  volDownKey.setDownCallback(volumeDown);
  volDownKey.setLongPressCallback(volumeDown);

  // key scanning runs in the background task, no handleEvent() in loop()
  button.start();
  volUpKey.start();
  volDownKey.start();

  client.setBufferSize(1024, 1024);
  client.addHeader("user", "arduino");
  client.addHeader("apiKey", "==telink@inoserver==");
  if(!client.connect(SERVER_IP_ADDR, SERVER_PORT, "/ino")) {
    log_e("client connect failed");
    delay(5000);
    System.restart();
  }

  testTime = millis();
}

void loop() {
  if(millis() - testTime >= 5000){
    testTime = millis();
    log_d("[heap] freeSize:%d, lowLevel:%d", System.heapSize(), System.heapSizeLowLevel());
  }
  audioLoop();
}
