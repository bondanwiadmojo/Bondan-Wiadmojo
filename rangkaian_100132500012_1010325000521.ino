// Sistem Peringatan Jarak dengan Log Kejadian
// Struct + array + pointer + linked list | Arduino Uno/Nano
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define TRIG 9
#define ECHO 10
#define BUZ  8
#define LDR  A0
#define N       5   // ukuran buffer sirkular
#define MAXLOG  8   // batas node log
#define NZONA   3

LiquidCrystal_I2C lcd(0x27, 16, 2);   // ganti 0x3F bila perlu

// ---------- Struktur data ----------
struct Zona {
  const char *nama;
  int batasMax;           // cm
  byte pinLED;
  unsigned int kedipMs;       // periode toggle LED (0 = menyala tetap)
  unsigned int bipOnMs;       // lama buzzer ON dalam satu siklus
  unsigned int bipPeriodeMs;  // panjang satu siklus bunyi (0 = diam)
};

struct Pembacaan {
  int jarak;
  unsigned long waktu;
};

struct Kejadian {
  unsigned long waktu;
  Zona *dari, *ke;
  int jarak;
  unsigned int no;
  Kejadian *next;
};

// Tabel konfigurasi: urut dari terdekat ke terjauh
Zona zona[NZONA] = {
  {"BAHAYA",  20, 7, 150, 100, 200},   // LED merah kedip, bip cepat
  {"WASPADA", 50, 6,   0, 100, 600},   // LED kuning tetap, bip pelan
  {"AMAN",   999, 5,   0,   0,   0}    // LED hijau tetap, buzzer diam
};
Zona *zonaAktif = NULL;

Pembacaan buf[N];
byte headBuf = 0, jumlahBuf = 0;

Kejadian *head = NULL, *tail = NULL, *kursor = NULL;
unsigned int noUrut = 1;

// ---------- Status ----------
bool modeLog = false;
int ambangLDR;
unsigned long tAksi = 0, bisuSampai = 0, kosongSampai = 0, gagalSampai = 0;

// ---------- Prototipe ----------
void tambahBuf(int jarak);
int rataRata(const Pembacaan *p, byte n);
Zona *tentukanZona(Zona *z, int jarak);
void aturOutput(const Zona *z);
byte hitungNode();
void hapusTerlama();
void tambahKejadian(Zona *dari, Zona *ke, int jarak);
void tampilkanKejadian(const Kejadian *k);
void tulis(byte baris, const char *s);
void bunyi(unsigned int ms);
void aturBuzzer(const Zona *z);
int bacaJarak();
void bacaLDR();

// ---------- Buffer sirkular ----------
void tambahBuf(int jarak) {
  buf[headBuf].jarak = jarak;
  buf[headBuf].waktu = millis();
  headBuf = (headBuf + 1) % N;
  if (jumlahBuf < N) jumlahBuf++;
}

// aritmetika pointer; n elemen terisi selalu berada di awal array
int rataRata(const Pembacaan *p, byte n) {
  long sum = 0;
  for (byte i = 0; i < n; i++) sum += (*(p + i)).jarak;
  return n ? sum / n : 0;
}

Zona *tentukanZona(Zona *z, int jarak) {
  for (Zona *p = z; p < z + NZONA; p++)
    if (jarak < p->batasMax) return p;
  return z + NZONA - 1;
}

// ---------- LED dan buzzer aktif dari tabel zona ----------
void aturOutput(const Zona *z) {
  static bool on = true;
  static unsigned long tLed = 0;
  unsigned long now = millis();

  if (z->kedipMs == 0) on = true;
  else if (now - tLed >= z->kedipMs) { on = !on; tLed = now; }
  for (const Zona *p = zona; p < zona + NZONA; p++)
    digitalWrite(p->pinLED, (p == z && on) ? HIGH : LOW);

}

// Buzzer aktif: cukup ON/OFF. Bip sekali (konfirmasi/umpan balik) mengalahkan pola zona.
void bunyi(unsigned int ms) {
  bisuSampai = millis() + ms;
}

void aturBuzzer(const Zona *z) {
  unsigned long now = millis();
  bool nyala = false;
  if (now < bisuSampai) nyala = true;
  else if (z && z->bipPeriodeMs)
    nyala = (now % z->bipPeriodeMs) < z->bipOnMs;
  digitalWrite(BUZ, nyala ? HIGH : LOW);
}

// ---------- Linked list ----------
byte hitungNode() {
  byte c = 0;
  for (Kejadian *p = head; p; p = p->next) c++;
  return c;
}

void hapusTerlama() {
  if (!head) return;
  Kejadian *t = head;
  if (kursor == t) kursor = t->next;   // jaga agar kursor tidak dangling
  head = head->next;
  if (!head) tail = NULL;              // list jadi kosong
  free(t);
}

void tambahKejadian(Zona *dari, Zona *ke, int jarak) {
  if (hitungNode() >= MAXLOG) hapusTerlama();
  Kejadian *n = (Kejadian *)malloc(sizeof(Kejadian));
  if (!n) { gagalSampai = millis() + 1500; return; }
  n->waktu = millis();
  n->dari = dari;
  n->ke = ke;
  n->jarak = jarak;
  n->no = noUrut++;
  n->next = NULL;
  if (tail) tail->next = n; else head = n;
  tail = n;
}

void tampilkanKejadian(const Kejadian *k) {
  char b[17];
  snprintf(b, 17, "#%u %s>%s", k->no, k->dari->nama, k->ke->nama);
  tulis(0, b);
  snprintf(b, 17, "%dcm t=%lus", k->jarak, k->waktu / 1000);
  tulis(1, b);
}

// ---------- Sensor, LCD, LDR ----------
int bacaJarak() {
  digitalWrite(TRIG, LOW);  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH); delayMicroseconds(10);
  digitalWrite(TRIG, LOW);
  unsigned long d = pulseIn(ECHO, HIGH, 25000UL);
  int cm = d / 58;
  return (cm >= 2 && cm <= 200) ? cm : -1;
}

void tulis(byte baris, const char *s) {
  char b[17];
  snprintf(b, 17, "%-16s", s);
  lcd.setCursor(0, baris);
  lcd.print(b);
}

// tap 50-600 ms = berikutnya, tekan lama >= 1000 ms = masuk/keluar LOG
void bacaLDR() {
  static bool prev = false;
  static unsigned long mulai = 0;
  bool tutup = analogRead(LDR) < ambangLDR;
  unsigned long now = millis();

  if (tutup && !prev) mulai = now;
  if (!tutup && prev) {                       // dilepas: eksekusi perintah
    unsigned long dur = now - mulai;
    if (dur >= 1000) {
      bunyi(60); tAksi = now;
      if (modeLog) modeLog = false;
      else if (!head) kosongSampai = now + 2000;
      else { modeLog = true; kursor = head; }
    } else if (dur >= 50 && dur <= 600 && modeLog) {
      bunyi(60); tAksi = now;
      kursor = kursor ? kursor->next : NULL;
      if (!kursor) modeLog = false;           // lewat kejadian terakhir
    }
  }
  prev = tutup;
}

// ---------- Program utama ----------
void setup() {
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  pinMode(BUZ, OUTPUT);
  for (Zona *p = zona; p < zona + NZONA; p++) pinMode(p->pinLED, OUTPUT);
  lcd.init();
  lcd.backlight();

  tulis(0, "Kalibrasi LDR...");   // biarkan LDR terkena cahaya
  long s = 0;
  for (byte i = 0; i < 10; i++) { s += analogRead(LDR); delay(30); }
  ambangLDR = (s / 10) * 70 / 100;   // ambang = 70% nilai terang
}

void loop() {
  unsigned long now = millis();
  static unsigned long tSensor = 0, tLcd = 0;

  // 1) baca sensor tiap 100 ms, update buffer, tentukan zona
  if (now - tSensor >= 100) {
    tSensor = now;
    int j = bacaJarak();
    if (j > 0) tambahBuf(j);
    if (jumlahBuf > 0) {
      int rata = rataRata(buf, jumlahBuf);
      Zona *baru = tentukanZona(zona, rata);
      if (baru != zonaAktif) {
        if (zonaAktif) {                       // kejadian pertama tidak dicatat
          tambahKejadian(zonaAktif, baru, rata);
          bunyi(200);
        }
        zonaAktif = baru;
      }
    }
  }

  // 2) LDR
  bacaLDR();
  if (modeLog && (now - tAksi > 10000 || !kursor)) modeLog = false;

  // 3) LED + buzzer
  if (zonaAktif) aturOutput(zonaAktif);
  aturBuzzer(zonaAktif);

  // 4) LCD tiap 200 ms
  if (now - tLcd >= 200) {
    tLcd = now;
    char b[17];
    if (modeLog && kursor) {
      tampilkanKejadian(kursor);
    } else if (now < kosongSampai) {
      tulis(0, "Log kosong"); tulis(1, "");
    } else {
      if (jumlahBuf) snprintf(b, 17, "Jarak: %d cm", rataRata(buf, jumlahBuf));
      else strcpy(b, "Jarak: ---");
      tulis(0, b);
      if (now < gagalSampai) strcpy(b, "MEMORI PENUH!");
      else snprintf(b, 17, "%-8s L:%u", zonaAktif ? zonaAktif->nama : "-", hitungNode());
      tulis(1, b);
    }
  }
}
