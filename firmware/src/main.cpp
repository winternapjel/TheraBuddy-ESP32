// =====================================================================
// TheraBuddy Firmware
// Board: NodeMCU-32S (ESP32-WROOM-32)
// Referensi lengkap: TheraBuddy_System_Doc.pdf
//
// Fitur:
//   1. Warm Hug Therapy   - GPIO21 (PWM), GPIO35 (NTC), GPIO13 (tombol)
//   2. Voice Comfort      - ISD1820, GPIO5/18, tombol GPIO22/23/19
//   3. Emotion Button     - DFPlayer folder 01, tombol GPIO26/25/33/32
//   4. Music Therapy      - DFPlayer folder 02, squishy GPIO34/36/39/2
//
// Prioritas audio (satu kanal DFPlayer): Emosi > Musik
//
// Catatan: Story Learning (semula fitur ke-3) telah dihapus dari scope
// karena tidak ada di Project_Overview PDF asli. GPIO15, GPIO14, GPIO27
// sekarang bebas untuk pengembangan mendatang.
// =====================================================================

#include <Arduino.h>
#include <DFRobotDFPlayerMini.h>
#include "config.h"
#include "DebouncedButton.h"
#include "PinPulse.h"

// ---------- Objek Modul ----------
HardwareSerial dfPlayerSerial(1);
DFRobotDFPlayerMini dfPlayer;
bool dfPlayerReady = false;

// ---------- Objek Tombol ----------
DebouncedButton btnWarmHug;
DebouncedButton btnEmoSenang, btnEmoSedih, btnEmoTakut, btnEmoMarah;
DebouncedButton btnVoiceRecord, btnVoicePlay, btnVoiceDelete;
DebouncedButton squishyTanganKanan, squishyTanganKiri;
DebouncedButton squishyKakiKanan, squishyKakiKiri;

// ---------- Pulsa ISD1820 Play ----------
PinPulse isdPlayPulse;

// ---------- State Audio (arbitrasi satu kanal DFPlayer) ----------
enum AudioSource { AUDIO_NONE, AUDIO_EMOTION, AUDIO_MUSIC };
AudioSource currentAudio = AUDIO_NONE;

bool busyWasLow = false;
unsigned long busyHighSinceMs = 0;

// ---------- State Pemanas ----------
bool heaterActive = false;
unsigned long heatStartMs = 0;
unsigned long lastTempCheckMs = 0;

// ---------- State Voice Comfort (ISD1820 REC pin) ----------
enum VoiceRecState { VOICE_IDLE, VOICE_RECORDING, VOICE_DELETING };
VoiceRecState voiceState = VOICE_IDLE;
unsigned long voiceStateStartMs = 0;

// ---------- Deklarasi Fungsi ----------
void setupDFPlayer();
void setupISD1820();
void setupHeater();
void setupNTC();
void setupButtons();

void handleWarmHugButton();
void startHeater();
void stopHeater();
void updateHeater();
float readNTCTemperature();

void handleVoiceButtons();

void handleEmotionButtons();
void onEmotionButton(int fileNum, const char *label);

void handleSquishyPads();
void onSquishyPad(int fileNum, const char *label);

void updateAudioState();

// =====================================================================
// SETUP
// =====================================================================

void setup() {
  Serial.begin(SERIAL_BAUD);
  delay(200);
  Serial.println();
  Serial.println("=== TheraBuddy Firmware ===");

  setupDFPlayer();
  setupISD1820();
  setupHeater();
  setupNTC();
  setupButtons();

  Serial.println("[OK] Inisialisasi selesai. Sistem siap.");
}

void setupDFPlayer() {
  dfPlayerSerial.begin(9600, SERIAL_8N1, PIN_DFPLAYER_RX, PIN_DFPLAYER_TX);
  pinMode(PIN_DFPLAYER_BUSY, INPUT);

  Serial.print("[DFPlayer] Menghubungkan... ");

  for (int i = 0; i < 5; i++) {
    delay(1000);
    if (dfPlayer.begin(dfPlayerSerial, false, true)) {
      dfPlayerReady = true;
      dfPlayer.volume(DFPLAYER_VOLUME);
      dfPlayer.EQ(DFPLAYER_EQ_NORMAL);
      dfPlayer.outputDevice(DFPLAYER_DEVICE_SD);
      Serial.println("OK");
      return;
    } else {
      Serial.println("mencoba lagi...");
    }
  }

  dfPlayerReady = false;
  Serial.println("GAGAL setelah 5 percobaan.");
}

void setupISD1820() {
  pinMode(PIN_ISD_REC, OUTPUT);
  digitalWrite(PIN_ISD_REC, HIGH);
  isdPlayPulse.begin(PIN_ISD_PLAY);
}

void setupHeater() {
  ledcSetup(HEAT_PWM_CHANNEL, HEAT_PWM_FREQ, HEAT_PWM_RESOLUTION);
  ledcAttachPin(PIN_HEATER_PWM, HEAT_PWM_CHANNEL);
  ledcWrite(HEAT_PWM_CHANNEL, 0);
}

void setupNTC() {
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_NTC_ADC, ADC_11db);
}

void setupButtons() {
  btnWarmHug.begin(PIN_BTN_WARMHUG, true);

  btnEmoSenang.begin(PIN_BTN_EMO_SENANG, true);
  btnEmoSedih.begin(PIN_BTN_EMO_SEDIH, true);
  btnEmoTakut.begin(PIN_BTN_EMO_TAKUT, true);
  btnEmoMarah.begin(PIN_BTN_EMO_MARAH, true);

  btnVoiceRecord.begin(PIN_BTN_VOICE_REC, true);
  btnVoicePlay.begin(PIN_BTN_VOICE_PLAY, true);
  btnVoiceDelete.begin(PIN_BTN_VOICE_DEL, true);

  // GPIO34/36/39: pull-up internal TIDAK tersedia, wajib pakai
  // resistor 10k eksternal ke 3.3V yang sudah terpasang di PCB.
  squishyTanganKanan.begin(PIN_SQUISHY_TANGAN_KANAN, false);
  squishyTanganKiri.begin(PIN_SQUISHY_TANGAN_KIRI, false);
  squishyKakiKanan.begin(PIN_SQUISHY_KAKI_KANAN, false);
  squishyKakiKiri.begin(PIN_SQUISHY_KAKI_KIRI, true);
}

// =====================================================================
// LOOP
// =====================================================================

void loop() {
  handleWarmHugButton();
  handleEmotionButtons();
  handleVoiceButtons();
  handleSquishyPads();

  updateHeater();
  updateAudioState();

  isdPlayPulse.update();
}

// =====================================================================
// 1. WARM HUG THERAPY
// =====================================================================

void handleWarmHugButton() {
  if (btnWarmHug.update()) {
    if (heaterActive) {
      stopHeater();
    } else {
      startHeater();
    }
  }
}

void startHeater() {
  heaterActive = true;
  heatStartMs = millis();
  Serial.println("[HEATER] Warm Hug aktif.");
}

void stopHeater() {
  heaterActive = false;
  ledcWrite(HEAT_PWM_CHANNEL, 0);
  Serial.println("[HEATER] Warm Hug nonaktif.");
}

void updateHeater() {
  if (!heaterActive) return;

  if (millis() - heatStartMs >= HEAT_AUTO_OFF_MS) {
    stopHeater();
    Serial.println("[HEATER] Auto-off 15 menit tercapai.");
    return;
  }

  if (millis() - lastTempCheckMs < TEMP_CHECK_INTERVAL_MS) return;
  lastTempCheckMs = millis();

  float tempC = readNTCTemperature();

  // Lapisan keamanan software, independen dari sekering termal fisik.
  if (tempC > HEAT_ABSOLUTE_MAX_C) {
    stopHeater();
    Serial.print("[HEATER][SAFETY] Suhu ");
    Serial.print(tempC);
    Serial.println(" C melebihi batas aman, pemanas dimatikan paksa.");
    return;
  }

  if (tempC < HEAT_TARGET_MIN_C) {
    ledcWrite(HEAT_PWM_CHANNEL, HEAT_DUTY_ON);
  } else if (tempC > HEAT_TARGET_MAX_C) {
    ledcWrite(HEAT_PWM_CHANNEL, HEAT_DUTY_OFF);
  }
  // Di antara 36-38 C: pertahankan duty sebelumnya (hysteresis).

  Serial.print("[HEATER] Suhu NTC: ");
  Serial.print(tempC);
  Serial.println(" C");
}

float readNTCTemperature() {
  long sum = 0;
  for (int i = 0; i < NTC_ADC_SAMPLES; i++) {
    sum += analogRead(PIN_NTC_ADC);
  }
  float raw = sum / (float)NTC_ADC_SAMPLES;
  if (raw <= 0) return -273.15;

  float voltage = raw * (3.3 / 4095.0);
  float rNTC = NTC_SERIES_RES * (3.3 / voltage - 1.0);
  float tempK = 1.0 / ((1.0 / (NTC_NOMINAL_TEMP_C + 273.15)) +
                        (1.0 / NTC_BETA) * log(rNTC / NTC_NOMINAL_RES));
  return tempK - 273.15;
}

// =====================================================================
// 2. VOICE COMFORT (ISD1820)
// =====================================================================

void handleVoiceButtons() {
  bool recHeld = btnVoiceRecord.isPressed();

  switch (voiceState) {
    case VOICE_IDLE:
      if (recHeld) {
        digitalWrite(PIN_ISD_REC, LOW);
        voiceState = VOICE_RECORDING;
        voiceStateStartMs = millis();
        Serial.println("[VOICE] Mulai merekam.");
      } else if (btnVoicePlay.update()) {
        isdPlayPulse.trigger(VOICE_PLAY_PULSE_MS);
        Serial.println("[VOICE] Putar rekaman.");
      } else if (btnVoiceDelete.update()) {
        digitalWrite(PIN_ISD_REC, LOW);
        voiceState = VOICE_DELETING;
        voiceStateStartMs = millis();
        Serial.println("[VOICE] Menghapus rekaman.");
      }
      break;

    case VOICE_RECORDING:
      if (!recHeld || (millis() - voiceStateStartMs > VOICE_MAX_RECORD_MS)) {
        digitalWrite(PIN_ISD_REC, HIGH);
        voiceState = VOICE_IDLE;
        Serial.println("[VOICE] Rekaman selesai.");
      }
      break;

    case VOICE_DELETING:
      if (millis() - voiceStateStartMs > VOICE_DELETE_PULSE_MS) {
        digitalWrite(PIN_ISD_REC, HIGH);
        voiceState = VOICE_IDLE;
        Serial.println("[VOICE] Rekaman terhapus.");
      }
      break;
  }
}

// =====================================================================
// 3. EMOTION BUTTON (prioritas tertinggi di antara DFPlayer)
// =====================================================================

void handleEmotionButtons() {
  if (btnEmoSenang.update()) onEmotionButton(FILE_EMO_SENANG, "Senang");
  if (btnEmoSedih.update())  onEmotionButton(FILE_EMO_SEDIH, "Sedih");
  if (btnEmoTakut.update())  onEmotionButton(FILE_EMO_TAKUT, "Takut");
  if (btnEmoMarah.update())  onEmotionButton(FILE_EMO_MARAH, "Marah");
}

void onEmotionButton(int fileNum, const char *label) {
  if (!dfPlayerReady) return;

  // Emosi adalah prioritas tertinggi di antara DFPlayer sekarang,
  // selalu menginterupsi musik yang sedang main.
  dfPlayer.playFolder(FOLDER_EMOTION, fileNum);
  currentAudio = AUDIO_EMOTION;
  Serial.print("[EMOSI] ");
  Serial.println(label);
}

// =====================================================================
// 4. MUSIC THERAPY / SQUISHY PAD (prioritas terendah)
// =====================================================================

void handleSquishyPads() {
  if (squishyTanganKanan.update()) onSquishyPad(FILE_MUSIC_TANGAN_KANAN, "Tangan Kanan");
  if (squishyTanganKiri.update())  onSquishyPad(FILE_MUSIC_TANGAN_KIRI, "Tangan Kiri");
  if (squishyKakiKanan.update())   onSquishyPad(FILE_MUSIC_KAKI_KANAN, "Kaki Kanan");
  if (squishyKakiKiri.update())    onSquishyPad(FILE_MUSIC_KAKI_KIRI, "Kaki Kiri");
}

void onSquishyPad(int fileNum, const char *label) {
  if (!dfPlayerReady) return;

  // Musik tidak menginterupsi emosi.
  if (currentAudio == AUDIO_EMOTION) {
    Serial.println("[MUSIK] Diabaikan, emosi sedang berjalan.");
    return;
  }

  dfPlayer.playFolder(FOLDER_MUSIC, fileNum);
  currentAudio = AUDIO_MUSIC;
  Serial.print("[MUSIK] ");
  Serial.println(label);
}

// =====================================================================
// STATUS AUDIO (BUSY PIN DFPLAYER)
// =====================================================================

void updateAudioState() {
  if (currentAudio == AUDIO_NONE) return;

  bool busy = (digitalRead(PIN_DFPLAYER_BUSY) == LOW);

  if (busy) {
    busyWasLow = true;
    busyHighSinceMs = 0;
  } else {
    if (busyHighSinceMs == 0) busyHighSinceMs = millis();
    if (busyWasLow && (millis() - busyHighSinceMs > 80)) {
      currentAudio = AUDIO_NONE;
      busyWasLow = false;
      Serial.println("[AUDIO] Selesai, kembali ke idle.");
    }
  }
}
