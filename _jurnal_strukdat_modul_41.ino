struct TreeNode {
 int data; 
 TreeNode* left; 
 TreeNode* right;
};
  TreeNode* buatNode(int val);
void preorder(TreeNode* n);

TreeNode* buatNode(int val) {
 TreeNode* node = new TreeNode; 
 node->data = val; 
 node->left = nullptr; 
 node->right = nullptr; 
 return node; 
}
void preorder(TreeNode* n) {
 if (n == nullptr) return;
 Serial.print(n->data);
 Serial.print(" "); 
 preorder(n->left);
 preorder(n->right);
}

TreeNode* root = nullptr;
void setup() {
 Serial.begin(9600);
 delay(500);
 root = buatNode(13);
 root->left = buatNode(10);
 root->left->left = buatNode(2);
 root->left->right = buatNode(11);
 root->left->left->left = buatNode(1); 
 root->left->left->right = buatNode(4); 
   root->right = buatNode(15); 
 root->right->left = buatNode(19); 
int("Preorder: ");
 preorder(root);
 Serial.println();
 
}
void loop() {
}
