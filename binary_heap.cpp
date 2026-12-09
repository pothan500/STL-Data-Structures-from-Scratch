#include <iostream>
#include <vector>
#include <utility> // for std::swap

class MinHeap {
    private:
        std::vector<int> A;

        // All 3 functions return INDEXES
        int parent(int i) { 
            return (i - 1) / 2;
        }

        int left_child(int i) {
            return 2 * i + 1;
        }

        int right_child(int i) {
            return 2 * i + 2;
        }
        

        void bubble_up(int i) {
            // Base case
            if (i <= 0) {
                return;
            }

            // Navigate
            int p = parent(i);
            
            // Work
            if (A.at(i) < A.at(p)) {
                std::swap(A.at(i), A.at(p));
                bubble_up(p);
            }
        }

        void sift_down(int i) {
            // Base case
            if (i >= static_cast<int>(A.size())) {
                return;
            }

            int c = i;
            int left_index = left_child(i);
            int right_index = right_child(i);

            // Navigate
            if (left_index < static_cast<int>(A.size()) && A.at(left_index) < A.at(c)) {
                c = left_index;
            }

            if (right_index < static_cast<int>(A.size()) && A.at(right_index) < A.at(c)) {
                c = right_index;
            }

            // Work
            if (A.at(i) > A.at(c)) {
                std::swap(A.at(i), A.at(c));
                sift_down(c);
            }
        }


    public:
        void insert(int k) {
            A.push_back(k);
            bubble_up(static_cast<int>(A.size()) - 1);
        }

        int extract() {
            int k = A.at(0);
            std::swap(A.at(0), A.at(A.size() - 1));
            A.pop_back(); // remove the smallest element from the end of the array
            if (A.empty() == false)
                sift_down(0);
            return k;
        }

        void heapify(std::vector<int>& arr) {
            A = arr;
            int n = static_cast<int>(A.size());
            int mid = (n / 2) - 1;

            for (int i = mid; i >= 0; i--) {
                sift_down(i);
            }
        }
};

int main() {
    // 1. Test O(n) heapify on the lecture slide array
    std::vector<int> nums = {7, 3, 8, 1, 5, 2, 6};
    MinHeap heap1;
    heap1.heapify(nums);

    std::cout << "Extracted from heapify: ";
    for (size_t i = 0; i < nums.size(); ++i) {
        std::cout << heap1.extract() << " ";
    }
    std::cout << "\n";

    // 2. Test individual insert() and extract() calls
    MinHeap heap2;
    std::vector<int> stream = {14, 3, 9, 1, 20, 5};
    for (int x : stream) {
        heap2.insert(x);
    }

    std::cout << "Extracted from inserts: ";
    for (size_t i = 0; i < stream.size(); ++i) {
        std::cout << heap2.extract() << " ";
    }
    std::cout << "\n";

    // 3. Verify empty-heap bounds protection
    try {
        heap2.extract();
    } catch (const std::out_of_range& e) {
        std::cout << "Caught expected exception: " << e.what() << "\n";
    }

    return 0;
}
