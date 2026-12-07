#include <stdlib.h>

struct Simpul {
  int simpul;
  struct Simpul* next;
};

struct Graf {
  int jumlahSimpul;
  struct Simpul** adjLists;
  int berarah;
};

#define SIG_PIN 7
int ledPin[5] = {2, 3, 4, 5, 6};

#define AMAN 0
#define BAHAYA 1

int statusParkir = AMAN;
int mode = 0;

struct Graf* grafLED;
struct Graf* grafFSM;

struct Simpul* buatSimpul(int v) {
  struct Simpul* simpulBaru = (struct Simpul*)malloc(sizeof(struct Simpul));
  simpulBaru->simpul = v;
  simpulBaru->next = NULL;
  return simpulBaru;
}

struct Graf* buatGraf(int simpul, int berarah) {
  struct Graf* graf = (struct Graf*)malloc(sizeof(struct Graf));
  graf->jumlahSimpul = simpul;
  graf->berarah = berarah;
  graf->adjLists = (struct Simpul**)malloc(simpul * sizeof(struct Simpul*));
  for (int i = 0; i < simpul; i++) {
    graf->adjLists[i] = NULL;
  }
  return graf;
}

void tambahEdge(struct Graf* graf, int src, int dest) {
  struct Simpul* simpulBaru = buatSimpul(dest);
  simpulBaru->next = graf->adjLists[src];
  graf->adjLists[src] = simpulBaru;

  if (!graf->berarah) {
    simpulBaru = buatSimpul(src);
    simpulBaru->next = graf->adjLists[dest];
    graf->adjLists[dest] = simpulBaru;
  }
}

bool checkEdge(struct Graf* graf, int src, int dest) {
  struct Simpul* temp = graf->adjLists[src];
  while (temp) {
    if (temp->simpul == dest) {
      return true;
    }
    temp = temp->next;
  }
  return false;
}

float bacaJarak() {
  pinMode(SIG_PIN, OUTPUT);
  digitalWrite(SIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(SIG_PIN, HIGH);
  delayMicroseconds(5);
  digitalWrite(SIG_PIN, LOW);

  pinMode(SIG_PIN, INPUT);
  long durasi = pulseIn(SIG_PIN, HIGH, 30000);
  if (durasi == 0) {
    return -1;
  }
  return durasi * 0.034 / 2;
}

void aturLED(int status) {
  for (int i = 0; i < 5; i++) {
    digitalWrite(ledPin[i], status == BAHAYA ? HIGH : LOW);
  }
}

void prosesFSM(float jarak) {
  if (statusParkir == AMAN &&
      jarak < 102 && checkEdge(grafFSM, AMAN, BAHAYA)) {
    statusParkir = BAHAYA;
    aturLED(BAHAYA);
  }
  else if (statusParkir == BAHAYA &&
           jarak >= 102 && checkEdge(grafFSM, BAHAYA, AMAN)) {
    statusParkir = AMAN;
    aturLED(AMAN);
  }
}

void dfs(struct Graf* graf, int mulaiSimpul) {
  int* dikunjungi = (int*)malloc(graf->jumlahSimpul * sizeof(int));
  for (int i = 0; i < graf->jumlahSimpul; i++) {
    dikunjungi[i] = 0;
  }
  int* tumpukan = (int*)malloc(graf->jumlahSimpul * sizeof(int));
  int top = -1;
  tumpukan[++top] = mulaiSimpul;

  while (top != -1) {
    int simpulSaatIni = tumpukan[top--];
    if (!dikunjungi[simpulSaatIni]) {
      dikunjungi[simpulSaatIni] = 1;
      Serial.print(simpulSaatIni);
      Serial.print(" ");
      digitalWrite(ledPin[simpulSaatIni], HIGH);
      delay(800);
      digitalWrite(ledPin[simpulSaatIni], LOW);
      struct Simpul* temp = graf->adjLists[simpulSaatIni];
      while (temp) {
        int tetangga = temp->simpul;
        if (!dikunjungi[tetangga]) {
          tumpukan[++top] = tetangga;
        }
        temp = temp->next;
      }
    }
  }
  free(tumpukan);
  free(dikunjungi);
}

void setup() {
  Serial.begin(9600);
  while (!Serial) { ; }
  for (int i = 0; i < 5; i++) {
    pinMode(ledPin[i], OUTPUT);
    digitalWrite(ledPin[i], LOW);
  }
  grafLED = buatGraf(5, 1);
  tambahEdge(grafLED, 0, 2);
  tambahEdge(grafLED, 0, 3);
  tambahEdge(grafLED, 1, 4);
  tambahEdge(grafLED, 2, 1);
  grafFSM = buatGraf(2, 1);
  tambahEdge(grafFSM, AMAN, BAHAYA);
  tambahEdge(grafFSM, BAHAYA, AMAN);
  Serial.println("Sistem Mobil Siap.");
  Serial.println("Ketik: 'P' (Parkir), 'D' (Diagnosa/DFS)");
}

void loop() {
  if (mode == 0 && Serial.available() > 0) {
    char input = Serial.read();
    if (input == 'P' || input == 'p') {
      mode = 1;
      statusParkir = AMAN;
      aturLED(AMAN);
      Serial.println("Mode Parkir aktif.");
    }
    else if (input == 'D' || input == 'd') {
      aturLED(AMAN);
      Serial.print("Hasil DFS: ");
      dfs(grafLED, 0);
      Serial.println();
    }
  }
  if (mode == 1) {
    float jarak = bacaJarak();
    if (jarak < 0) {
      Serial.println("Sensor tidak membaca jarak.");
      delay(200);
      return;
    }
    if (jarak > 240) {
      mode = 0;
      statusParkir = AMAN;
      aturLED(AMAN);
      Serial.println("Jarak > 240 cm, keluar dari Mode Parkir.");
      return;
    }
    prosesFSM(jarak);
    Serial.print("Jarak: ");
    Serial.print(jarak);
    Serial.print(" cm | Status: ");
    Serial.println(statusParkir == BAHAYA ? "BAHAYA" : "AMAN");
    delay(200);
  }
}