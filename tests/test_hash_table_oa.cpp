#include <cassert>
#include <iostream>
#include "../hash_table_oa.cpp"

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

void test_empty_table() {
    // Arrange
    HashTableOA ht; // empty table 

    // Act
    int found = ht.search(42);
    bool removed = ht.remove(99);
    
    // Assert
    assert(found == -1);
    assert(removed == false);
    assert(ht.size() == 0);
}   

void test_one_item_lifecycle() {
    // Insert one key, search for it and then remove it.
    HashTableOA ht;

    ht.insert(7, 42);
    
    // has the key been inserted?
    assert(ht.size() == 1);
    assert(ht.search(7) == 42);

    // remove the key and has it been removed?
    assert(ht.remove(7) == true);
    assert(ht.size() == 0);
    assert(ht.search(7) == -1); // search should no longer find the key
}

void test_many_items() {
    HashTableOA ht;

    int value = 1;
    for (int i = 1; i < 6; ++i) {
        ht.insert(i, value*10);
        
        // make sure the keys have actually been inserted
        assert(ht.size() == i);
        assert(ht.search(i) == value*10);

        value++;
    }

    assert(ht.size() == 5);

    // overwrite an existing key
    ht.insert(3, 30); // overwrite the value of key 3 with 30.
    assert(ht.size() == 5); // this should not have changed the size of the array at all
    assert(ht.search(3) == 30); // did the value update?

    ht.insert(17, 700); // this key will cause a collision
    assert(ht.size() == 6);
    assert(ht.search(17) == 700); // is the value there?

    ht.insert(33, 900); // this key will cause a collision
    assert(ht.size() == 7);
    assert(ht.search(33) == 900); // is the value there?

    assert(ht.search(1) == 10); // the collisions didn't overwrite key 1
}

void test_boundary_inputs() {
    // 1. Lecture-slide eager deletion invariant:
    // Keys 2 and 18 hash to bucket 2 (slots 2, 3)
    // Keys 4 and 20 hash to bucket 4 (slots 4, 5)
    // Key 34 hashes to bucket 2 and probes past 4 & 20 into slot 6
    HashTableOA ht;
    ht.insert(2, 200);
    ht.insert(18, 1800);
    ht.insert(4, 400);
    ht.insert(20, 2000);
    ht.insert(34, 3400);

    // Deleting 18 (slot 3) must pull 34 back into slot 3 WITHOUT moving 4 or 20
    assert(ht.remove(18) == true);
    assert(ht.size() == 4);
    assert(ht.search(18) == -1);
    assert(ht.search(2) == 200);
    assert(ht.search(4) == 400);
    assert(ht.search(20) == 2000);
    assert(ht.search(34) == 3400);

    // 2. Circular wrap-around at array end (slots 14, 15 -> 0) + key 0 edge case
    HashTableOA ht_wrap;
    ht_wrap.insert(14, 140); // slot 14
    ht_wrap.insert(30, 300); // collides at 14 -> slot 15
    ht_wrap.insert(0, 5);    // home bucket 0 -> slot 0

    // Deleting 14 shifts 30 into slot 14; key 0 is at its home bucket and stays at 0
    assert(ht_wrap.remove(14) == true);
    assert(ht_wrap.search(14) == -1);
    assert(ht_wrap.search(30) == 300);
    assert(ht_wrap.search(0) == 5);
}

void test_edge_inputs() {
    HashTableOA ht;

    // 1. Key = 0 (proves occupied flag is checked, not slot.key == 0)
    ht.insert(0, 100);
    assert(ht.size() == 1);
    assert(ht.search(0) == 100);

    // 2. Negative keys (catches signed % producing negative array indices)
    ht.insert(-5, 555);
    ht.insert(-16, 160); // -16 & 15 == 0, so it also collides with key 0
    assert(ht.size() == 3);
    assert(ht.search(-5) == 555);
    assert(ht.search(-16) == 160);

    // 3. Re-inserting a key immediately after deleting it
    assert(ht.remove(-5) == true);
    assert(ht.size() == 2);
    assert(ht.search(-5) == -1);

    ht.insert(-5, 999);
    assert(ht.size() == 3);
    assert(ht.search(-5) == 999);
}

void test_rehash() {
    HashTableOA ht;

    // Insert 25 colliding keys (all hash to bucket 3 mod 16) to force
    // multiple capacity doublings (16 -> 32 -> 64)
    for (int i = 0; i < 25; ++i) {
        int key = i * 16 + 3;
        ht.insert(key, key * 10);
    }

    assert(ht.size() == 25);
    for (int i = 0; i < 25; ++i) {
        int key = i * 16 + 3;
        assert(ht.search(key) == key * 10);
    }
}

int main() {
    test_empty_table();
    test_one_item_lifecycle();
    test_many_items();
    test_boundary_inputs();
    test_edge_inputs();
    test_rehash();

    std::cout << "All HashTableOA tests passed!\n";
    return 0;
}