#include <cassert>
#include <vector>
#include <iostream>

/*
hw.cachelinesize: 128 bytes
hw.l1dcachesize: 65536 bytes / 128 = 512 cache lines
hw.l2cachesize: 4194304 bytes / 128 = 32768 cache lines
*/

struct Node {
    // 32 bytes
    Node* children[4]; // fixed size array for 4 child pointers (indexes 0, 1, 2, 3)
    // 2-node uses children[0] (left) and children[1] (right)
    // 3-node uses children[0] (left), children[1] (middle) and children[2] (right)
    
    // 12 bytes
    int keys[3]; // fixed size array for 3 integers (indexes 0, 1, 2)
    // 2-node uses only keys[0]
    // 3-node uses keys[0] and keys[1]

    // 4 bytes
    int num_keys; // 1 = 2-node, 2 = 3-node, 3 = temporary overloaded 4-node

    // (12 + 4) + 32 + (4 + 4) = 56 bytes total
    // 32 + 12 + 4 = 48 bytes total
    // reordered just to stop the compiler from wasting 8 bytes of dead padding per node

    // Constructor creates a 2-node
    Node(int k) {
        keys[0] = k;
        keys[1] = 0;
        keys[2] = 0;
        num_keys = 1;
        for (int i = 0; i < 4; ++i) {
            children[i] = nullptr;
        }
    }
};

class TwoThreeTree {
    private:
        Node* root;

        Node* search_helper(Node* current, int target) {
            if (current == nullptr) {
                return nullptr;
            }

            if (current->num_keys == 1) {
                // if the current node is a 2-node, just carry out the standard BST searching logic
                if (target < current->keys[0]) {
                    return search_helper(current->children[0], target);
                } else if (target > current->keys[0]) {
                    return search_helper(current->children[1], target);
                }
                
                return current; // if target == current->keys[0]
            } 
            
            else if (current->num_keys == 2) {
                // if the current node is a 3-node
                if (target < current->keys[0]) {
                    return search_helper(current->children[0], target);
                } else if (current->keys[0] < target && target < current->keys[1]) {
                    return search_helper(current->children[1], target);
                } else if (target > current->keys[1]) {
                    return search_helper(current->children[2], target);
                }

                // if none of the if-checks passed then the target must be one of the two keys of the 3-node
                if (target == current->keys[0] || target == current->keys[1]) {
                    return current;
                }
            }
            
            return current; // safety fall-through to satisfy -Wreturn-type
        }

        // We always attempt to insert the new key into the correct TERMINAL node
        Node* insert_helper(Node* current, int val, bool& parent_needs_to_split) {
            // empty tree base case
            if (current == nullptr) {
                parent_needs_to_split = false;

                Node* new_node = new Node(val);
                return new_node;
            }

            // reached a leaf base case
            if (current->children[0] == nullptr && current->children[1] == nullptr && current->children[2] == nullptr) {
                if (current->num_keys == 1) {
                    // the terminal node is a 2-node (Simple Insertion)
                    parent_needs_to_split = false;

                    if (val < current->keys[0]) {
                        // the new value must be inserted to the left of the 2-node
                        current->keys[1] = current->keys[0]; // move the existing key over to the right
                        current->keys[0] = val; // insert the new value into the left key
                        current->num_keys = 2; // the node became a 3-node so update to reflect
                    } else if (val > current->keys[0]) {
                        // the new value must be inserted to the right of the 2-node
                        current->keys[1] = val; // just insert the new value into the right key
                        current->num_keys = 2; // the node became a 3-node so update to reflect
                    }
                    
                    // the reason we don't update num_keys outside the two if-blocks is for the scenario in which we try to insert a duplicate key.
                    // if a duplicate key is trying to be inserted, this implementation just ignores it and doesn't do anything to the tree.
                    // so we should ONLY update that variable when the structure of the tree actually changes.
                    
                    return current; // pass the new 3-node back up tp the parent's call frame to reconfirm
                } 
                else if (current->num_keys == 2) {
                    // the terminal node is a 3-node (Complex Insertion)
                    // this will result in a temporary 4-node which we must fix
                    parent_needs_to_split = true;
                    
                    if (val == current->keys[0] || val == current->keys[1]) {
                        // if the value to be inserted is a duplicate, we just do nothing
                        parent_needs_to_split = false;
                        return current;
                    } else if (val < current->keys[0]) {
                        // insert val into the left slot
                        current->keys[2] = current->keys[1]; // move the key on the right to the right-most slot
                        current->keys[1] = current->keys[0]; // move the key on the left to the middle slot
                        current->keys[0] = val;
                        current->num_keys = 3; // the node became a 4-node so update to reflect
                    } else if (current->keys[0] < val && val < current->keys[1]) {
                        // insert val into the middle slot
                        current->keys[2] = current->keys[1]; // move the key on the right to the right-most slot
                        current->keys[1] = val;
                        current->num_keys = 3; // the node became a 4-node so update to reflect
                    } else if (val > current->keys[1]) {
                        // insert val into the right slot
                        current->keys[2] = val;
                        current->num_keys = 3; // the node became a 4-node so update to reflect
                    }

                    // but now we have an illegal 4-node
                    
                    // construct a 2-node to be promoted whose key is the middle key 
                    // it's two children will be the two keys on either side
                    Node* promoted_node = new Node(current->keys[1]); // holds the middle key
                    Node* left_node = new Node(current->keys[0]); // holds the left key
                    Node* right_node = new Node(current->keys[2]); // holds the right key
                    promoted_node->children[0] = left_node;
                    promoted_node->children[1] = right_node;

                    delete current;

                    return promoted_node;
                }
            }

            if (current->num_keys == 1) {
                // if the current node is a 2-node
                // this "current" is the parent of a leaf node
                if (val < current->keys[0]) {
                    bool complex_insertion = false; // assume that we won't need to do any splitting after the insert
                    
                    Node* promoted_node = insert_helper(current->children[0], val, complex_insertion); // left-child of a 2-node
                    
                    if (!complex_insertion) {
                        // normal return, nothing split
                        current->children[0] = promoted_node;
                        return current;
                    } else {
                        current->keys[1] = current->keys[0]; // move the current key to the right
                        current->keys[0] = promoted_node->keys[0]; // insert the new promoted middle key in the left slot

                        current->children[2] = current->children[1]; // move the current right node to the right-most node
                        current->children[1] = promoted_node->children[1]; // move the right child of the promoted node to the middle node of the new 3-node parent 
                        current->children[0] = promoted_node->children[0]; // promototed node's left child becomes the left child of the new parent 3-node

                        current->num_keys = 2;
                        delete promoted_node;
                    }
                } else if (val > current->keys[0]) {
                    bool complex_insertion = false; // assume that we won't need to do any splitting after the insert
                    
                    Node* promoted_node = insert_helper(current->children[1], val, complex_insertion); // right-child of a 2-node

                    if (!complex_insertion) {
                        // normal return, nothing split
                        current->children[1] = promoted_node;
                        return current;
                    } else {
                        current->keys[1] = promoted_node->keys[0]; // insert the new promoted middle key in the right slot of the new parent 3-node

                        current->children[1] = promoted_node->children[0]; // move the left child of the promoted node to the middle node of the new 3-node parent 
                        current->children[2] = promoted_node->children[1]; // promototed node's right child becomes the left child of the new parent 3-node
                        
                        current->num_keys = 2;
                        delete promoted_node;
                    }
                }
                
                return current; // this is here for when val == current->keys[0] (duplicate key insertion), we should do absolutely nothing and just return the current node
            } 
            else if (current->num_keys == 2) {
                // if the current node is a 3-node
                // this "current" is the parent of a leaf node
                if (val == current->keys[0] || val == current->keys[1]) {
                    // we must add this check to ensure that a duplicate key insertion doesn't accidentally mean that we do an unecessary split
                    parent_needs_to_split = false;
                    return current;
                } else if (val < current->keys[0]) {
                    bool complex_insertion = false; // assume that we won't need to do any splitting after the insert

                    // current->children[0]
                    Node* promoted_node = insert_helper(current->children[0], val, complex_insertion); // left-child of a 3-node
                    
                    if (!complex_insertion) {
                        // normal return, nothing split
                        current->children[0] = promoted_node;
                        return current;
                    } else {
                        current->keys[2] = current->keys[1]; // move the current right key to the right-most slot
                        current->keys[1] = current->keys[0]; // move the current left key to the middle slot
                        current->keys[0] = promoted_node->keys[0]; // insert the new key in the left-most slot

                        current->children[3] = current->children[2]; // current child 2 goes to child 3
                        current->children[2] = current->children[1]; // current child 1 goes to child 2
                        current->children[1] = promoted_node->children[1]; // current child 1 becomes promoted node right child 
                        current->children[0] = promoted_node->children[0]; // current child 0 becomes promoted node left child

                        delete promoted_node;
                    }
                } else if (current->keys[0] < val && val < current->keys[1]) {
                    bool complex_insertion = false; // assume that we won't need to do any splitting after the insert

                    // current->children[1]
                    Node* promoted_node = insert_helper(current->children[1], val, complex_insertion); // middle-child of a 3-node

                    if (!complex_insertion) {
                        // normal return, nothing split
                        current->children[1] = promoted_node;
                        return current;
                    } else {
                        current->keys[2] = current->keys[1]; // move the current right key to the right-most slot
                        current->keys[1] = promoted_node->keys[0]; // insert the new key in the middle slot

                        current->children[3] = current->children[2]; // current child 2 goes to child 3
                        current->children[2] = promoted_node->children[1]; // current child 2 becomes promoted node right child
                        current->children[1] = promoted_node->children[0]; // current child 1 becomes promoted node left child

                        delete promoted_node;
                    }
                } else if (val > current->keys[1]) {
                    bool complex_insertion = false; // assume that we won't need to do any splitting after the insert

                    // current->children[2]
                    Node* promoted_node = insert_helper(current->children[2], val, complex_insertion); // right-child of a 3-node

                    if (!complex_insertion) {
                        // normal return, nothing split
                        current->children[2] = promoted_node;
                        return current;
                    } else {
                        current->keys[2] = promoted_node->keys[0]; // insert the new key in the right-most slot

                        current->children[3] = promoted_node->children[1]; // current child 3 becomes promoted node right child
                        current->children[2] = promoted_node->children[0]; // current child 2 becomes promoted node left child

                        delete promoted_node;
                    }
                }
                parent_needs_to_split = true;
                current->num_keys = 3;

                // but now the parent node "current" is an illegal 4-node which we MUST NOT return 
                // so split it again and return the promoted parent node
                Node* promoted_parent_node = new Node(current->keys[1]); // holds the middle key which is pushed up to the grandparent
                
                Node* left_node = new Node(current->keys[0]); // holds the left key
                left_node->children[0] = current->children[0];
                left_node->children[1] = current->children[1];

                Node* right_node = new Node(current->keys[2]); // holds the right key
                right_node->children[0] = current->children[2];
                right_node->children[1] = current->children[3];
                
                promoted_parent_node->children[0] = left_node;
                promoted_parent_node->children[1] = right_node;
                
                delete current;
                return promoted_parent_node;
            }

            return current;
        }

        Node* max_node(Node* current) {
            if (current == nullptr) {
                return nullptr;
            } 
            
            while (current->children[1] != nullptr || current->children[2] != nullptr) {
                if (current->num_keys == 1) {
                    current = current->children[1];
                } else if (current->num_keys == 2) {
                    current = current->children[2];
                }
            }
    
            return current;
        }
        
        // this method is called when the node to delete is an internal node
        // so we have to find its predecessor node, copy the predecessor value into the internal node
        // and then delete the predecessor node we copied from
        void copy_and_snip(Node* current, int key_index) {
            Node* predecessor_node = max_node(current->children[key_index]);
                    
            int predecessor_value = 0;
            // what if the predecessor node is 3-node with 2 keys? 
            // we must select the larger of the two keys
            if (predecessor_node->num_keys == 2) {
                predecessor_value = predecessor_node->keys[1];
            } else {
                predecessor_value = predecessor_node->keys[0];
            }

            current->keys[key_index] = predecessor_value; // replace the node to delete with the value
            current->children[key_index] = remove_helper(current->children[key_index], predecessor_value); // now we must delete the terminal predecessor node we copied from
        }

        // If we are deleting an internal key, we first swap it with its predecessor to ensure we are always deleting from a TERMINAL node
        Node* remove_helper(Node* current, int target) {
            // Base case for when the target isn't in the tree
            if (current == nullptr) {
                return nullptr;
            }

            // reached a leaf base case
            if (current->children[0] == nullptr && current->children[1] == nullptr && current->children[2] == nullptr) {
                // if the terminal node is a 3-node (2 keys), we can just delete the key.
                // it becomes a 2-node (1-key) and we're done
                if (current->num_keys == 2) {
                    if (target == current->keys[0]) {
                        current->keys[0] = current->keys[1];
                        current->keys[1] = 0;
                        current->num_keys = 1;
                    } else if (target == current->keys[1]) {
                        current->keys[1] = 0;
                        current->num_keys = 1;
                    }

                    return current; // if target matches neither, then it wasn't in the tree so we do nothing
                }
                else if (current->num_keys == 1) {
                    // the terminal node is a 2-node (1 keys)
                    // deleting it's only key will create a bubble
                    if (target == current->keys[0]) {
                        current->keys[0] = 0;
                        current->num_keys = 0; // mark this node as an empty bubble
                        return current;
                    }

                    return current; // if the target wasn't the only key in the 2-node, then it wasn't in the tree so we do nothing
                }
            }

            if (current->num_keys == 1) {
                // if the current node is a 2-node
                // this "current" is the parent of a leaf node
                if (target < current->keys[0]) {
                    current->children[0] = remove_helper(current->children[0], target); // left-child of a 2-node
                } else if (target > current->keys[0]) {
                    current->children[1] = remove_helper(current->children[1], target); // right-child of a 2-node
                } else if (target == current->keys[0]) {
                    // if the target is an internal node, we have to swap it with a terminal node (its predecessor)
                    // and then delete the predecessor terminal node we copied from
                    copy_and_snip(current, 0); // key_index is 0 because we find the max of the left branch for a 2-node
                }
            } 
            else if (current->num_keys == 2) {
                // if the current node is a 3-node
                // this "current" is the parent of a leaf node
                if (target < current->keys[0]) {
                    current->children[0] = remove_helper(current->children[0], target); // left-child of a 3-node
                } else if (current->keys[0] < target && target < current->keys[1]) {
                    current->children[1] = remove_helper(current->children[1], target); // middle-child of a 3-node
                } else if (target > current->keys[1]) {
                    current->children[2] = remove_helper(current->children[2], target); // right-child of a 3-node
                } else if (target == current->keys[0]) {
                    // if the target is an internal node, we have to swap it with a terminal node (its predecessor)
                    // and then delete the predecessor terminal node we copied from
                    copy_and_snip(current, 0); // key_index is 0 because the target key is on the left side of the 3-node's keys, so we find the max of the left branch
                } else if (target == current->keys[1]) {
                    // if the target is an internal node, we have to swap it with a terminal node (its predecessor)
                    // and then delete the predecessor terminal node we copied from
                    copy_and_snip(current, 1); // key_index is 1 because the target key is on the right side of the 3-node's keys, so we find the max of the right branch
                }
            }

            // once we reach here:

            // either copy_and_snip() did some work (whatever it was)
            // it may have resulted in a bubble or it may not have
            
            // or root itself was a leaf and we instantly entered the "leaf base case" section
            // again, it may have resulted in a bubble or it may not have

            // we need to check 
            // this is where the 4 Bubble-Up Resolution Cases are

            // first what is the parent? a 2-node or a 3-node? 
            if (current->num_keys == 1) {
                // parent is a 2-node
                Node* left_child = current->children[0];
                Node* right_child = current->children[1];
                
                // which side is the bubble on? left side or the right side? this will dictate which way we rotate
                if (left_child->num_keys == 0) {
                    // bubble is on the left
                    // left-child is the bubble and right-child is the sibling
                    Node* bubble = left_child;
                    Node* sibling = right_child;
                    
                    // is the (right)-sibling a 2-node or a 3-node?
                    if (sibling->num_keys == 1) {
                        // (right)-sibling is a 2-node so CASE 1
                        sibling->keys[1] = sibling->keys[0]; // make space for the parent key to drop down into the sibling (which will become a 3-node with 2 keys)
                        sibling->keys[0] = current->keys[0]; // drop the parent's key down into the sibling
                        sibling->num_keys = 2; // the sibling is now a valid 3-node

                        sibling->children[2] = sibling->children[1];
                        sibling->children[1] = sibling->children[0];
                        sibling->children[0] = bubble->children[0];

                        delete bubble; // the bubble is now gone because it moved up one level
                        
                        // so current (the parent) itself is now empty and it's the bubble, reflect that
                        current->keys[0] = 0;
                        current->num_keys = 0;
                        current->children[0] = sibling;
                        current->children[1] = nullptr; 

                    } else if (sibling->num_keys == 2) {
                        // (right)-sibling is a 3-node so CASE 2
                        current->keys[1] = sibling->keys[0]; // push the right-sibling's left key up to the parent's right key
                        sibling->num_keys = 1;
                        current->num_keys = 2;
                        sibling->keys[0] = sibling->keys[1]; // sibling's left-key just got promoted so shift the right-key into that slot to overwrite the promoted key
                        sibling->keys[1] = 0; // right-sibling is now a 2-node with 1 key

                        bubble->keys[0] = current->keys[0]; // drop the parent's original key down into the bubble
                        bubble->num_keys = 1;
                        current->num_keys = 1;
                        current->keys[0] = current->keys[1]; // parent's (origianl) left-key moved down into the bubble so shift the right-key into that slot
                        current->keys[1] = 0; // parent is now a 2-node with 1 key
                        
                        // shift all the children one space to the left to maintain the invariant
                        bubble->children[1] = sibling->children[0];
                        sibling->children[0] = sibling->children[1];
                        sibling->children[1] = sibling->children[2];
                        sibling->children[2] = nullptr;
                    }
                } else if (right_child->num_keys == 0) {
                    // bubble is on the right
                    // right-child is the bubble and left-child is the sibling
                    Node* bubble = right_child;
                    Node* sibling = left_child;

                    // is the (left)-sibling a 2-node or a 3-node?
                    if (sibling->num_keys == 1) {
                        // (left)-sibling is a 2-node so CASE 1
                        sibling->keys[1] = current->keys[0]; // drop the parent's key down into the sibling
                        sibling->num_keys = 2; // the sibling is now a valid 3-node

                        sibling->children[2] = bubble->children[0];

                        delete bubble; // the bubble is now gone because it moved up one level
                        
                        // so current (the parent) itself is now empty and it's the bubble, reflect that
                        current->keys[0] = 0;
                        current->num_keys = 0;
                        current->children[0] = sibling;
                        current->children[1] = nullptr; 

                    } else if (sibling->num_keys == 2) {
                        // TODO: (left)-sibling is a 3-node so CASE 2
                        current->keys[1] = current->keys[0]; // make space for the promoted key
                        current->keys[0] = sibling->keys[1]; // push the left-sibling's right key up to the parent's left key
                        current->num_keys = 2;
                        
                        sibling->keys[1] = 0; // sibling's right-key just got promoted so overwrite the promoted key
                        sibling->num_keys = 1;

                        // bubble->keys[1] = bubble->keys[0]; // no need to make space for the parents original key to come down because the bubble has no keys anwyay, bubble->keys[0] = 0
                        bubble->keys[0] = current->keys[1]; // drop the parent's original key down into the bubble
                        bubble->num_keys = 1;
                    
                        current->keys[1] = 0; // parent's (origianl) right-key moved down into the bubble so so overwrite the key that moved down
                        current->num_keys = 1;

                        // shift all the children one space to the right to maintain the invariant
                        bubble->children[1] = bubble->children[0];
                        bubble->children[0] = sibling->children[2];
                        sibling->children[2] = nullptr;
                    }
                }
            } 
            else if (current->num_keys == 2) {
                // parent is a 3-node
                Node* left_child = current->children[0];
                Node* middle_child = current->children[1];
                Node* right_child = current->children[2];

                // where is the bubble? left side, in the middle or the right side? this will dictate which way we rotate
                if (left_child->num_keys == 0) {
                    // bubble is on the left
                    // left-child is the bubble, middle-child is the adjacent sibling
                    Node* bubble = left_child;
                    Node* right_sibling = middle_child;
                    
                    // is the (middle-right) sibling a 2-node or a 3-node?
                    if (right_sibling->num_keys == 1) {
                        // (middle-right) sibling is a 2-node so CASE 3
                        
                        bubble->keys[0] = current->keys[0]; // drop the parent's left key into the bubble's left slot
                        current->keys[0] = current->keys[1]; // move the parent's right key into the left slot and overwrite the right slot
                        current->keys[1] = 0;
                        bubble->num_keys = 1;
                        current->num_keys = 1;
                        
                        bubble->keys[1] = right_sibling->keys[0]; // move the sibling's key into the right slot of the bubble
                        right_sibling->num_keys = 0;
                        bubble->num_keys = 2;
                        
                        bubble->children[1] = right_sibling->children[0]; // bubble's middle child is sibling's left child
                        bubble->children[2] = right_sibling->children[1]; // bubble's right child is sibling's right child
                        
                        delete right_sibling;

                        current->children[1] = current->children[2]; // parent's middle child is now gone so move the right-most child into the middle slot which is now the 2-node parent's right child
                        current->children[2] = nullptr; // overwrite the right-most child pointer of the parent to nullptr
                    } else if (right_sibling->num_keys == 2) {
                        // (middle-right) sibling is a 3-node so CASE 4

                        current->keys[2] = current->keys[1]; // make space in the parent for the sibling's key so move the right key to the right-most slot
                        current->keys[1] = right_sibling->keys[0]; // push the sibling's left key into the middle slot of the parent
                        right_sibling->keys[0] = right_sibling->keys[1]; // move the sibling's right key into the first slot and overwrite the right slot with 0
                        right_sibling->keys[1] = 0;
                        current->num_keys = 3;
                        right_sibling->num_keys = 1;

                        bubble->keys[0] = current->keys[0]; // drop the parent's left-most key into the bubble's left slot
                        current->keys[0] = current->keys[1]; // move both of the parent's keys left by one slot and overwrite the right-most slot
                        current->keys[1] = current->keys[2];
                        current->keys[2] = 0;
                        current->num_keys = 2;
                        bubble->num_keys = 1;

                        bubble->children[1] = right_sibling->children[0]; // bubble's right child is sibling's left child
                        right_sibling->children[0] = right_sibling->children[1]; // move the sibling's middle child to the left child
                        right_sibling->children[1] = right_sibling->children[2]; // move the sibling's right child to the middle child
                        right_sibling->children[2] = nullptr; // overwrite the sibling's right-most child to nullptr
                    }

                } else if (middle_child->num_keys == 0) {
                    // bubble is in the middle
                    // middle-child is the bubble, and has BOTH left_child and right_child as siblings!
                    Node* bubble = middle_child;
                    
                    // borrowing from a sibling is most efficient so let's check if either of the siblings can spare a key
                    // i.e. are they 3-nodes? if so, we'll perform case 4 on either the left or right sibling (from the middle child's perspective)

                    // if neither of the siblings can donate a key, i.e. they're both 2-nodes with only one key
                    // we'll just perform case 3 with the left sibling
                    
                    if (left_child->num_keys == 2) {
                        // left-sibling is a 3-node so CASE 4
                        Node* left_sibling = left_child;

                        current->keys[2] = current->keys[1]; // make space in the parent for the sibling's key so move the right key to the right-most slot
                        current->keys[1] = current->keys[0]; // move the parent's left key into the middle slot
                        current->keys[0] = left_sibling->keys[1]; // push the sibling's right key into the left slot of the parent
                        left_sibling->keys[1] = 0; // overwrite the sibling's right slot with 0
                        current->num_keys = 3;
                        left_sibling->num_keys = 1;

                        bubble->keys[0] = current->keys[1]; // drop the parent's original left key into the bubble's left slot
                        current->keys[1] = current->keys[2]; // move the parent's right key back into the second slot and overwrite the right-most slot
                        current->keys[2] = 0;
                        current->num_keys = 2;
                        bubble->num_keys = 1;

                        bubble->children[1] = bubble->children[0]; // shift bubble's surviving child right to make space on the left
                        bubble->children[0] = left_sibling->children[2]; // bubble's left child is sibling's right child
                        left_sibling->children[2] = nullptr; // overwrite the sibling's right-most child to nullptr
                    } else if (right_child->num_keys == 2) {
                        // right-sibling is a 3-node so CASE 4
                        Node* right_sibling = right_child;

                        current->keys[2] = right_sibling->keys[0]; // push the sibling's left key into the right-most slot of the parent (already empty, so no shifting needed)
                        right_sibling->keys[0] = right_sibling->keys[1]; // move the sibling's right key into the first slot and overwrite the right slot with 0
                        right_sibling->keys[1] = 0;
                        current->num_keys = 3;
                        right_sibling->num_keys = 1;

                        bubble->keys[0] = current->keys[1]; // drop the parent's original right key into the bubble's left slot
                        current->keys[1] = current->keys[2]; // move the promoted key left into the parent's right slot and overwrite the right-most slot
                        current->keys[2] = 0;
                        current->num_keys = 2;
                        bubble->num_keys = 1;

                        bubble->children[1] = right_sibling->children[0]; // bubble's right child is sibling's left child
                        right_sibling->children[0] = right_sibling->children[1]; // move the sibling's middle child to the left child
                        right_sibling->children[1] = right_sibling->children[2]; // move the sibling's right child to the middle child
                        right_sibling->children[2] = nullptr; // overwrite the sibling's right-most child to nullptr
                    } else {
                        // both siblings are 2-nodes so CASE 3
                        Node* left_sibling = left_child;
                        
                        left_sibling->keys[1] = current->keys[0]; // drop the parent's left key into the left-sibling's right slot
                        current->keys[0] = current->keys[1]; // move the parent's right key into the left slot and overwrite the right slot
                        current->keys[1] = 0;
                        current->num_keys = 1;
                        left_sibling->num_keys = 2;

                        left_sibling->children[2] = bubble->children[0]; // left-sibling's right child is bubble's surviving child

                        delete bubble; // bubble is now absorbed into left_sibling

                        current->children[1] = current->children[2]; // parent's middle child is now gone so move the right-most child into the middle slot which is now the 2-node parent's right child
                        current->children[2] = nullptr; // overwrite the right-most child pointer of the parent to nullptr
                    }

                } else if (right_child->num_keys == 0) {
                    // bubble is on the right
                    // right-child is the bubble, middle-child is the adjacent sibling
                    Node* bubble = right_child;
                    Node* left_sibling = middle_child;

                    // is the (middle-left) sibling a 2-node or a 3-node?
                    if (left_sibling->num_keys == 1) {
                        // (middle-left) sibling is a 2-node so CASE 3

                        left_sibling->keys[1] = current->keys[1]; // drop the parent's right key into the sibling's right slot
                        current->keys[1] = 0; // overwrite the parent's right slot since it moved down
                        current->num_keys = 1;
                        left_sibling->num_keys = 2;

                        left_sibling->children[2] = bubble->children[0]; // sibling's right child is bubble's surviving child

                        delete bubble; // bubble is now absorbed into left_sibling

                        current->children[2] = nullptr; // overwrite the right-most child pointer of the parent to nullptr
                    } else if (left_sibling->num_keys == 2) {
                        // (middle-left) sibling is a 3-node so CASE 4

                        current->keys[2] = left_sibling->keys[1]; // push the sibling's right key into the right-most slot of the parent (already empty, so no shifting needed)
                        left_sibling->keys[1] = 0; // overwrite the sibling's right slot with 0
                        current->num_keys = 3;
                        left_sibling->num_keys = 1;

                        bubble->keys[0] = current->keys[1]; // drop the parent's original right key into the bubble's left slot
                        current->keys[1] = current->keys[2]; // move the promoted key left into the parent's right slot and overwrite the right-most slot
                        current->keys[2] = 0;
                        current->num_keys = 2;
                        bubble->num_keys = 1;

                        bubble->children[1] = bubble->children[0]; // shift bubble's surviving child right to make space on the left
                        bubble->children[0] = left_sibling->children[2]; // bubble's left child is sibling's right child
                        left_sibling->children[2] = nullptr; // overwrite the sibling's right-most child to nullptr
                    }
                }
            }

            return current; // just to satisfy the warning 
        }

        void inorder_helper(Node* node) {
            if (node == nullptr) {
                return;
            }
            
            if (node->num_keys == 1) {
                inorder_helper(node->children[0]);
                std::cout << node->keys[0] << " ";
                inorder_helper(node->children[1]);
            } else if (node->num_keys == 2) {
                inorder_helper(node->children[0]);
                std::cout << node->keys[0] << " ";
                inorder_helper(node->children[1]);
                std::cout << node->keys[1] << " ";
                inorder_helper(node->children[2]);
            }
            
        }

    public:
        TwoThreeTree() {
            root = nullptr;
        }

        Node* search(int key) {
            return search_helper(root, key);
        }

        void insert(int val) {
            bool complex_insertion = false;
            root = insert_helper(root, val, complex_insertion);
        }

        void remove(int target) {
            // if there is no tree at all and we try to remove something, just don't even call the remove_helper function - there's no point
            if (root == nullptr) {
                return;
            }

            root = remove_helper(root, target);

            // If a Case 1 bubble reached the root, then the root of a tree will be a bubble
            // so we just assign the bubble's only child as the root in this case
            if (root->num_keys == 0) {
                Node* old_root = root; // will hold the bubble root
                root = root->children[0]; // assign the bubble's child as the new root
                delete old_root; // remove the bubble root from memory
            }
        }

        void inorder_print() {
            inorder_helper(root);
        }

        Node* get_root() {
            return root;
        }
};


int main() {
    // 1. Empty tree, single-node drain, and zero/negative keys
    // (Verifies 0 is never confused with an "empty" slot cleared to 0)
    {
        TwoThreeTree t;
        t.remove(42); // remove on empty tree
        assert(t.get_root() == nullptr);

        t.insert(0);
        t.remove(99); // miss on 1-node tree
        assert(t.get_root() != nullptr && t.get_root()->keys[0] == 0);

        t.remove(0); // root bubble -> collapses back to nullptr
        assert(t.get_root() == nullptr && t.search(0) == nullptr);

        t.insert(-10);
        t.insert(0);
        t.insert(-20); // splits into root [-10] with children [-20] and [0]
        t.remove(-20); // Case 1 root collapse into [-10 | 0]
        assert(t.get_root()->num_keys == 2);
        assert(t.get_root()->keys[0] == -10 && t.get_root()->keys[1] == 0);

        t.remove(-10);
        t.remove(0);
        assert(t.get_root() == nullptr);
    }

    // 2. Duplicate keys across leaf, internal, and root positions
    // (Verifies duplicates are rejected so a single remove() erases the key completely)
    {
        TwoThreeTree t;
        for (int v : {10, 5, 20, 10, 5, 20}) {
            t.insert(v);
        }
        t.remove(10);
        assert(t.search(10) == nullptr);
        t.remove(5);
        assert(t.search(5) == nullptr);
        t.remove(20);
        assert(t.search(20) == nullptr && t.get_root() == nullptr);
    }

    // 3. Double Case 1 cascade to root (height reduction) + middle-child Case 4 & Case 3
    {
        TwoThreeTree t;
        // Sorted 7-key insert builds a 3-level tree composed purely of 2-nodes:
        // Root: [40], Level 1: [20], [60], Leaves: [10], [30], [50], [70]
        for (int v : {10, 20, 30, 40, 50, 60, 70}) {
            t.insert(v);
        }
        assert(t.get_root()->num_keys == 1 && t.get_root()->keys[0] == 40);

        // Triggers Case 1 at leaf [10] -> Case 1 at [20] -> root [40] collapses!
        // New root: [40 | 60] with children [20 | 30], [50], [70]
        t.remove(10);
        assert(t.get_root()->num_keys == 2);
        assert(t.get_root()->keys[0] == 40 && t.get_root()->keys[1] == 60);
        assert(t.get_root()->children[0]->num_keys == 2);

        // Middle child [50] becomes a bubble; left sibling [20 | 30] is a 3-node -> Case 4 (rotate right)
        // New root: [30 | 60] with children [20], [40], [70]
        t.remove(50);
        assert(t.get_root()->keys[0] == 30 && t.get_root()->keys[1] == 60);
        assert(t.get_root()->children[1]->keys[0] == 40);

        // Middle child [40] becomes a bubble; BOTH outer siblings are 2-nodes -> Case 3 (fuse left)
        // New root: [60] with children [20 | 30] and [70]
        t.remove(40);
        assert(t.get_root()->num_keys == 1 && t.get_root()->keys[0] == 60);
        assert(t.get_root()->children[0]->num_keys == 2);
        assert(t.get_root()->children[1]->keys[0] == 70);
    }

    // 4. Repeated root deletion drain (forces copy_and_snip + all 4 repair cases down to empty)
    {
        TwoThreeTree t;
        for (int i = 1; i <= 15; ++i) {
            t.insert(i);
        }

        int removed_count = 0;
        while (t.get_root() != nullptr) {
            int root_key = t.get_root()->keys[0];
            t.remove(root_key);
            assert(t.search(root_key) == nullptr);
            ++removed_count;
        }
        assert(removed_count == 15);
    }

    std::cout << "All edge-case assertions passed!\n\n";
    return 0;
}