#include <cassert>
#include <iostream>
#include "../hash_table_sc.cpp"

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