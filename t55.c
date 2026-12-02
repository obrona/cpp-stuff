#include <stdlib.h>
#include <stdio.h>

typedef struct Node {
    int val;
    struct Node *left;
    struct Node *right;
} Node;

void clear(Node *node) {
    if (node == NULL) return;
    clear(node->left);
    clear(node->right);
    free(node);    
}

Node* make_node(int v) {
    Node* n = malloc(sizeof(Node));
    n->val = v;
    n->left = NULL;
    n->right = NULL;
    return n;
}


Node* make_binary_tree(int arr[], int sz, int s, int e) {
    if (s == e) return make_node(arr[s]);
    if (s > e) return NULL;
    int m = (s + e) >> 1;
    Node *l = make_binary_tree(arr, sz, s, m - 1);
    Node *r = make_binary_tree(arr, sz, m + 1, e);
    Node *n = make_node(arr[m]);
    n->left = l;
    n->right = r;
    return n;
}

void inorder(Node *n) {
    if (n == NULL) return;
    inorder(n->left);
    printf("%d\n", n->val);
    inorder(n->right);
}

int main() {
    int arr[] = {1,2,3,4,5,6,7,8,9};
    int sz = sizeof(arr) / sizeof(arr[0]);
    Node *n = make_binary_tree(arr, sz, 0, sz - 1);
    inorder(n);
    clear(n);
}