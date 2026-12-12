#include <cassert>
#include <vector>
#include <iostream>

/*
hw.cachelinesize: 128 bytes
hw.l1dcachesize: 65536 bytes / 128 = 512 cache lines
hw.l2cachesize: 4194304 bytes / 128 = 32768 cache lines
*/

// node for a singly linked list
struct Node {
    Node* next; // 8 bytes
    int key;    // 4 bytes
    int value;  // 4 bytes

    // total = 16 bytes

    Node(int k, int v) {
        key = k;
        value = v;
        next = nullptr;
    }
};


class HashTableSC {
    private:
        std::vector<Node*> buckets;
        int n; // number of keys inside the array
        int N; // maximum number of bins in the array
        double c = 1.0; // the constant factor by which n/N must always grow by

        // some murmur hash function from the lecture idek
        int hash(int key) {
            unsigned int h = key;
            h ^= h >> 16;
            h *= 0x85ebca6b;
            h ^= h >> 13;
            h *= 0xc2b2ae35;
            h ^= h >> 16;
            return h & (N - 1);
        }

        void rehash() {
            std::vector<Node*> old_buckets = buckets; // store the old hash table because we're about to clear everything and make it bigger
            int old_N = N;
            
            // Double N and reset buckets to N empty slots
            N = N * 2;
            buckets.clear();
            buckets.resize(N, nullptr);
            
            // Loop over the buckets in the old chain
            for (int i = 0; i < old_N; ++i) {
                Node*& old_head = old_buckets.at(i); // this "head" holds a reference to the master head pointer inside the bucket
                Node* temp = old_head; // use this temp variable to move to the first node and through the chain
                
                // Walk every chain in each bucket and move each node into the new bucket
                while (temp != nullptr) {
                    int new_index = hash(temp->key); // recalculate the index of this node in this chain for inserting into the new array
                    Node*& new_head = buckets.at(new_index); // store a reference to the head of the new bucket to which this node will be moved to
                    
                    Node* next_node = temp->next; // save the next node in the chain because we're going to first rewrite this node's "next" pointer
                    
                    // the node is still in the old array, but we overwrite its next pointer
                    // the only link to the next node in this bin's chain is gone without first saving it before
                    temp->next = new_head;

                    new_head = temp; // actually move the node to the new array now

                    temp = next_node; // move to the next node in the old chain
                }
            }
        }

    public:
        HashTableSC() {
            // cache line = 128 bytes
            // Pointer to a Node object = 8 bytes
            // Buckets array holds only one pointer to the head of the linked list in each bin.
            // So how many bins fit inside one cache line.
            // cache line size / sizeof(pointer) = 128 / 8 = 16 pointers
            N = 16; 
            n = 0;
            buckets.resize(N, nullptr);
        }

        // Returns the value of the key if found or -1 if not
        int search(int key) {
            int index = hash(key); // we've found the index that this key should be at
            Node*& head = buckets.at(index); // this "head" holds a reference to the master head pointer inside the bucket
            Node* temp = head; // use this temp variable to move to the first node and through the chain

            // walk the chain and check each key if it matches the one we're looking for
            while (temp != nullptr) {
                if (temp->key == key) {
                    return temp->value;
                }

                temp = temp->next;
            }

            return -1; // the key wasn't found
        }

        // Update the value of the key if the key is a duplicate, if not then we're inserting a brand new key, so attach it to the chain
        void insert(int key, int value) {
            int index = hash(key); // we've found the index that this key should be at
            Node*& head = buckets.at(index); // this "head" holds a reference to the master head pointer inside the bucket
            Node* temp = head; // use this temp variable to move to the first node and through the chain

            // walk the chain and check each key, if it matches then we have to update the value with the new value
            while (temp != nullptr) {
                if (temp->key == key) {
                    temp->value = value;
                    return;
                }

                temp = temp->next;
            }

            // the key wasn't in the chain, temp will equal nullptr, so we insert at head
            // this also handles the case for if the chain at this bin is empty
            Node* new_node = new Node(key, value);
            new_node->next = head; // if the chain was empty, then buckets.at(index) = nullptr, so the next pointer of the new node will be nullptr, it works pretty cleanly
            head = new_node;
            n++;

            // Check load factor right after adding a new node
            if ((double)n / N > c) {
                rehash();
            }
        }

        bool remove(int key) {
            int index = hash(key); // we've found the index that this key should be at
            Node*& head = buckets.at(index); // this "head" holds a reference to the master head pointer inside the bucket
            Node* temp = head; // use this temp variable to move to the first node and through the chain
            Node* prev = nullptr;

            // walk the chain and check each key
            while (temp != nullptr) {
                // if we enter the while loop then we must be in the 1 or many case
                if (temp->key == key) {
                    // we've found the key, is it the first/last/middle? we can use the prev pointer to find out
                    if (prev == nullptr) {
                        // this means the node is first in the chain
                        head = temp->next; // make the head pointer point to that node
                    } else {
                        prev->next = temp->next;
                    }
                    
                    delete temp;
                    n--;
                    return true;
                }

                prev = temp;
                temp = temp->next;
            }
            
            return false; // key wasn't found
        }
};

int main() {
    HashTableSC ht;

    // 1. Edge Case: Empty table (0 elements)
    assert(ht.search(42) == -1);
    assert(ht.remove(42) == false);

    // 2. Average Case: Basic inserts and lookups
    ht.insert(1, 100);
    ht.insert(5, 500);
    ht.insert(12, 1200);
    assert(ht.search(1) == 100);
    assert(ht.search(5) == 500);
    assert(ht.search(12) == 1200);
    assert(ht.search(99) == -1); // missing key

    // 3. Edge Case: Duplicate key updates value without leaving a stale node behind
    ht.insert(5, 555);
    assert(ht.search(5) == 555);
    assert(ht.remove(5) == true);
    assert(ht.search(5) == -1);  // must be gone, not falling back to 500
    assert(ht.remove(5) == false); // removing again must fail cleanly

    // 4. Edge Case: Forced collisions & chain removal (First, Last, Middle)
    // With N = 16 and key & (N - 1), keys 2, 18, and 34 all land in bin 2.
    // Since insert prepends at head, chain order is: 34 (head) -> 18 (middle) -> 2 (tail)
    ht.insert(2, 20);
    ht.insert(18, 180);
    ht.insert(34, 340);

    // Remove from non-empty chain when key doesn't exist (50 also hashes to bin 2)
    assert(ht.remove(50) == false);

    // Remove MIDDLE node (18)
    assert(ht.remove(18) == true);
    assert(ht.search(18) == -1);
    assert(ht.search(34) == 340);
    assert(ht.search(2) == 20);

    // Remove HEAD node (34)
    assert(ht.remove(34) == true);
    assert(ht.search(34) == -1);
    assert(ht.search(2) == 20);

    // Remove TAIL / last remaining node (2), leaving bin 2 empty again
    assert(ht.remove(2) == true);
    assert(ht.search(2) == -1);

    // Re-insert into a previously emptied bin
    ht.insert(2, 222);
    assert(ht.search(2) == 222);

    // 5. Edge Case: Zero and negative keys
    ht.insert(0, 10);
    ht.insert(-7, 70);
    assert(ht.search(0) == 10);
    assert(ht.search(-7) == 70);
    assert(ht.remove(-7) == true);
    assert(ht.search(-7) == -1);

    // 6. Average & Stress Case: Dynamic rehashing (triggers 16 -> 32 -> 64)
    // Inserting 40 keys crosses n/N > 1.0 twice
    for (int k = 100; k < 140; ++k) {
        ht.insert(k, k * 10);
    }

    // Verify all 40 post-rehash keys and earlier surviving keys are intact
    for (int k = 100; k < 140; ++k) {
        assert(ht.search(k) == k * 10);
    }
    assert(ht.search(1) == 100);
    assert(ht.search(12) == 1200);
    assert(ht.search(2) == 222);
    assert(ht.search(0) == 10);

    // Delete half of the rehashed keys and verify the remaining half still resolve
    for (int k = 100; k < 120; ++k) {
        assert(ht.remove(k) == true);
        assert(ht.search(k) == -1);
    }
    for (int k = 120; k < 140; ++k) {
        assert(ht.search(k) == k * 10);
    }

    std::cout << "All HashTableSC tests passed!\n";
    return 0;
}