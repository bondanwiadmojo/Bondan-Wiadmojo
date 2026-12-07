#include <stdlib.h>
#include <string.h>
#include <Servo.h> 

// 1. KONFIGURASI
#define TABLE_SIZE 3 
#define VALUE_SIZE 20

// PIN BUZZER
#define PIN_BUZZER 8

// Pin LED (Indikator Overload Warna Merah)
#define PIN_LED_MERAH_LACI_0  2
#define PIN_LED_MERAH_LACI_1  3
#define PIN_LED_MERAH_LACI_2  4

// Pin Servo (Meteran Kepadatan)
#define PIN_SERVO_0 9
#define PIN_SERVO_1 10
#define PIN_SERVO_2 11

// 2. STRUKTUR DATA
struct HashNode {
  int key;
  char value[VALUE_SIZE];
  HashNode* next; 
};

struct HashTable {
  HashNode* table[TABLE_SIZE]; 
};

// 3. VARIABEL GLOBAL 
HashTable myHashTable;
Servo gauge0; 
Servo gauge1;
Servo gauge2;

// 4. DAFTAR ISI
int hashFunction(int key);
void initHashTable(HashTable* ht);
void insertNode(HashTable* ht, int key, const char* value);
int countChain(HashTable* ht, int index);
void updateHardware(int index, int count);
void triggerBuzzer(int type);
void printTable(HashTable* ht);

// BAGIAN 5: ALGORITMA & FUNGSI 

// 1. Fungsi Hash
int hashFunction(int key) {
  return key % TABLE_SIZE;
}

// 2. Inisialisasi
void initHashTable(HashTable* ht) {
  for (int i = 0; i < TABLE_SIZE; i++) {
    ht->table[i] = NULL;
  }
}

// 3. Insert Node (Memasukkan Data & Cek Hardware)
void insertNode(HashTable* ht, int key, const char* value) {
  int index = hashFunction(key);
  
  HashNode* newNode = (HashNode*)malloc(sizeof(HashNode));
  if (!newNode) return;

  newNode->key = key;
  strncpy(newNode->value, value, VALUE_SIZE - 1);
  newNode->value[VALUE_SIZE - 1] = '\0';

  bool isCollision = (ht->table[index] != NULL);
  
  newNode->next = ht->table[index];
  ht->table[index] = newNode;

  Serial.print(" -> Menyimpan di Laci Index ");
  Serial.println(index);

  int count = countChain(ht, index);

  // Logika Alarm
  if (count >= 3) {
    Serial.println("   [!!!] OVERLOAD! Laci Penuh! (Alarm Panjang)");
    triggerBuzzer(2); 
  } 
  else if (isCollision) {
    Serial.println("   [!] Kolisi Terjadi. (Bip-Bip)");
    triggerBuzzer(1); 
  }

  updateHardware(index, count);
}

// 4. Hitung Panjang Rantai
int countChain(HashTable* ht, int index) {
  int count = 0;
  HashNode* current = ht->table[index];
  while (current != NULL) {
    count++;
    current = current->next;
  }
  return count;
}

// 5. Update Hardware (Servo & LED Merah)
void updateHardware(int index, int count) {
  int sudut = 0;
  
  // Hitung Sudut Servo
  if (count == 0) sudut = 0;        // Kosong
  else if (count == 1) sudut = 45;  // Isi 1
  else if (count == 2) sudut = 90;  // Isi 2
  else if (count >= 3) sudut = 160; // Penuh/Overload

  // Variabel untuk menyimpan Pin LED mana yang harus nyala
  int pinLEDRed = -1;
  
  // Cek index mana yang sedang diupdate
  if (index == 0) {
    gauge0.write(sudut);          // Gerakkan Servo 0
    pinLEDRed = PIN_LED_MERAH_LACI_0; // Target LED Merah 0
  } 
  else if (index == 1) {
    gauge1.write(sudut);          // Gerakkan Servo 1
    pinLEDRed = PIN_LED_MERAH_LACI_1; // Target LED Merah 1
  } 
  else if (index == 2) {
    gauge2.write(sudut);          // Gerakkan Servo 2
    pinLEDRed = PIN_LED_MERAH_LACI_2; // Target LED Merah 2
  }

  // Nyalakan LED Merah HANYA jika Overload (>= 3)
  if (pinLEDRed != -1) {
    if (count >= 3) {
      digitalWrite(pinLEDRed, HIGH); // NYALA MERAH (BAHAYA)
    } else {
      digitalWrite(pinLEDRed, LOW);  // MATI (AMAN)
    }
  }
}

// 6. Bunyi Buzzer
void triggerBuzzer(int type) {
  if (type == 1) { 
    // Kolisi Biasa (Bip-Bip Cepat)
    tone(PIN_BUZZER, 500); delay(100);
    noTone(PIN_BUZZER);     delay(100);
    tone(PIN_BUZZER, 500); delay(100);
    noTone(PIN_BUZZER);
  } 
  else if (type == 2) { 
    // Overload (Suara Panjang)
    tone(PIN_BUZZER, 500);  delay(1000); 
    noTone(PIN_BUZZER);
  }
}

// 7. Cetak Tabel
void printTable(HashTable* ht) {
  Serial.println("\n--- STATUS GUDANG ---");
  for (int i = 0; i < TABLE_SIZE; i++) {
    Serial.print("Laci ");
    Serial.print(i);
    Serial.print(": ");
    HashNode* current = ht->table[i];
    if (current == NULL) Serial.print("KOSONG");
    while (current != NULL) {
      Serial.print("[");
      Serial.print(current->value);
      Serial.print("] -> ");
      current = current->next;
    }
    Serial.println("NULL");
  }
}

// BAGIAN 6: PROGRAM UTAMA (SETUP & LOOP)

void setup() {
  Serial.begin(9600);
  
  // Setup Servo
  gauge0.attach(PIN_SERVO_0); 
  gauge1.attach(PIN_SERVO_1); 
  gauge2.attach(PIN_SERVO_2);
  gauge0.write(0); gauge1.write(0); gauge2.write(0);

  // Setup LED Merah & Buzzer
  pinMode(PIN_LED_MERAH_LACI_0, OUTPUT); 
  pinMode(PIN_LED_MERAH_LACI_1, OUTPUT); 
  pinMode(PIN_LED_MERAH_LACI_2, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);

  initHashTable(&myHashTable);

  Serial.println("=== SISTEM GUDANG HASH TABLE (CHAINING) ===");
  Serial.println(">> Masukkan data di Serial Monitor.");
  Serial.println(">> Format: Angka (Key) lalu Enter, kemudian Nama (Teks).\n");
}

void loop() {
  // INPUT DARI PENGGUNA
  
  Serial.println(">> Masukkan ID Barang (Angka):");
  while (Serial.available() == 0) {} 
  int inputKey = Serial.parseInt();
  
  while (Serial.available() > 0) Serial.read(); 

  Serial.print("   ID Diterima: ");
  Serial.println(inputKey);

  Serial.println(">> Masukkan Nama Barang:");
  while (Serial.available() == 0) {} 
  String inputString = Serial.readStringUntil('\n');
  inputString.trim(); 

  char inputName[VALUE_SIZE];
  inputString.toCharArray(inputName, VALUE_SIZE);

  Serial.print("   Nama Diterima: ");
  Serial.println(inputName);

  insertNode(&myHashTable, inputKey, inputName);
  
  printTable(&myHashTable);
  Serial.println("---------------------------------------");
  delay(1000); 
}