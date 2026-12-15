#include <cassert>
#include <iostream>
#include <climits>
#include "../bloom_filter.cpp"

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

void test_empty_filter() {
    // Arrange
    BloomFilter bf; // empty table 

    // Act
    bool found = bf.search(42);
    
    // Assert
    assert(found == false);
    assert(bf.size() == 0);
    assert(bf.estimated_fpr() == 0.0);
}

// insert one item and check that we can find it
void test_one_item_lifecycle() {
    BloomFilter bf; 

    bf.insert(42);
    assert(bf.size() == 1);

    assert(bf.search(42) == true);
}

void test_many_items() {
    BloomFilter bf;

    for (int i = 1; i < 6; ++i) {
        bf.insert(i * 10);
        
        // make sure the keys have actually been inserted
        assert(bf.size() == i);
    }

    assert(bf.size() == 5);

    for (int i = 1; i < 6; ++i) {
        // make sure we can find all the the keys we've inserted
        assert(bf.search(i * 10) == true);
    }

    assert(bf.search(9999) == false); // we've not inserted this key, so make sure it returns false
}

void test_boundary_inputs() {
    BloomFilter tiny_bf(16, 3);

    for (int i = 0; i < 50; ++i) {
        tiny_bf.insert(i);
    }

    // all the bits in the filter should now be 1 so searching for anything should return true
    
    assert(tiny_bf.size() == 50);
    assert(tiny_bf.search(9999) == true);
}

void test_edge_inputs() {
    BloomFilter bf;

    std::vector<int> negative_nums = {0, -1, -50, -250, -500, INT_MIN, INT_MAX};

    for (int num : negative_nums) {
        bf.insert(num);
    }

    assert(bf.size() == 7);
    
    for (int num : negative_nums) {
        // make sure we can find all the the keys we've inserted
        assert(bf.search(num) == true);
    }
}

void test_no_false_negatives() {
    // this is the core thing about bloom filter
    // it should never return false for a key that was genuinely inserted
    BloomFilter bf;

    for (int i = 0; i < 250; ++i) {
        bf.insert(i);
    }

    assert(bf.size() == 250);

    // loop over the exact same keys that were inserted and make sure that all of them return true when searched for
    for (int i = 0; i < 250; ++i) {
        assert(bf.search(i) == true);
    }
}

void test_estimated_fpr() {
    BloomFilter bf;

    for (int i = 0; i < 100; ++i) {
        bf.insert(i);
    }

    assert(bf.size() == 100);

    // 2. Verify the formula: (1 - e^(-7 * 100 / 1024))^7
    double expected_fpr = std::pow(1.0 - std::exp(-700.0 / 1024.0), 7);
    assert(std::abs(bf.estimated_fpr() - expected_fpr) < 1e-9);

    // 3. Empirical check: test 10,000 keys we NEVER inserted (10,000 to 19,999)
    int false_positives = 0;
    for (int key = 10000; key < 20000; ++key) {
        if (bf.search(key)) {
            false_positives++;
        }
    }
    double actual_fpr = static_cast<double>(false_positives) / 10000.0;

    // Actual FPR (~0.008) should be within 2% of estimated FPR (~0.0082)
    assert(std::abs(actual_fpr - bf.estimated_fpr()) < 0.02);
}

int main() {
    test_empty_filter();
    test_one_item_lifecycle();
    test_many_items();
    test_boundary_inputs();
    test_edge_inputs();
    test_no_false_negatives();
    test_estimated_fpr();

    std::cout << "All BloomFilter tests passed!\n";
    return 0;
}