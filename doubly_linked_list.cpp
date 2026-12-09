/*
Considering Edge Cases:

"0, 1, Many" evaluates the Global Structure.
Check to see if the overarching data structure itself is in a valid state to be manipulated. 
    - If the structure is at "0" (Empty), an extraction or deletion should dafely exit without executing
    - If it is as "1" (a single element), modifying or removing it requires updateing the structure's primary boundary trackers to cleanly reflect an empty state
We are basically testing the integrity of the entire container

"First, Last, Middle" evaluates Local Position.
As soon as we zoom in to target a specific element, which usually happens inside an iteration, search or traversal.
Once we confirm the bigger data structure is in a valid state (i.e. it holds "Many" elements) we must evaluate our exact coordinates within it. 
If we are at the absolute beginning, we cannot safely reference data behind us.
If we are at the absolute end boundary, we cannot safely reference data ahead of us. 

*/


#include <iostream>

struct Node {
    Node* next;
    Node* prev;
    int k;

    Node(int val) {
        this->next = nullptr;
        this->prev = nullptr;
        this->k = val;
    }
};

class DoublyLinkedList {
    private:
        Node* head;
        Node* tail;
        int n;
    
    public: 
        DoublyLinkedList() {
            head = nullptr;
            tail = nullptr;
            n = 0;
        }
        
        void insert_at_head(int val) {
            // Create new node in memory
            Node* new_node = new Node(val);
            
            if (head == nullptr) {
                // If the list is completely empty to begin with then this new node is both the head and the tail
                head = new_node;
                tail = new_node;
            } else {
                head->prev = new_node; // The old head points backwards to the new node which is the new head
                new_node->next = head; // The new node points to the old head which is now the second node in the list   
                this->head = new_node; // Update the main head pointer
            }

            n++;
        }

        void insert_at_tail(int val) {
            // Create new node in memory
            Node* new_node = new Node(val);

            if (tail == nullptr) {
                // If the list is completely empty to begin with then this new node is both the head and the tail
                head = new_node;
                tail = new_node;
            } else {
                tail->next = new_node; // old last node now points to the new node
                new_node->prev = tail; // the new last node's previous pointer, points to the old last node which is now the second-last node
                this->tail = new_node; // update the main tail pointer
            }

            n++;
        }

        void remove_at_head() {
            if (head == nullptr) {
                // the linked list is empty, there's nothing to remove
                return;
            } 

            Node* temp = head; // copy the address of the head node into a temporary variable so that we don't lose track of the actual head node to delete
                
            Node* next_node = head->next; // what's the node after head?
            head = next_node; // make the head pointer point to that node

            if (head == nullptr) {
                // this means that there was 1 node originally, but now after removing there's none, so tail pointer should also be nullptr
                tail = nullptr;
            } else {
                // there is still at least 1 node remaining
                head->prev = nullptr; // the new head node should forget about the old head
            }

            delete temp;
            n--;
        }

        void remove_at_tail() {
            if (tail == nullptr) {
                // edge case "0": it's an empty list so there's nothing to remove
                return;
            }

            Node* temp = tail;
            tail = tail->prev;

            if (tail == nullptr) {
                head = nullptr;
            } else {
                tail->next = nullptr;
            }

            delete temp;
            n--;
        }

        void find_and_delete(int target) {
            Node* temp = head;

            while (temp != nullptr) {
                if (temp->k == target) {
                    if (temp == head) {
                        remove_at_head();
                        return;
                    }
                    
                    if (temp == tail) {
                        remove_at_tail();
                        return;
                    }
                    
                    Node* left_node = temp->prev;
                    Node* right_node = temp->next;
                    
                    left_node->next = right_node;
                    right_node->prev = left_node;

                    delete temp;
                    n--;

                    return;
                }
                    
                temp = temp->next;
            }
        }

        void display_list() {
            Node* current = head;

            std::cout << "null <-> ";

            while (current != nullptr) {
                std::cout << current->k << " <-> ";
                current = current->next;
            }

            std::cout << "null (Size: " << n << ")\n";
        }

};


int main() {
    DoublyLinkedList list;

    list.insert_at_head(5);
    list.insert_at_head(3);
    list.insert_at_head(9); 
    list.insert_at_tail(2); 
    
    list.display_list();

    // Testing deletions
    std::cout << "Testing remove_at_head and remove_at_tail:" << std::endl;
    list.remove_at_head(); // removes 9
    list.remove_at_tail(); // removes 2
    
    list.display_list(); // Should leave 3 <-> 5 <-> null

    std::cout << "Putting two elements back in (at head and at tail):" << std::endl;
    list.insert_at_head(7); 
    list.insert_at_tail(6);
    list.display_list(); // Should leave 7 <-> 3 <-> 5 <-> 6 <-> null

    std::cout << "Finding and deleting 5:" << std::endl;
    list.find_and_delete(5); 
    list.display_list(); // Should leave 7 <-> 3 <-> 6 <-> null
}