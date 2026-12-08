#ifndef CONFIG_H
#define CONFIG_H

// =====================================================================
// TheraBuddy - Konfigurasi Pin dan Konstanta
// Board: NodeMCU-32S (ESP32-WROOM-32)
// Referensi: TheraBuddy_System_Doc.pdf, Bagian 4 (Alokasi GPIO)
// =====================================================================

// ---------- UART2 / DFPlayer Mini (H1) ----------
#define PIN_DFPLAYER_RX   16   // ESP32 RX2, terima dari TX DFPlayer
#define PIN_DFPLAYER_TX   17   // ESP32 TX2, ke RX DFPlayer via 1k ohm seri (di PCB)
#define PIN_DFPLAYER_BUSY 4    // LOW = sedang memutar, pull-up 10k di PCB

// ---------- ISD1820 Voice Comfort (H2) ----------
#define PIN_ISD_REC   5    // LOW = rekam, tahan selama merekam
#define PIN_ISD_PLAY  18   // pulsa LOW sesaat = mulai putar (PLYE)

// ---------- Heating - Warm Hug Therapy ----------
#define PIN_HEATER_PWM  21   // ke gate MOSFET IRLZ44N via 100 ohm di PCB
#define PIN_NTC_ADC     35   // ADC1_CH7, node divider NTC 10k di PCB

// ---------- Tombol Warm Hug ----------
#define PIN_BTN_WARMHUG 13

// ---------- GPIO Bebas (sebelumnya Story Learning, dihapus dari scope) ----------
// GPIO15, GPIO14, GPIO27 tidak dipakai di desain saat ini. Story Learning
// bukan bagian dari konsep produk asli (lihat Project_Overview PDF) dan
// telah dihapus dari firmware ini. Ketiga pin ini bebas untuk fitur
// tambahan di masa depan bila diperlukan.

// ---------- Tombol Emotion (J8) ----------
#define PIN_BTN_EMO_SENANG 26
#define PIN_BTN_EMO_SEDIH  25
#define PIN_BTN_EMO_TAKUT  33
#define PIN_BTN_EMO_MARAH  32

// ---------- Tombol Voice Comfort (J11) ----------
#define PIN_BTN_VOICE_REC   22
#define PIN_BTN_VOICE_PLAY  23
#define PIN_BTN_VOICE_DEL   19

// ---------- Squishy Pad / Music Therapy (J12-J15) ----------
// PENTING: GPIO34, GPIO36, GPIO39 adalah input-only, TIDAK memiliki
// pull-up internal. Resistor 10k ke 3.3V WAJIB ada di PCB untuk
// ketiga pin ini (lihat System Doc Bagian 6.1, Catatan Wajib #3).
// GPIO2 mendukung pull-up internal, dipakai untuk kaki kiri.
// Catatan: GPIO2 juga terhubung ke LED onboard di sebagian board
// NodeMCU-32S. LED mungkin berkedip saat squishy pad ini ditekan,
// ini tidak berbahaya dan tidak memengaruhi fungsi.
#define PIN_SQUISHY_TANGAN_KANAN 34   // ext pull-up wajib
#define PIN_SQUISHY_TANGAN_KIRI  36   // ext pull-up wajib
#define PIN_SQUISHY_KAKI_KANAN   39   // ext pull-up wajib
#define PIN_SQUISHY_KAKI_KIRI    2    // internal pull-up OK

// =====================================================================
// GPIO YANG TIDAK BOLEH DIGUNAKAN (lihat System Doc Bagian 4.1)
// GPIO0, 1, 3   : boot mode / UART0 programming
// GPIO6-11      : internal flash SPI, jangan pernah disentuh
// GPIO12 (MTDI) : strapping pin, HIGH saat boot merusak LDO internal
// Pin-pin ini SENGAJA tidak dipakai di firmware ini.
// =====================================================================

// ---------- Folder dan File DFPlayer (microSD, FAT32) ----------
// Story Learning dihapus dari scope, sehingga hanya ada 2 folder.
#define FOLDER_EMOTION 1
#define FOLDER_MUSIC   2   // sebelumnya folder 03 saat Story masih ada

#define FILE_EMO_SENANG 1
#define FILE_EMO_SEDIH  2
#define FILE_EMO_TAKUT  3
#define FILE_EMO_MARAH  4

#define FILE_MUSIC_TANGAN_KANAN 1   // Pelangi-Pelangi
#define FILE_MUSIC_TANGAN_KIRI  2   // Bintang Kecil
#define FILE_MUSIC_KAKI_KANAN   3   // belum final, ganti dari "You Are My
                                    // Sunshine" karena isu hak cipta
#define FILE_MUSIC_KAKI_KIRI    4   // Ampar-Ampar Pisang

#define DFPLAYER_VOLUME 30   // rentang 0-30

// ---------- Parameter Pemanas (Warm Hug Therapy) ----------
#define HEAT_TARGET_MIN_C      36.0
#define HEAT_TARGET_MAX_C      38.0
#define HEAT_ABSOLUTE_MAX_C    50.0    // batas software, di bawah fuse fisik 73 C
#define HEAT_AUTO_OFF_MS       (15UL * 60UL * 1000UL)   // 15 menit
#define HEAT_PWM_FREQ          1000
#define HEAT_PWM_RESOLUTION    8       // 0-255
#define HEAT_PWM_CHANNEL       0
#define HEAT_DUTY_ON            200    // sekitar 78 persen
#define HEAT_DUTY_OFF           0
#define TEMP_CHECK_INTERVAL_MS  500

// ---------- Parameter NTC B3950 10k ----------
#define NTC_BETA             3950.0
#define NTC_NOMINAL_RES      10000.0
#define NTC_NOMINAL_TEMP_C   25.0
#define NTC_SERIES_RES       10000.0
#define NTC_ADC_SAMPLES      4

// ---------- Parameter Voice Comfort ----------
#define VOICE_MAX_RECORD_MS   20000UL  // batas hardware ISD1820, cutoff software juga
#define VOICE_PLAY_PULSE_MS   120
#define VOICE_DELETE_PULSE_MS 300

// ---------- Parameter Umum ----------
#define DEBOUNCE_MS 30
#define SERIAL_BAUD 115200

#endif // CONFIG_H
