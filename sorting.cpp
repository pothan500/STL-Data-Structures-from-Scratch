#include <iostream>
#include <vector>

/*
Assume the first element in the array is already sorted.
Start traversal from the second element.
Walk backwards through the array.
If the number in the array is bigger, move it to the right.
Stop the comparison loop when we find a number in the array that is smaller than the value we're trying to insert.
Place the value into the empty slot.

*/

void print_list(int arr[], int n) {
    for(int i = 0; i < n; i++) {
        std::cout << arr[i] << " ";
    }

    std::cout << std::endl;
}

void print_list(std::vector<int>& arr) {
    for(int num : arr) {
        std::cout << num << " ";
    }

    std::cout << std::endl;
}

void insertion_sort(int arr[], int n) {
    for(int j = 1; j < n; j++) {
        int temp = arr[j];

        std::cout << "Pass " << j << " (temp = " << temp << ") : ";
        
        int i = j;
        int comparisons = 0;

        while(i > 0 && arr[i-1] > temp) {
            // keep shifting the numbers greater than temp
            arr[i] = arr[i-1];
            comparisons++;
            i--;
        }

        arr[i] = temp;

        print_list(arr, 9);
        std::cout << "Comparisons = " << comparisons << std::endl;
    }
}

int partition(std::vector<int>& A, int low, int high) {
    int pivot = A.at(high);
    int kL = low;
    int kR = high;

    //std::cout << "pivot = " << pivot << std::endl;
    //std::cout << "kL = " << kL << std::endl;
    //std::cout << "kR = " << kR << std::endl;

    while (kL < kR) {
        // must add the first condition because kL could be at index 4 and kR at index 5. 
        // the first while loop will execute and then kL will be equal to kR. the partition is finished, 
        // we've found b_lR. but without the first condition, 
        // the next while loop will execute and kR will be at index 4 and b_LR will never be found. 
        while (kL < kR && A[kL] < pivot) { 
            kL++;
        }

        while (kL < kR && A[kR] >= pivot) {
            kR--;
        }

        if (kL < kR) {
            std::swap(A[kL], A[kR]);
        }
    }

    std::swap(A[kL], A[high]);
    return kL;
}


void quicksort(std::vector<int>& A, int low, int high) {
    if (low >= high) {
        return;
    }

    int b_LR = partition(A, low, high);

    quicksort(A, low, b_LR - 1);
    quicksort(A, b_LR + 1, high);
}

int main() {
    //int array[8] = {2, 17, 12, 10, 12, 11, 13, 9};
    std::vector<int> array = {2, 17, 12, 10, 12, 11, 13, 9};
    // int array[] = {50, 41, 36, 23, 20, 14, 12, 10, 5}; // worst case example
    // insertion_sort(array, 9);
    // print_list(array, 6);

    print_list(array);
    quicksort(array, 0, array.size() - 1);
    print_list(array);

    return 0;
}