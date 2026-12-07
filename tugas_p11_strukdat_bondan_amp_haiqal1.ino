// -------- Deklarasi awal tipe Node --------
struct Node;            // forward declaration
typedef Node* NodePtr;  // alias pointer ke Node

// -------- Struktur Node --------
struct Node {
  float data;
  NodePtr left;
  NodePtr right;
};

// -------- Konfigurasi BST --------
NodePtr root = NULL;

// -------- Prototype Fungsi --------
NodePtr createNode(float val);
NodePtr insertNode(NodePtr node, float val);
void inorder(NodePtr node);
bool searchBST(NodePtr node, float targetSuhu);

// -------- Create Node --------
NodePtr createNode(float val) {
  NodePtr n = new Node;
  n->data = val;
  n->left = NULL;
  n->right = NULL;
  return n;
}

// -------- Insert Node --------
NodePtr insertNode(NodePtr node, float val) {
  if (node == NULL) {
    return createNode(val);
  }
  if (val < node->data) {
    node->left = insertNode(node->left, val);
  } else {
    node->right = insertNode(node->right, val);
  }
  return node;
}

// -------- Inorder Traversal --------
void inorder(NodePtr node) {
  if (node == NULL) return;
  inorder(node->left);
  Serial.print(node->data);
  Serial.print(" ");
  inorder(node->right);
}

// -------- Pencarian Node (Suhu) --------
bool searchBST(NodePtr node, float targetSuhu) {
  if (node == NULL) return false;
  if (node->data == targetSuhu) return true;
  else if (targetSuhu < node->data) return searchBST(node->left, targetSuhu);
  else return searchBST(node->right, targetSuhu);
}

// -------- Arduino Setup --------
void setup() {
  Serial.begin(9600);
  Serial.println("Program BST");
}

// -------- Arduino Loop --------
void loop() {
  int analogValue = analogRead(A0);
  float voltage = analogValue * (5.0 / 1023.0);
  float suhu = voltage * 100.0; // LM35

  Serial.print("Suhu terbaca: ");
  Serial.print(suhu);
  Serial.println(" °C");

  // Insert ke BST
  root = insertNode(root, suhu);

  Serial.print("Traversal BST (Inorder): ");
  inorder(root);
  Serial.println();

  // Pencarian suhu tertentu (bisa diganti ke nilai suhu yang ingin dicari)
  float target = suhu;
  if (searchBST(root, target)) {
    Serial.print("Suhu ");
    Serial.print(target);
    Serial.println(" ditemukan di tree!");
  } else {
    Serial.print("Suhu ");
    Serial.print(target);
    Serial.println(" TIDAK ditemukan di tree.");
  }

  Serial.println("---------------------------");
  delay(3000);
}