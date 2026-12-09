#include <cassert>
#include <iostream>

struct Node {
    int key;
    Node* left;
    Node* right;
    
    // Constructor
    Node(int val) {
        key = val;
        left = nullptr;
        right = nullptr;
    }
};

class BST {
    private:
        Node* root;

        Node* search_helper(Node* current, int target) {
            if (current == nullptr) {
                return nullptr;
            }

            if (target < current->key) {
                return search_helper(current->left, target);
            } else if (target > current->key) {
                return search_helper(current->right, target);
            }
            
            return current; // if target == current->key
        }

        Node* insert_helper(Node* current, int val) {
            if (current == nullptr) {
                Node* new_node = new Node(val);
                return new_node;
            }

            if (val < current->key) {
                current->left = insert_helper(current->left, val);
            } else if (val > current->key) {
                current->right = insert_helper(current->right, val);
            }
            
            // right after we attach the new node, each previous frame still has an unfinished recursive call 
            // so we must pass back up each frame's child node to reconfirm all the links 
            // otherwise every parent node in the path taken to insert the new node will overwrite its child node with nonsense.
            return current;
        }
        
        // walks down the right-most branch in O(n) time
        Node* max_node(Node* current) {
            if (current == nullptr) {
                return nullptr;
            } 
            
            while (current->right != nullptr) {
                current = current->right;
            }

            return current;
        }

        Node* remove_helper(Node* current, int target) {
            if (current == nullptr) {
                return nullptr;
            }
            
            if (target < current->key) {
                current->left = remove_helper(current->left, target);
            } else if (target > current->key) {
                current->right = remove_helper(current->right, target);
            } 
            // if none of the above if-blocks executed then target == current->key (this is the key to delete) so now what do we do?
            else { 
                // Case 0 - the node to delete has zero children
                if (current->left == nullptr && current->right == nullptr) {
                    delete current;
                    return nullptr; // the node we deleted was a leaf node so now pass back the new child to the parent's call frame so it can reconfirm
                } 
                // Case 1 - the node to delete has only 1 child
                else if (current->left == nullptr || current->right == nullptr) {
                    Node* temp = nullptr;
                    
                    if (current->left) {
                        temp = current->left;
                    }
                    else if (current->right) {
                        temp = current->right;
                    }
                    
                    delete current;
                    
                    // remember, previous frames still have an unfinished recursive call
                    // they're waiting to reconfirm their children
                    // since we swapped the node to be deleted to become a leaf, the parent of the node that was deleted must have its new child reconfirmed
                    // so we pass temp back to the previous frame
                    return temp;  
                } 
                // Case 2 - the node to delete has both children
                else if (current->left && current->right) {
                    Node* predecessor = max_node(current->left); // find the max of the node's left subtree
                    current->key = predecessor->key; // rewrite the node's value with the value of the predecessor
                    current->left = remove_helper(current->left, predecessor->key); // recurse down the left-subtree to delete the predecessor
                    return current; // again, we have to pass back the current new child to the parent's call frame
                }            
            }

            return current;
        }

        void inorder_helper(Node* node) {
            if (node == nullptr) {
                return;
            }
            
            inorder_helper(node->left);
            std::cout << node->key << " ";
            inorder_helper(node->right);
        }

    public:
        BST() {
            root = nullptr;
        }
        
        // O(h) time
        void insert(int key) {
            // on the very first call, we have an empty tree so root = nullptr and the recursive function call will be insert_helper(nullptr, some_val)
            // the value of root (nullptr) is passed by copy into the insert_helper function call
            // we immediately hit the base case and return the memory address of the newly created node back here 
            // but without assigning the recursive function call back to root, the memory address is just deleted.
            // assigning back to root is the only way the tree remembers where the top node lives.
            root = insert_helper(root, key);
        }
        
        // O(h) time
        Node* search(int key) {
            return search_helper(root, key);
        }
        
        // O(h) time
        void remove(int key) {
            root = remove_helper(root, key);
        }

        void inorder_print() {
            inorder_helper(root);
        }

        Node* get_root() {
            return root;
        }
};

int main() {
    BST tree;

    tree.insert(9);
    tree.insert(5);
    tree.insert(15);
    tree.insert(7);
    tree.insert(6);
    tree.insert(8);
    tree.insert(20);
    tree.insert(22);

    assert(tree.get_root()->key == 9);

    assert(tree.search(10) == nullptr);

    assert(tree.search(9) != nullptr);
    assert(tree.search(9)->key == 9);

    tree.remove(9);
    assert(tree.get_root()->key == 8);
    assert(tree.search(9) == nullptr);

    std::cout << "All assertions passed.\n";

    tree.inorder_print();
    std::cout << std::endl;

    return 0;
}