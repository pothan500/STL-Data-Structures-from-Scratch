#include <cassert>
#include <iostream>
#include <climits>
#include <vector>
#include "../two_three_tree.cpp"

/*
AAA - Arrange, Act, Assert

ZOMBIES:
1. Z - Zero (Empty State): Test a brand-new object before anything is added
2. O - One (Single-item): The lifecycle of one item
3. M - Many (Multiple items): Insert several items and overwrite items
4. B - Boundary
5. I - Interface: Verify default arguments vs. explicit options
6. E - Exceptional/ Edge Inputs
7. S - Simple Scenarios First 
*/


void collect_inorder(Node* node, std::vector<int>& keys) {
    if (node == nullptr) {
        return;
    }

    collect_inorder(node->children[0], keys);
    keys.push_back(node->keys[0]);
    collect_inorder(node->children[1], keys);

    if (node->num_keys == 2) {
        keys.push_back(node->keys[1]);
        collect_inorder(node->children[2], keys);
    }
}

// pre-order traversal
void verify_nodes_helper(Node* node) {
    if (node == nullptr) {
        return;
    }

    // this function is only ever called at the very end of an operation
    // so the tree should now only have 2-nodes or 3-nodes. Nothing else
    assert(node->num_keys == 1 || node->num_keys == 2);
    
    if (node->num_keys == 1) {
        assert(node->keys[1] == 0);
        assert(node->keys[2] == 0);
        assert(node->children[2] == nullptr);
        assert(node->children[3] == nullptr);

        // Must be either a leaf (0 children) or a full internal 2-node (2 children)
        bool is_leaf = (node->children[0] == nullptr && node->children[1] == nullptr);
        bool is_internal = (node->children[0] != nullptr && node->children[1] != nullptr);
        assert(is_leaf || is_internal);

        verify_nodes_helper(node->children[0]);
        verify_nodes_helper(node->children[1]);
    } else if (node->num_keys == 2) {
        assert(node->keys[0] < node->keys[1]);
        assert(node->keys[2] == 0);
        assert(node->children[3] == nullptr);
        
        // Must be either a leaf (0 children) or a full internal 3-node (3 children)
        bool is_leaf = (node->children[0] == nullptr && node->children[1] == nullptr && node->children[2] == nullptr);
        bool is_internal = (node->children[0] != nullptr && node->children[1] != nullptr && node->children[2] != nullptr);
        assert(is_leaf || is_internal);

        verify_nodes_helper(node->children[0]);
        verify_nodes_helper(node->children[1]);
        verify_nodes_helper(node->children[2]);
    }
}

void verify_nodes(Node* root) {
    // 1. Verify structural correctness at every node:
    //    - every node is strictly a valid 2-node (1 key, 0 or 2 children) or 3-node (2 sorted keys, 0 or 3 children)
    //    - no unresolved bubbles (0 keys) or temporary overloaded 4-nodes (3 keys) remain after the operation
    //    - all unused key slots are cleared to 0 and all unused child pointers are nullptr
    verify_nodes_helper(root);

    // 2. Check global search-tree ordering (in-order keys must be strictly ascending)
    std::vector<int> keys;
    collect_inorder(root, keys);
    for (size_t i = 1; i < keys.size(); ++i) {
        assert(keys[i - 1] < keys[i]);
    }
}


void test_empty_tree() {
    TwoThreeTree tree; // empty tree
    
    assert(tree.search(42) == nullptr);
    
    tree.remove(42); // remove on empty tree
    assert(tree.get_root() == nullptr);
}

// Insert one item, search for it, and then delete it
void test_one_item_lifecycle() {
    TwoThreeTree tree;

    tree.insert(42);
    assert(tree.get_root() != nullptr);
    assert(tree.get_root()->keys[0] == 42);

    Node* searched_node = tree.search(42);
    assert(searched_node != nullptr);
    assert(searched_node->keys[0] == 42);

    tree.remove(42);
    assert(tree.search(42) == nullptr);
    assert(tree.get_root() == nullptr);
}

void test_many_items() {
    TwoThreeTree tree;
    std::vector<int> nums = {22, 48, 23, 79, 47, 21, 42, 100, 37, 14};

    for (int num : nums) {
        tree.insert(num);
        assert(tree.search(num)->keys[0] == num || tree.search(num)->keys[1] == num); // make sure the number actually added
    }

    assert(tree.search(999) == nullptr); // we never inserted this key so it should return nullptr

    for (int num : nums) {
        tree.remove(num);
        assert(tree.search(num) == nullptr); // make sure the numberwe removed is no longer in the tree
    }

    assert(tree.get_root() == nullptr); // the tree should now not exist, we removed all the values we inserted
}

void test_simple_insertion() {
    // target terminal node is a 2-node, inserting a key makes it a 3-node
    // make sure the ordering of the keys is correct
    
    TwoThreeTree tree;
    
    tree.insert(1);
    assert(tree.get_root() != nullptr); // make sure there actually is a root 
    assert(tree.get_root()->num_keys == 1); // the root should be a 2-node with only 1 key
    assert(tree.get_root()->keys[0] == 1); // make sure the key is actually the one we inserted

    tree.insert(2);
    assert(tree.get_root()->num_keys == 2); // the root should now be a 3-node with 2-keys
    assert(tree.get_root()->keys[1] == 2); // make sure the key is actually the one we inserted

    assert(tree.get_root()->keys[2] == 0); // make sure that the extra temporary key slot is still 0
    assert(tree.get_root()->keys[0] < tree.get_root()->keys[1]); // make sure that the keys are correctly ordered in the 3-node
}

// test boundary values (INT_MIN, INT_MAX, and 0) across splits, search, and deletions
// make sure 0 is never confused with an empty slot cleared to 0, and that missing boundary keys do nothing
void test_edge_inputs() {
    // first case: INT_MIN, 0, and INT_MAX boundary values across splits, search, and deletions
    {
        // Arrange
        TwoThreeTree tree;
        tree.insert(0);           // root: [0]
        tree.insert(INT_MIN);     // root: [INT_MIN | 0]
        tree.insert(INT_MAX);     // splits -> root: [0], left: [INT_MIN], right: [INT_MAX]
        tree.insert(INT_MIN + 1); // left child: [INT_MIN | INT_MIN + 1]
        tree.insert(INT_MAX - 1); // right child: [INT_MAX - 1 | INT_MAX]

        // Assert
        assert(tree.get_root() != nullptr); // make sure the root actually exists
        assert(tree.get_root()->num_keys == 1 && tree.get_root()->keys[0] == 0); // make sure the root is a 2-node (1 key) holding 0
        assert(tree.get_root()->children[0]->keys[0] == INT_MIN); // make sure the left child's keys are correct
        assert(tree.get_root()->children[0]->keys[1] == INT_MIN + 1);
        assert(tree.get_root()->children[1]->keys[0] == INT_MAX - 1); // make sure the right child's keys are correct
        assert(tree.get_root()->children[1]->keys[1] == INT_MAX);

        // make sure we can actually find all the boundary values
        assert(tree.search(INT_MIN) != nullptr);
        assert(tree.search(INT_MAX) != nullptr);
        assert(tree.search(0) != nullptr);
        verify_nodes(tree.get_root());

        // Act
        tree.remove(0); // delete 0 from the root (copy-and-snip replaces it with predecessor INT_MIN + 1)

        // Assert
        assert(tree.search(0) == nullptr); // make sure 0 is no longer in the tree
        assert(tree.get_root()->num_keys == 1 && tree.get_root()->keys[0] == INT_MIN + 1); // make sure the root is now INT_MIN + 1
        assert(tree.get_root()->children[0]->num_keys == 1 && tree.get_root()->children[0]->keys[0] == INT_MIN); // make sure left child downgraded to a 2-node (1 key)
        verify_nodes(tree.get_root());

        // Act
        tree.remove(INT_MIN); // delete INT_MIN, triggering a bubble and fusing into [INT_MAX - 1 | INT_MAX]

        // Assert
        assert(tree.search(INT_MIN) == nullptr); // make sure INT_MIN is no longer in the tree
        assert(tree.get_root()->keys[0] == INT_MAX - 1);
        verify_nodes(tree.get_root());

        // Act
        tree.remove(INT_MAX); // delete INT_MAX from the 3-node

        // Assert
        assert(tree.search(INT_MAX) == nullptr); // make sure INT_MAX is no longer in the tree
        assert(tree.get_root()->num_keys == 2); // make sure the root is now a 3-node (2 keys)
        assert(tree.get_root()->keys[0] == INT_MIN + 1 && tree.get_root()->keys[1] == INT_MAX - 1);
        verify_nodes(tree.get_root());

        // Act
        tree.remove(INT_MIN + 1);
        tree.remove(INT_MAX - 1);

        // Assert
        assert(tree.get_root() == nullptr); // make sure the tree is now completely empty
    }

    // second case: removing non-existent boundary keys from a populated tree does nothing
    {
        // Arrange
        // Root: [20], left child: [10], right child: [30]
        TwoThreeTree tree;
        for (int num : {20, 10, 30}) {
            tree.insert(num);
        }

        // Act
        tree.remove(INT_MIN); // try to remove a key smaller than everything in the tree
        tree.remove(15);      // try to remove a missing key in the middle
        tree.remove(INT_MAX); // try to remove a key larger than everything in the tree

        // Assert
        assert(tree.get_root() != nullptr); // make sure the root is still untouched
        assert(tree.get_root()->num_keys == 1 && tree.get_root()->keys[0] == 20);
        assert(tree.get_root()->children[0]->num_keys == 1 && tree.get_root()->children[0]->keys[0] == 10);
        assert(tree.get_root()->children[1]->num_keys == 1 && tree.get_root()->children[1]->keys[0] == 30);

        verify_nodes(tree.get_root());
    }
}

namespace complex_insertion::two_node_parent {        
    // insert into left branch
    // root is a 2-node (1-key)
    // left child is a 3-node (2 keys), right child is a 2-node (1 key)
    // overload left child with 3 keys
    // middle key should go up to parent onto the left side, children should shift over to the right
    // parent should be a 3-node (2-keys)
    void test_insert_into_left_branch() {
        // Arrange
        TwoThreeTree tree;
        for (int num : {20, 10, 30, 5}) {
            tree.insert(num);
        }
        // tree.insert(20); // root: [20]
        // tree.insert(10); // root: [10 | 20]
        // tree.insert(30); // splits -> root: [20], children: [10] and [30]
        // tree.insert(5); // left child becomes [5 | 10]; root is still 2-node [20]

        // Act
        tree.insert(12); // [5 | 10] left child overloads to [5 | 10 | 12], should promote 10 into [20]

        // Assert
        assert(tree.get_root()->num_keys == 2);
        assert(tree.get_root()->keys[0] == 10);
        assert(tree.get_root()->keys[1] == 20);
        for (int i = 0; i < 3; ++i) {
            assert(tree.get_root()->children[i] != nullptr); // make sure that the root has 3 children
            assert(tree.get_root()->children[i]->num_keys == 1); // make sure that all the children are 2-nodes
        }

        Node* left_child = tree.get_root()->children[0];
        Node* middle_child = tree.get_root()->children[1];
        Node* right_child = tree.get_root()->children[2];

        assert(left_child->keys[0] == 5);
        assert(middle_child->keys[0] == 12);
        assert(right_child->keys[0] == 30);
        assert(left_child->keys[0] < middle_child->keys[0] && middle_child->keys[0] < right_child->keys[0]); // make sure the ordering of the children is correct

        verify_nodes(tree.get_root());
    }

    // insert into right branch
    // root is a 2-node (1-key)
    // right child is a 3-node (2 keys), left child is a 2-node (1 key)
    // overload right child with 3 keys
    // middle key should go up to parent onto the right side, children should shift over to the left
    // parent should be a 3-node (2-keys)
    void test_insert_into_right_branch() {
        // Arrange
        TwoThreeTree tree;
        for (int num : {20, 10, 30, 22}) {
            tree.insert(num);
        }

        // Act
        tree.insert(25);

        // Assert
        assert(tree.get_root()->num_keys == 2);
        assert(tree.get_root()->keys[0] == 20);
        assert(tree.get_root()->keys[1] == 25);
        for (int i = 0; i < 3; ++i) {
            assert(tree.get_root()->children[i] != nullptr); // make sure that the root has 3 children
            assert(tree.get_root()->children[i]->num_keys == 1); // make sure that all the children are 2-nodes
        }

        Node* left_child = tree.get_root()->children[0];
        Node* middle_child = tree.get_root()->children[1];
        Node* right_child = tree.get_root()->children[2];

        assert(left_child->keys[0] == 10);
        assert(middle_child->keys[0] == 22);
        assert(right_child->keys[0] == 30);
        assert(left_child->keys[0] < middle_child->keys[0] && middle_child->keys[0] < right_child->keys[0]); // make sure the ordering of the children is correct

        verify_nodes(tree.get_root());
    }
}


namespace complex_insertion::three_node_parent {
    // insert into left branch
    // root is a 3-node (2 keys)
    // left child is a 3-node (2 keys), middle child is a 2-node (1 key), right child is a 2-node (1 key)
    // overload left child with 3 keys
    // middle key should go up to parent onto the left side, overloading the root into a 4-node
    // root splits and pushes its middle key up to become a new 2-node (1 key) root with two 2-node (1 key) children
    void test_insert_into_left_branch() {
        // Arrange
        TwoThreeTree tree;
        for (int num : {20, 10, 30, 5, 12, 2}) {
            tree.insert(num);
        }

        // tree.insert(20); // root: [20]
        // tree.insert(10); // root: [10 | 20]
        // tree.insert(30); // splits -> root: [20], children: [10] and [30]
        // tree.insert(5); // left child becomes [5 | 10]; root is still 2-node [20]
        // tree.insert(12); // root [10 | 20], left child [5], middle child [10], right child [30]
        // tree.insert(2); // left child [2 | 5]

        // Act
        tree.insert(7); // left child [2 | 5] overloads to [2 | 5 | 7], should promote 5 into root [10 | 20] and then [10] will become new root with 2 children

        // Assert
        assert(tree.get_root()->num_keys == 1 && tree.get_root()->keys[0] == 10); // make sure that the root is a 2-node with only 1 key and that the one key is 10
        assert(tree.get_root()->keys[1] == 0 && tree.get_root()->keys[2] == 0);
        
        Node* root_left_child = tree.get_root()->children[0];
        Node* root_right_child = tree.get_root()->children[1];
        
        assert(root_left_child != nullptr && root_right_child != nullptr); // make sure the root has two children
        // make sure that the keys of root's two children are correct
        assert(root_left_child->keys[0] == 5); 
        assert(root_right_child->keys[0] == 20);

        // make sure that terminal nodes are all 2-nodes
        assert(root_left_child->children[0]->num_keys == 1);
        assert(root_left_child->children[1]->num_keys == 1);
        assert(root_right_child->children[0]->num_keys == 1);
        assert(root_right_child->children[1]->num_keys == 1);

        // make sure that the terminal nodes' values are all correct
        assert(root_left_child->children[0]->keys[0] == 2);
        assert(root_left_child->children[1]->keys[0] == 7);
        assert(root_right_child->children[0]->keys[0] == 12);
        assert(root_right_child->children[1]->keys[0] == 30);

        verify_nodes(tree.get_root());
    }

    // insert into middle branch
    // root is a 3-node (2 keys)
    // left child is a 2-node (1 key), middle child is a 3-node (2 keys), right child is a 2-node (1 key)
    // overload middle child with 3 keys
    // middle key should go up into the middle of the parent, overloading the root into a 4-node
    // root splits and pushes its middle key up to become a new 2-node (1 key) root with two 2-node (1 key) children
    void test_insert_into_middle_branch() {
        // Arrange
        TwoThreeTree tree;
        for (int num : {20, 10, 30, 5, 12, 15}) {
            tree.insert(num);
        }

        // tree.insert(20); // root: [20]
        // tree.insert(10); // root: [10 | 20]
        // tree.insert(30); // splits -> root: [20], children: [10] and [30]
        // tree.insert(5); // left child becomes [5 | 10]; root is still 2-node [20]
        // tree.insert(12); // root [10 | 20], left child [5], middle child [12], right child [30]
        // tree.insert(15); // middle child [12 | 15]

        // Act
        tree.insert(18); // middle child [12 | 15] overloads to [12 | 15 | 18], should promote 15 into root [10 | 20] and then [15] will become new root with 2 children

        // Assert
        assert(tree.get_root()->num_keys == 1 && tree.get_root()->keys[0] == 15); // make sure that the root is a 2-node with only 1 key and that the one key is 15
        assert(tree.get_root()->keys[1] == 0 && tree.get_root()->keys[2] == 0);
        
        Node* root_left_child = tree.get_root()->children[0];
        Node* root_right_child = tree.get_root()->children[1];
        
        assert(root_left_child != nullptr && root_right_child != nullptr); // make sure the root has two children
        // make sure that the keys of root's two children are correct
        assert(root_left_child->keys[0] == 10); 
        assert(root_right_child->keys[0] == 20);

        // make sure that terminal nodes are all 2-nodes
        assert(root_left_child->children[0]->num_keys == 1);
        assert(root_left_child->children[1]->num_keys == 1);
        assert(root_right_child->children[0]->num_keys == 1);
        assert(root_right_child->children[1]->num_keys == 1);

        // make sure that the terminal nodes' values are all correct
        assert(root_left_child->children[0]->keys[0] == 5);
        assert(root_left_child->children[1]->keys[0] == 12);
        assert(root_right_child->children[0]->keys[0] == 18);
        assert(root_right_child->children[1]->keys[0] == 30);

        verify_nodes(tree.get_root());
    }

    // insert into right branch
    // root is a 3-node (2 keys)
    // left child is a 2-node (1 key), middle child is a 2-node (1 key), right child is a 3-node (2 keys)
    // overload right child with 3 keys
    // middle key should go up to parent onto the right side, overloading the root into a 4-node
    // root splits and pushes its middle key up to become a new 2-node (1 key) root with two 2-node (1 key) children
    void test_insert_into_right_branch() {
        // Arrange
        TwoThreeTree tree;
        for (int num : {20, 10, 30, 5, 12, 40}) {
            tree.insert(num);
        }

        // tree.insert(20); // root: [20]
        // tree.insert(10); // root: [10 | 20]
        // tree.insert(30); // splits -> root: [20], children: [10] and [30]
        // tree.insert(5); // left child becomes [5 | 10]; root is still 2-node [20]
        // tree.insert(12); // root [10 | 20], left child [5], middle child [12], right child [30]
        // tree.insert(40); // right child [30 | 40]

        // Act
        tree.insert(50); // right child [30 | 40] overloads to [30 | 40 | 50], should promote 40 into root [10 | 20] and then [20] will become new root with 2 children

        // Assert
        assert(tree.get_root()->num_keys == 1 && tree.get_root()->keys[0] == 20); // make sure that the root is a 2-node with only 1 key and that the one key is 20
        
        Node* root_left_child = tree.get_root()->children[0];
        Node* root_right_child = tree.get_root()->children[1];
        
        assert(root_left_child != nullptr && root_right_child != nullptr); // make sure the root has two children
        // make sure that the keys of root's two children are correct
        assert(root_left_child->keys[0] == 10); 
        assert(root_right_child->keys[0] == 40);

        // make sure that terminal nodes are all 2-nodes
        assert(root_left_child->children[0]->num_keys == 1);
        assert(root_left_child->children[1]->num_keys == 1);
        assert(root_right_child->children[0]->num_keys == 1);
        assert(root_right_child->children[1]->num_keys == 1);

        // make sure that the terminal nodes' values are all correct
        assert(root_left_child->children[0]->keys[0] == 5);
        assert(root_left_child->children[1]->keys[0] == 12);
        assert(root_right_child->children[0]->keys[0] == 30);
        assert(root_right_child->children[1]->keys[0] == 50);

        verify_nodes(tree.get_root());
    }
}


namespace removal::two_node_parent {
    // delete from left child when parent is a 2-node (1 key) and right sibling is a 2-node (1 key) (CASE 1)
    // left child loses its only key and becomes a bubble
    // right sibling is a 2-node and cannot spare a key, so parent's key drops down to fuse with right sibling into a 3-node (2 keys)
    // parent becomes a bubble and propagates up to the grandparent (root), which is also a 2-node (1 key) with a 2-node right child
    // grandparent's key drops down to fuse with its right child, shrinking the tree height by 1 and making the root a 3-node (2 keys)
    void test_two_node_sibling_left_bubble() {
        // Arrange
        // Grandparent (root): [40]
        // Left parent: [20] -> leaves: [10], [30]
        // Right parent: [60] -> leaves: [50], [70]
        TwoThreeTree tree;
        for (int num : {40, 20, 60, 10, 30, 50, 70}) {
            tree.insert(num);
        }

        // Act
        tree.remove(10);

        // Assert
        assert(tree.get_root() != nullptr); // make sure that the root is not a bubble
        assert(tree.get_root()->num_keys == 2); // make sure that the root is a 3-node with 2 key
        assert(tree.get_root()->keys[0] == 40); // make sure the values of the keys are correct 
        assert(tree.get_root()->keys[1] == 60); // make sure the values of the keys are correct 

        assert(tree.get_root()->children[0]->num_keys == 2); // make sure the left child is a 3-node
        assert(tree.get_root()->children[0]->keys[0] == 20); // make sure the values are correct
        assert(tree.get_root()->children[0]->keys[1] == 30);

        // make sure the middle and right child are 2-nodes
        assert(tree.get_root()->children[1]->num_keys == 1);
        assert(tree.get_root()->children[2]->num_keys == 1);

        // make sure the values are correct
        assert(tree.get_root()->children[1]->keys[0] == 50);
        assert(tree.get_root()->children[2]->keys[0] == 70);

        // shall i make sure that the keys are all ascending order from left-to-right here?
        // if so, should we not have done that before aswell?
        // isn't that part of "preserving the invariant"?

        verify_nodes(tree.get_root());
    }

    // delete from right child when parent is a 2-node (1 key) and left sibling is a 2-node (1 key) (CASE 1)
    // right child loses its only key and becomes a bubble
    // left sibling is a 2-node and cannot spare a key, so parent's key drops down to fuse with left sibling into a 3-node (2 keys)
    // parent becomes a bubble and propagates up to the grandparent (root), which is also a 2-node (1 key) with a 2-node left child
    // grandparent's key drops down to fuse with its left child, shrinking the tree height by 1 and making the root a 3-node (2 keys)
    void test_two_node_sibling_right_bubble() {
        // Arrange
        // Grandparent (root): [40]
        // Left parent: [20] -> leaves: [10], [30]
        // Right parent: [60] -> leaves: [50], [70]
        TwoThreeTree tree;
        for (int num : {40, 20, 60, 10, 30, 50, 70}) {
            tree.insert(num);
        }

        // Act
        tree.remove(70);

        // Assert
        assert(tree.get_root() != nullptr); // make sure that the root is not a bubble
        assert(tree.get_root()->num_keys == 2); // make sure that the root is a 3-node with 2 keys
        assert(tree.get_root()->keys[0] == 20); // make sure the values of the keys are correct
        assert(tree.get_root()->keys[1] == 40); // make sure the values of the keys are correct

        // make sure the left and middle child are 2-nodes
        assert(tree.get_root()->children[0]->num_keys == 1);
        assert(tree.get_root()->children[1]->num_keys == 1);

        // make sure the values are correct
        assert(tree.get_root()->children[0]->keys[0] == 10);
        assert(tree.get_root()->children[1]->keys[0] == 30);

        assert(tree.get_root()->children[2]->num_keys == 2); // make sure the right child is a 3-node
        assert(tree.get_root()->children[2]->keys[0] == 50); // make sure the values are correct
        assert(tree.get_root()->children[2]->keys[1] == 60);

        verify_nodes(tree.get_root());
    }

    // delete from left child when parent is a 2-node (1 key) and right sibling is a 3-node (2 keys) (CASE 2)
    // left child loses its only key and becomes a bubble
    // right sibling can spare a key, so its left key goes up to the parent and parent's original key drops down into the bubble
    // both children become 2-nodes (1 key) and parent stays a 2-node (1 key), so no bubble propagates up
    void test_three_node_sibling_left_bubble() {
        // Arrange
        // Grandparent (root): [40]
        // Left parent: [20] -> leaves: [10], [30 | 35]
        // Right parent: [60] -> leaves: [50], [70]
        TwoThreeTree tree;
        for (int num : {40, 20, 60, 10, 30, 50, 70, 35}) {
            tree.insert(num);
        }

        // Act
        tree.remove(10);

        // Assert
        assert(tree.get_root() != nullptr); // make sure that the root is not a bubble
        assert(tree.get_root()->num_keys == 1); // make sure that the root is still a 2-node with 1 key
        assert(tree.get_root()->keys[0] == 40); // make sure the value of the root key is correct

        Node* left_parent = tree.get_root()->children[0];
        Node* right_parent = tree.get_root()->children[1];

        // make sure both parents are 2-nodes with the correct keys
        assert(left_parent->num_keys == 1 && left_parent->keys[0] == 30);
        assert(right_parent->num_keys == 1 && right_parent->keys[0] == 60);

        // make sure all terminal leaves are 2-nodes
        assert(left_parent->children[0]->num_keys == 1);
        assert(left_parent->children[1]->num_keys == 1);
        assert(right_parent->children[0]->num_keys == 1);
        assert(right_parent->children[1]->num_keys == 1);

        // make sure the values of the terminal leaves are correct
        assert(left_parent->children[0]->keys[0] == 20);
        assert(left_parent->children[1]->keys[0] == 35);
        assert(right_parent->children[0]->keys[0] == 50);
        assert(right_parent->children[1]->keys[0] == 70);

        verify_nodes(tree.get_root());
    }


    // delete from right child when parent is a 2-node (1 key) and left sibling is a 3-node (2 keys) (CASE 2)
    // right child loses its only key and becomes a bubble
    // left sibling can spare a key, so its right key goes up to the parent and parent's original key drops down into the bubble
    // both children become 2-nodes (1 key) and parent stays a 2-node (1 key), so no bubble propagates up
    void test_three_node_sibling_right_bubble() {
        // Arrange
        // Grandparent (root): [40]
        // Left parent: [20] -> leaves: [10], [30]
        // Right parent: [60] -> leaves: [45 | 50], [70]
        TwoThreeTree tree;
        for (int num : {40, 20, 60, 10, 30, 50, 70, 45}) {
            tree.insert(num);
        }

        // Act
        tree.remove(70);

        // Assert
        assert(tree.get_root() != nullptr); // make sure that the root is not a bubble
        assert(tree.get_root()->num_keys == 1); // make sure that the root is still a 2-node with 1 key
        assert(tree.get_root()->keys[0] == 40); // make sure the value of the root key is correct

        Node* left_parent = tree.get_root()->children[0];
        Node* right_parent = tree.get_root()->children[1];

        // make sure both parents are 2-nodes with the correct keys
        assert(left_parent->num_keys == 1 && left_parent->keys[0] == 20);
        assert(right_parent->num_keys == 1 && right_parent->keys[0] == 50);

        // make sure all terminal leaves are 2-nodes
        assert(left_parent->children[0]->num_keys == 1);
        assert(left_parent->children[1]->num_keys == 1);
        assert(right_parent->children[0]->num_keys == 1);
        assert(right_parent->children[1]->num_keys == 1);

        // make sure the values of the terminal leaves are correct
        assert(left_parent->children[0]->keys[0] == 10);
        assert(left_parent->children[1]->keys[0] == 30);
        assert(right_parent->children[0]->keys[0] == 45);
        assert(right_parent->children[1]->keys[0] == 60);

        verify_nodes(tree.get_root());
    }
}


namespace removal::three_node_parent {
    // delete from left child when parent is a 3-node (2 keys) and adjacent middle sibling is a 2-node (1 key) (CASE 3)
    // left child loses its only key and becomes a bubble
    // middle sibling is a 2-node and cannot spare a key, so parent's left key drops down to fuse with middle sibling into a 3-node (2 keys)
    // parent shifts its right key left and downgrades to a 2-node (1 key) with two children
    void test_two_node_sibling_left_bubble() {
        // Arrange
        // Root: [10 | 20]
        // Left child: [5], middle child: [12], right child: [30]
        TwoThreeTree tree;
        for (int num : {20, 10, 30, 5, 12}) {
            tree.insert(num);
        }

        // Act
        tree.remove(5);

        // Assert
        assert(tree.get_root() != nullptr); // make sure that the root is not a bubble
        assert(tree.get_root()->num_keys == 1); // make sure that the root downgraded to a 2-node with 1 key
        assert(tree.get_root()->keys[0] == 20); // make sure the value of the root key is correct
        assert(tree.get_root()->keys[1] == 0 && tree.get_root()->keys[2] == 0);

        assert(tree.get_root()->children[0]->num_keys == 2); // make sure the left child is a 3-node
        assert(tree.get_root()->children[0]->keys[0] == 10); // make sure the values are correct
        assert(tree.get_root()->children[0]->keys[1] == 12);

        assert(tree.get_root()->children[1]->num_keys == 1); // make sure the right child is a 2-node
        assert(tree.get_root()->children[1]->keys[0] == 30); // make sure the value is correct
        assert(tree.get_root()->children[2] == nullptr); // make sure the third child slot is cleared

        verify_nodes(tree.get_root());
    }

    // delete from middle child when parent is a 3-node (2 keys) and both left and right siblings are 2-nodes (1 key) (CASE 3)
    // middle child loses its only key and becomes a bubble
    // neither sibling can spare a key, so parent's left key drops down to fuse with left sibling into a 3-node (2 keys)
    // parent shifts its right key left and downgrades to a 2-node (1 key) with two children
    void test_two_node_sibling_middle_bubble() {
        // Arrange
        // Root: [10 | 20]
        // Left child: [5], middle child: [12], right child: [30]
        TwoThreeTree tree;
        for (int num : {20, 10, 30, 5, 12}) {
            tree.insert(num);
        }

        // Act
        tree.remove(12);

        // Assert
        assert(tree.get_root() != nullptr); // make sure that the root is not a bubble
        assert(tree.get_root()->num_keys == 1); // make sure that the root downgraded to a 2-node with 1 key
        assert(tree.get_root()->keys[0] == 20); // make sure the value of the root key is correct
        assert(tree.get_root()->keys[1] == 0 && tree.get_root()->keys[2] == 0);

        assert(tree.get_root()->children[0]->num_keys == 2); // make sure the left child is a 3-node
        assert(tree.get_root()->children[0]->keys[0] == 5); // make sure the values are correct
        assert(tree.get_root()->children[0]->keys[1] == 10);

        assert(tree.get_root()->children[1]->num_keys == 1); // make sure the right child is a 2-node
        assert(tree.get_root()->children[1]->keys[0] == 30); // make sure the value is correct
        assert(tree.get_root()->children[2] == nullptr); // make sure the third child slot is cleared

        verify_nodes(tree.get_root());
    }

    // delete from right child when parent is a 3-node (2 keys) and adjacent middle sibling is a 2-node (1 key) (CASE 3)
    // right child loses its only key and becomes a bubble
    // middle sibling is a 2-node and cannot spare a key, so parent's right key drops down to fuse with middle sibling into a 3-node (2 keys)
    // parent downgrades to a 2-node (1 key) with two children
    void test_two_node_sibling_right_bubble() {
        // Arrange
        // Root: [10 | 20]
        // Left child: [5], middle child: [12], right child: [30]
        TwoThreeTree tree;
        for (int num : {20, 10, 30, 5, 12}) {
            tree.insert(num);
        }

        // Act
        tree.remove(30);

        // Assert
        assert(tree.get_root() != nullptr); // make sure that the root is not a bubble
        assert(tree.get_root()->num_keys == 1); // make sure that the root downgraded to a 2-node with 1 key
        assert(tree.get_root()->keys[0] == 10); // make sure the value of the root key is correct
        assert(tree.get_root()->keys[1] == 0 && tree.get_root()->keys[2] == 0);

        assert(tree.get_root()->children[0]->num_keys == 1); // make sure the left child is a 2-node
        assert(tree.get_root()->children[0]->keys[0] == 5); // make sure the value is correct

        assert(tree.get_root()->children[1]->num_keys == 2); // make sure the right child is a 3-node
        assert(tree.get_root()->children[1]->keys[0] == 12); // make sure the values are correct
        assert(tree.get_root()->children[1]->keys[1] == 20);
        assert(tree.get_root()->children[2] == nullptr); // make sure the third child slot is cleared

        verify_nodes(tree.get_root());
    }

    // delete from left child when parent is a 3-node (2 keys) and adjacent middle sibling is a 3-node (2 keys) (CASE 4)
    // left child loses its only key and becomes a bubble
    // middle sibling can spare a key, so its left key goes up to parent's left slot and parent's original left key drops down into the bubble
    // parent stays a 3-node (2 keys) and all three children become 2-nodes (1 key)
    void test_three_node_sibling_left_bubble() {
        // Arrange
        // Root: [10 | 20]
        // Left child: [5], middle child: [12 | 15], right child: [30]
        TwoThreeTree tree;
        for (int num : {20, 10, 30, 5, 12, 15}) {
            tree.insert(num);
        }

        // Act
        tree.remove(5);

        // Assert
        assert(tree.get_root() != nullptr); // make sure that the root is not a bubble
        assert(tree.get_root()->num_keys == 2); // make sure that the root is still a 3-node with 2 keys
        assert(tree.get_root()->keys[0] == 12); // make sure the values of the keys are correct
        assert(tree.get_root()->keys[1] == 20);

        // make sure all three children are 2-nodes
        assert(tree.get_root()->children[0]->num_keys == 1);
        assert(tree.get_root()->children[1]->num_keys == 1);
        assert(tree.get_root()->children[2]->num_keys == 1);

        // make sure the values are correct
        assert(tree.get_root()->children[0]->keys[0] == 10);
        assert(tree.get_root()->children[1]->keys[0] == 15);
        assert(tree.get_root()->children[2]->keys[0] == 30);

        verify_nodes(tree.get_root());
    }

    // delete from middle child when parent is a 3-node (2 keys) and left sibling is a 3-node (2 keys) (CASE 4)
    // middle child loses its only key and becomes a bubble
    // left sibling can spare a key, so its right key goes up to parent's left slot and parent's original left key drops down into the bubble
    // parent stays a 3-node (2 keys), left and middle children become 2-nodes (1 key), and right child stays a 3-node (2 keys)
    void test_three_node_left_sibling_middle_bubble() {
        // Arrange
        // Root: [10 | 20]
        // Left child: [2 | 5], middle child: [12], right child: [25 | 30]
        TwoThreeTree tree;
        for (int num : {20, 10, 30, 5, 12, 2, 25}) {
            tree.insert(num);
        }

        // Act
        tree.remove(12);

        // Assert
        assert(tree.get_root() != nullptr); // make sure that the root is not a bubble
        assert(tree.get_root()->num_keys == 2); // make sure that the root is still a 3-node with 2 keys
        assert(tree.get_root()->keys[0] == 5); // make sure the values of the keys are correct
        assert(tree.get_root()->keys[1] == 20);

        // make sure the left and middle children are 2-nodes, and the right child is still a 3-node
        assert(tree.get_root()->children[0]->num_keys == 1);
        assert(tree.get_root()->children[1]->num_keys == 1);
        assert(tree.get_root()->children[2]->num_keys == 2);

        // make sure the values are correct
        assert(tree.get_root()->children[0]->keys[0] == 2);
        assert(tree.get_root()->children[1]->keys[0] == 10);
        assert(tree.get_root()->children[2]->keys[0] == 25);
        assert(tree.get_root()->children[2]->keys[1] == 30);

        verify_nodes(tree.get_root());
    }

    // delete from middle child when parent is a 3-node (2 keys), left sibling is a 2-node (1 key), and right sibling is a 3-node (2 keys) (CASE 4)
    // middle child loses its only key and becomes a bubble
    // left sibling cannot spare a key, so right sibling pushes its left key up to parent's right slot and parent's original right key drops down into the bubble
    // parent stays a 3-node (2 keys) and all three children become 2-nodes (1 key)
    void test_three_node_right_sibling_middle_bubble() {
        // Arrange
        // Root: [10 | 20]
        // Left child: [5], middle child: [12], right child: [25 | 30]
        TwoThreeTree tree;
        for (int num : {20, 10, 30, 5, 12, 25}) {
            tree.insert(num);
        }

        // Act
        tree.remove(12);

        // Assert
        assert(tree.get_root() != nullptr); // make sure that the root is not a bubble
        assert(tree.get_root()->num_keys == 2); // make sure that the root is still a 3-node with 2 keys
        assert(tree.get_root()->keys[0] == 10); // make sure the values of the keys are correct
        assert(tree.get_root()->keys[1] == 25);

        // make sure all three children are 2-nodes
        assert(tree.get_root()->children[0]->num_keys == 1);
        assert(tree.get_root()->children[1]->num_keys == 1);
        assert(tree.get_root()->children[2]->num_keys == 1);

        // make sure the values are correct
        assert(tree.get_root()->children[0]->keys[0] == 5);
        assert(tree.get_root()->children[1]->keys[0] == 20);
        assert(tree.get_root()->children[2]->keys[0] == 30);

        verify_nodes(tree.get_root());
    }

    // delete from right child when parent is a 3-node (2 keys) and adjacent middle sibling is a 3-node (2 keys) (CASE 4)
    // right child loses its only key and becomes a bubble
    // middle sibling can spare a key, so its right key goes up to parent's right slot and parent's original right key drops down into the bubble
    // parent stays a 3-node (2 keys) and all three children become 2-nodes (1 key)
    void test_three_node_sibling_right_bubble() {
        // Arrange
        // Root: [10 | 20]
        // Left child: [5], middle child: [12 | 15], right child: [30]
        TwoThreeTree tree;
        for (int num : {20, 10, 30, 5, 12, 15}) {
            tree.insert(num);
        }

        // Act
        tree.remove(30);

        // Assert
        assert(tree.get_root() != nullptr); // make sure that the root is not a bubble
        assert(tree.get_root()->num_keys == 2); // make sure that the root is still a 3-node with 2 keys
        assert(tree.get_root()->keys[0] == 10); // make sure the values of the keys are correct
        assert(tree.get_root()->keys[1] == 15);

        // make sure all three children are 2-nodes
        assert(tree.get_root()->children[0]->num_keys == 1);
        assert(tree.get_root()->children[1]->num_keys == 1);
        assert(tree.get_root()->children[2]->num_keys == 1);

        // make sure the values are correct
        assert(tree.get_root()->children[0]->keys[0] == 5);
        assert(tree.get_root()->children[1]->keys[0] == 12);
        assert(tree.get_root()->children[2]->keys[0] == 20);

        verify_nodes(tree.get_root());
    }
}


namespace duplicate_insertion {
    void test_terminal_two_node() {
        // Arrange
        TwoThreeTree tree;
        tree.insert(10); // root: [10]

        // Act
        tree.insert(10); // duplicate key should be ignored and do nothing

        // Assert
        assert(tree.get_root() != nullptr); // make sure the root still exists
        assert(tree.get_root()->num_keys == 1); // make sure the root is still a 2-node with 1 key
        assert(tree.get_root()->keys[0] == 10); // make sure the existing key is unchanged
        assert(tree.get_root()->keys[1] == 0 && tree.get_root()->keys[2] == 0); // make sure extra key slots are still 0
        assert(tree.get_root()->children[0] == nullptr && tree.get_root()->children[1] == nullptr); // make sure it is still a leaf

        verify_nodes(tree.get_root());
    }

    void test_terminal_three_node() {
        // Arrange
        TwoThreeTree tree;
        tree.insert(10); // root: [10]
        tree.insert(20); // root: [10 | 20]

        // Act
        tree.insert(10); // duplicate of left key should do nothing
        tree.insert(20); // duplicate of right key should do nothing

        // Assert
        assert(tree.get_root() != nullptr); // make sure the root still exists
        assert(tree.get_root()->num_keys == 2); // make sure the root is still a 3-node with 2 keys
        assert(tree.get_root()->keys[0] == 10); // make sure the left key is unchanged
        assert(tree.get_root()->keys[1] == 20); // make sure the right key is unchanged
        assert(tree.get_root()->keys[2] == 0); // make sure the extra temporary key slot is still 0
        assert(tree.get_root()->children[0] == nullptr && tree.get_root()->children[1] == nullptr && tree.get_root()->children[2] == nullptr);

        verify_nodes(tree.get_root());
    }

    void test_internal_nodes() {
        // Arrange
        // Root: [10 | 20]
        // Left child: [5], middle child: [12], right child: [30]
        TwoThreeTree tree;
        for (int num : {20, 10, 30, 5, 12}) {
            tree.insert(num);
        }

        // Act
        tree.insert(10); // duplicate of internal left key should do nothing
        tree.insert(20); // duplicate of internal right key should do nothing

        // Assert
        assert(tree.get_root() != nullptr);
        assert(tree.get_root()->num_keys == 2); // make sure the root is still a 3-node
        assert(tree.get_root()->keys[0] == 10 && tree.get_root()->keys[1] == 20); // make sure the root keys are unchanged

        // make sure all three children are still 2-nodes with their original values
        assert(tree.get_root()->children[0]->num_keys == 1 && tree.get_root()->children[0]->keys[0] == 5);
        assert(tree.get_root()->children[1]->num_keys == 1 && tree.get_root()->children[1]->keys[0] == 12);
        assert(tree.get_root()->children[2]->num_keys == 1 && tree.get_root()->children[2]->keys[0] == 30);

        verify_nodes(tree.get_root());
    }
}


void test_copy_and_snip() {
    // Case 1: delete key from an internal 2-node (predecessor is in a 3-node leaf)
    {
        // Arrange
        // Root: [20], left child: [5 | 10], right child: [30]
        TwoThreeTree tree;
        for (int num : {20, 10, 30, 5}) {
            tree.insert(num);
        }

        // Act
        tree.remove(20); // replaces 20 with predecessor 10, then snips 10 from [5 | 10]

        // Assert
        assert(tree.get_root() != nullptr);
        assert(tree.get_root()->num_keys == 1); // make sure the root is still a 2-node
        assert(tree.get_root()->keys[0] == 10); // make sure 20 was overwritten with its predecessor 10
        assert(tree.get_root()->children[0]->num_keys == 1); // make sure left child downgraded to a 2-node
        assert(tree.get_root()->children[0]->keys[0] == 5); // make sure 10 was snipped from the left child
        assert(tree.get_root()->children[1]->keys[0] == 30); // make sure right child is untouched
        assert(tree.search(20) == nullptr); // make sure 20 is no longer in the tree

        verify_nodes(tree.get_root());
    }

    // Case 2: delete both keys from an internal 3-node (left key and right key)
    {
        // Arrange
        // Root: [10 | 20]
        // Left child: [2 | 5], middle child: [12 | 15], right child: [30]
        TwoThreeTree tree;
        for (int num : {20, 10, 30, 5, 12, 2, 15}) {
            tree.insert(num);
        }

        // Act 1: remove internal left key (10)
        tree.remove(10); // replaces 10 with predecessor 5, then snips 5 from [2 | 5]

        // Assert 1
        assert(tree.get_root()->num_keys == 2); // make sure root is still a 3-node
        assert(tree.get_root()->keys[0] == 5 && tree.get_root()->keys[1] == 20); // make sure 10 was replaced by 5
        assert(tree.get_root()->children[0]->num_keys == 1 && tree.get_root()->children[0]->keys[0] == 2); // make sure 5 was snipped
        assert(tree.search(10) == nullptr); // make sure 10 is no longer in the tree
        verify_nodes(tree.get_root());

        // Act 2: remove internal right key (20)
        tree.remove(20); // replaces 20 with predecessor 15, then snips 15 from [12 | 15]

        // Assert 2
        assert(tree.get_root()->num_keys == 2); // make sure root is still a 3-node
        assert(tree.get_root()->keys[0] == 5 && tree.get_root()->keys[1] == 15); // make sure 20 was replaced by 15
        assert(tree.get_root()->children[1]->num_keys == 1 && tree.get_root()->children[1]->keys[0] == 12); // make sure 15 was snipped
        assert(tree.get_root()->children[2]->keys[0] == 30); // make sure right child is untouched
        assert(tree.search(20) == nullptr); // make sure 20 is no longer in the tree
        verify_nodes(tree.get_root());
    }

    // Case 3: delete key from an internal 2-node where predecessor is a 2-node (triggers bubble-up)
    {
        // Arrange
        // Root: [20], left child: [10], right child: [30]
        TwoThreeTree tree;
        for (int num : {20, 10, 30}) {
            tree.insert(num);
        }

        // Act
        tree.remove(20); // replaces 20 with 10, snips [10] into a bubble, and fuses into [10 | 30]

        // Assert
        assert(tree.get_root() != nullptr);
        assert(tree.get_root()->num_keys == 2); // make sure the root collapsed into a 3-node
        assert(tree.get_root()->keys[0] == 10 && tree.get_root()->keys[1] == 30); // make sure the keys are 10 and 30
        assert(tree.get_root()->children[0] == nullptr && tree.get_root()->children[1] == nullptr); // make sure root is now a leaf
        assert(tree.search(20) == nullptr); // make sure 20 is no longer in the tree

        verify_nodes(tree.get_root());
    }
}


// simply can just delete from the 3-node and make it a 2-node
void test_removal_from_terminal_three_node() {
    // Case 1: remove the left key from a terminal 3-node
    {
        // Arrange
        TwoThreeTree tree;
        tree.insert(10); // root: [10]
        tree.insert(20); // root: [10 | 20]

        // Act
        tree.remove(10);

        // Assert
        assert(tree.get_root() != nullptr); // make sure the root still exists
        assert(tree.get_root()->num_keys == 1); // make sure the 3-node downgraded to a 2-node
        assert(tree.get_root()->keys[0] == 20); // make sure the right key shifted over into the first slot
        assert(tree.get_root()->keys[1] == 0 && tree.get_root()->keys[2] == 0); // make sure the old slot is cleared to 0
        assert(tree.search(10) == nullptr); // make sure 10 is no longer in the tree

        verify_nodes(tree.get_root());
    }

    // Case 2: remove the right key from a terminal 3-node
    {
        // Arrange
        TwoThreeTree tree;
        tree.insert(10); // root: [10]
        tree.insert(20); // root: [10 | 20]

        // Act
        tree.remove(20);

        // Assert
        assert(tree.get_root() != nullptr); // make sure the root still exists
        assert(tree.get_root()->num_keys == 1); // make sure the 3-node downgraded to a 2-node
        assert(tree.get_root()->keys[0] == 10); // make sure the left key remained in the first slot
        assert(tree.get_root()->keys[1] == 0 && tree.get_root()->keys[2] == 0); // make sure the old right slot is cleared to 0
        assert(tree.search(20) == nullptr); // make sure 20 is no longer in the tree

        verify_nodes(tree.get_root());
    }
}

int main() {
    test_empty_tree();
    test_one_item_lifecycle();
    test_many_items();
    test_simple_insertion();
    test_edge_inputs();

    complex_insertion::two_node_parent::test_insert_into_left_branch();
    complex_insertion::two_node_parent::test_insert_into_right_branch();

    complex_insertion::three_node_parent::test_insert_into_left_branch();
    complex_insertion::three_node_parent::test_insert_into_middle_branch();
    complex_insertion::three_node_parent::test_insert_into_right_branch();

    removal::two_node_parent::test_two_node_sibling_left_bubble();
    removal::two_node_parent::test_two_node_sibling_right_bubble();
    removal::two_node_parent::test_three_node_sibling_left_bubble();
    removal::two_node_parent::test_three_node_sibling_right_bubble();

    removal::three_node_parent::test_two_node_sibling_left_bubble();
    removal::three_node_parent::test_two_node_sibling_middle_bubble();
    removal::three_node_parent::test_two_node_sibling_right_bubble();
    removal::three_node_parent::test_three_node_sibling_left_bubble();
    removal::three_node_parent::test_three_node_left_sibling_middle_bubble();
    removal::three_node_parent::test_three_node_right_sibling_middle_bubble();
    removal::three_node_parent::test_three_node_sibling_right_bubble();


    duplicate_insertion::test_terminal_two_node();
    duplicate_insertion::test_terminal_three_node();
    duplicate_insertion::test_internal_nodes();

    test_removal_from_terminal_three_node();

    test_copy_and_snip();

    std::cout << "All 2-3 Tree tests passed!\n\n";
    return 0;
}