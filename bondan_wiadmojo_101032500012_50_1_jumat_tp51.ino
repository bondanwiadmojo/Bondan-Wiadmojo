#include <stdlib.h>
#include <string.h>

#define TABLE_SIZE 5
#define VALUE_SIZE 25

struct HashNode {
  int key;
  char value[VALUE_SIZE];
  struct HashNode* next;
};

struct HashTable {
  HashNode* table[TABLE_SIZE];
};

HashTable myHashTable;

int hashFunction(int key);
void initHashTable(HashTable* ht);
void insertNode(HashTable* ht, int key, const char* value);
const char* searchNode(HashTable* ht, int key);
void deleteNode(HashTable* ht, int key);
void printTable(HashTable* ht);

int hashFunction(int key) {
  return key % TABLE_SIZE;
}

void initHashTable(HashTable* ht) {
  for (int i = 0; i < TABLE_SIZE; i++) {
    ht->table[i] = NULL;
  }
}

void insertNode(HashTable* ht, int key, const char* value) {
  int index = hashFunction(key);

  HashNode* newNode = (HashNode*)malloc(sizeof(HashNode));
  if (!newNode) return;

  newNode->key = key;
  strncpy(newNode->value, value, VALUE_SIZE - 1);
  newNode->value[VALUE_SIZE - 1] = '\0';

  if (ht->table[index] != NULL) {
    Serial.println(" -> KOLISI TERJADI! Menambahkan ke rantai...");
  }

  newNode->next = ht->table[index];
  ht->table[index] = newNode;

  Serial.print(" -> Kunci ");
  Serial.print(key);
  Serial.print(" (Nilai: ");
  Serial.print(value);
  Serial.print(") berhasil dimasukkan di indeks ");
  Serial.println(index);
}

const char* searchNode(HashTable* ht, int key) {
  int index = hashFunction(key);
  HashNode* current = ht->table[index];

  while (current != NULL) {
    if (current->key == key) {
      return current->value;
    }
    current = current->next;
  }

  return "Tidak Ditemukan";
}

void deleteNode(HashTable* ht, int key) {
  int index = hashFunction(key);
  HashNode* current = ht->table[index];
  HashNode* prev = NULL;

  while (current != NULL && current->key != key) {
    prev = current;
    current = current->next;
  }

  if (current == NULL) {
    Serial.print(" -> Gagal hapus: Kunci ");
    Serial.print(key);
    Serial.println(" tidak ditemukan.");
    return;
  }

  if (prev == NULL) {
    ht->table[index] = current->next;
  } else {
    prev->next = current->next;
  }

  free(current);
  Serial.print(" -> Kunci ");
  Serial.print(key);
  Serial.println(" berhasil dihapus.");
}

void printTable(HashTable* ht) {
  Serial.println();
  Serial.println("--- ISI HASH TABLE (CHAINING) SAAT INI ---");
  for (int i = 0; i < TABLE_SIZE; i++) {
    Serial.print("Indeks ");
    Serial.print(i);
    Serial.print(": ");

    HashNode* current = ht->table[i];
    if (current == NULL) {
      Serial.println("NULL");
    } else {
      while (current != NULL) {
        Serial.print("[K:");
        Serial.print(current->key);
        Serial.print(", V:");
        Serial.print(current->value);
        Serial.print("] -> ");
        current = current->next;
      }
      Serial.println("NULL");
    }
  }
  Serial.println("------------------------------------------");
}

void setup() {
  Serial.begin(9600);
  while (!Serial) {
    ;
  }

  initHashTable(&myHashTable);

  Serial.println("\n[1. Memasukkan Data...]");
  insertNode(&myHashTable, 101, "Headset Gaming");
  insertNode(&myHashTable, 206, "Webcam HD");
  insertNode(&myHashTable, 103, "Mikrofon USB");

  Serial.println("\n[2. Mencetak Isi Hash Table...]");
  printTable(&myHashTable);

  Serial.println("\n[3. Mencari Data...]");
  Serial.print("Mencari Kunci 101: ");
  Serial.println(searchNode(&myHashTable, 101));

  Serial.println("\n[4. Menghapus Data...]");
  deleteNode(&myHashTable, 206);

  printTable(&myHashTable);
}

void loop() {
}	