struct TreeNode {
  int data;
  TreeNode* left;
  TreeNode* right;
};
// Deklarasi fungsi (Function Prototypes)
TreeNode* buatNode(int val);
void inorder(TreeNode* n);
void preorder(TreeNode* n);
void postorder(TreeNode* n);

// Fungsi untuk membuat node baru
TreeNode* buatNode(int val){
  TreeNode* node = new TreeNode;
  node->data = val;
  node->left = nullptr;
  node->right = nullptr;
  return node;
}
// Traversal Inorder (Kiri, Root, Kanan)
void inorder(TreeNode* n) {
  if (n == nullptr) return;
  inorder(n->left);
  Serial.print(n->data);
  Serial.print(" ");
  inorder(n->right);
}
// Traversal Preorder (Root, Kiri, Kanan)
void preorder(TreeNode* n) {
  if (n == nullptr) return;
  Serial.print(n->data);
  Serial.print(" ");
  preorder(n->left);
  preorder(n->right);
}
// Traversal Postorder (Kiri, Kanan, Root)
void postorder(TreeNode* n) {
  if (n == nullptr) return;
  postorder(n->left);
  postorder(n->right);
  Serial.print(n->data);
  Serial.print(" ");
}
TreeNode* root = nullptr;
void setup() {
  Serial.begin(9600);
  delay(500);
  // Membangun Binary Tree
  root = buatNode(50);
  root->left = buatNode(30);
  root->left->left = buatNode(40);
  root->left->right = buatNode(70);
  root->right = buatNode(20);
  root->right->right = buatNode(80);
  root->right->left = buatNode(60);
  // Mencetak hasil traversal
  Serial.print("Preorder: ");
  preorder(root);
  Serial.println();
  Serial.print("Inorder: ");
  inorder(root);
  Serial.println();
  Serial.print("Postorder: ");
  postorder(root);
  Serial.println();
}
void loop() {
}