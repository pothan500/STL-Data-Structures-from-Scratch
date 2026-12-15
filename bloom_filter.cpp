#include <vector>
#include <iostream>
#include <cmath>    

class BloomFilter {
    private:
        std::vector<bool> bits; // Bit-packed array of size N (1 bit per slot)
        int N; // Total number of bits (power of 2)
        int k; // Number of hash functions
        int n; // Number of elements inserted so far
    
        // MurmurHash3
        // we use a seed here insted of actually seperate has functions
        int hash(int key, unsigned int seed) {
            unsigned int h = static_cast<unsigned int>(key) ^ seed;
            h ^= h >> 16;
            h *= 0x85ebca6b;
            h ^= h >> 13;
            h *= 0xc2b2ae35;
            h ^= h >> 16;
            return static_cast<int>(h & (N - 1));
        }

    public:
        BloomFilter(int array_size = 1024, int num_hashes = 7) {
            // cache line = 128 bytes
            N = array_size;
            k = num_hashes;
            n = 0;
            bits.resize(N, false);
        }

        // Flip the k bit positions for key to true
        void insert(int key) {
            // hash the inserted key with each of the hash functions and set that index to true in the array
            for (int i = 0; i < k; ++i) {
                int index_to_flip = hash(key, i);
                bits.at(index_to_flip) = 1;
            }
            n++;
        }

        bool search(int key) {
            // keep checking the index, if we reach a 0 at any point then stop the search
            for (int i = 0; i < k; ++i) {
                int index_to_check = hash(key, i);
                
                if (bits.at(index_to_check) == 0) {
                    return false;
                }
            }

            return true; // if we finished the for loop and haven't already returned false, then we can conclude that the key is in the filter
        }

        // Estimated false-positive probability epsilon from lecture, Slide 48: (1 - e^(-kn/N))^k
        double estimated_fpr() const {
            if (n == 0) return 0.0;
            double prob_bit_zero = std::exp(-static_cast<double>(k * n) / N);
            return std::pow(1.0 - prob_bit_zero, k);
        }

        // returns the number of elements inserted into the array (filter)
        int size() const { return n; }
};