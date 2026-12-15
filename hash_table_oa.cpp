#include <cassert>
#include <vector>
#include <iostream>

struct Slot {
    int key; // 4 bytes
    int value; // 4 bytes

    // this boolean will be used as our sentinel value
    bool occupied = false; // 1 byte + 3 bytes padding

    // total = 12 bytes

    Slot() = default;

    Slot(int k, int v, bool occupied) {
        key = k;
        value = v;
        this->occupied = occupied;
    }
};

class HashTableOA {
    private:
        std::vector<Slot> array;
        int n; // the number of slots currently occupied
        int N; // the maximum capacity of the array
        double c = 0.75; // the constant factor by which n/N must always grow by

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
            std::vector<Slot> old_array = array;
            int old_N = N;

            // Double N and reset the array to N empty slots
            N = N * 2;
            array.clear();
            array.resize(N);

            // traverse the old array
            for (int old_index = 0; old_index < old_N; ++old_index) {
                // check if there is a key in each slot
                if (old_array.at(old_index).occupied == true) {
                    // there is a key in this slot

                    // so rehash the key to calculate the new ideal index
                    int new_ideal_index = hash(old_array.at(old_index).key);
                    
                    // traverse the new array to find an empty slot to insert into
                    for (int i = 0; i < N; ++i) {
                        int index_to_insert = (new_ideal_index + i) % N; // linear probe
                        
                        if (array.at(index_to_insert).occupied == false) {
                            // this bin is empty
                            array.at(index_to_insert) = old_array.at(old_index);
                            break;
                        }
                    }
                }
            }
        }

    public:
        HashTableOA() {
            // cache line = 128 bytes
            // Slot object = 12 bytes
            // Buckets array holds 1 Slot object in each bin.
            // So how many bins fit inside one cache line.
            // cache line size / sizeof(Slot) = 128 / 8 = 10.7 slots!!
            N = 16;
            n = 0;
            array.resize(N);
        }
        
        // Return associated value if found, or -1 if absent
        int search(int key) {
            int ideal_index = hash(key);
            
            for (int i = 0; i < N; ++i) {
                int index = (ideal_index + i) % N; // linear probe

                if (array.at(index).occupied == false) {
                    // then the key was never inserted into the array
                    return -1;
                } else {
                    // the key might be in the array
                    if (array.at(index).key == key) {
                        return array.at(index).value;
                    }
                }
            }

            return -1;
        }

        // Implement probing + load-factor rehash
        void insert(int key, int value) {
            int ideal_index = hash(key);
            
            for (int i = 0; i < N; ++i) {
                int index = (ideal_index + i) % N; // linear probe
                
                if (array.at(index).occupied == true) {
                    // this bin is already occupied but maybe we're trying to update a value
                    if (array.at(index).key == key) {
                        array.at(index).value = value;
                        return;
                    }
                } else {
                    // we found a bin that's empty
                    array.at(index).key = key; 
                    array.at(index).value = value;
                    array.at(index).occupied = true; 
                    n++;
                    
                    // Check load factor right after adding a new node
                    if ((double)n / N > c) {
                        rehash();
                    }
                    
                    return;
                }
            }
        }

        // Implement eager deletion (circular backward-shifting)
        // if we hit an empty bin, we assume the key does not exist and we stop the search
        bool remove(int key) {
            int ideal_index = hash(key);
            int gap = - 1;
            
            // first we have to try to find the slot with the key to delete
            for (int i = 0; i < N; ++i) {
                int index = (ideal_index + i) % N; // linear probe

                if (array.at(index).occupied == false) {
                    // then the key was never inserted into the array
                    return false;
                } else {
                    // the key might be in the array
                    if (array.at(index).key == key) {
                        // we've found the key to remove
                        array.at(index).occupied = false; // free the slot
                        gap = index; // store the index of the gap
                        n--; // decrement the count
                        break; // exit the for loop
                    }
                }
            }

            int current_index = (gap + 1) % N; // this is the scout pointer, used to mark the right edge of the "danger zone"

            while (array.at(current_index).occupied == true) {
                int h_k = hash(array.at(current_index).key); // this is the value's ideal index
                // int at_k = current_index; // this is the index where the value actually is in the array

                // what if the current_index pointer reached the end of the array and wrapped around?
                if (gap > current_index) {
                    // current_index is still the right edge of the danger zone, but it wrapped round the end of the array so it will be behind the gap
                    // what is this danger zone? (gap, N - 1] or [0, current_index]
                    if (!((gap < h_k && h_k <= N - 1) || (0 <= h_k && h_k <= current_index))) {
                        std::swap(array.at(gap), array.at(current_index));
                        gap = current_index; // the hole is now somewhere else
                    }
                } else {
                    // what is the danger-zone? (gap, current_index]
                    if (!(gap < h_k && h_k <= current_index)) {
                        std::swap(array.at(gap), array.at(current_index));
                        gap = current_index; // the hole is now somewhere else
                    }
                }

                current_index = (current_index + 1) % N;
            }
            
            return true;
        }

        int size() const {
            return n;
        }
};
