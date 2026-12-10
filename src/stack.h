// stack.h
// ---------------------------------------------------------------
// Our own Stack class (we do NOT use std::stack).
//
// A stack follows the LIFO rule: Last In, First Out.
// The item pushed most recently is the first one popped.
//
// Inside, we keep the items in a std::vector.
//   * items[0]        = the BOTTOM of the stack
//   * items[size - 1] = the TOP of the stack
// push -> push_back (add at the END of the vector)
// pop  -> pop_back  (remove from the END of the vector)
// Because we only ever touch the END of the vector, no other element
// has to move, so push and pop are fast (O(1)).
// The vector looks after its own memory, so we never write new/delete.
//
// "template <typename T>" only means: T is a placeholder for the type
// stored in the stack. We use Stack<std::string> for snapshots and
// Stack<Operation> for inverse operations.
// ---------------------------------------------------------------
#ifndef STACK_H
#define STACK_H

#include <vector>

template <typename T>
class Stack {
private:
    std::vector<T> items;   // the vector that holds all stack items

public:
    // push: put a new item on the TOP of the stack.
    // Time: O(1) amortized for the vector itself (plus the cost of
    // copying the item: copying a string of n characters costs O(n)).
    void push(const T &value) {
        items.push_back(value);
    }

    // pop: remove the TOP item and return it.
    // The caller must check isEmpty() first.
    // If the stack is empty we return a default (empty) T so the
    // program never crashes.
    T pop() {
        if (items.empty()) {
            return T();
        }
        T topItem = items.back();   // copy the top item
        items.pop_back();           // remove it from the vector
        return topItem;
    }

    // peek: look at the TOP item WITHOUT removing it.
    T peek() const {
        if (items.empty()) {
            return T();
        }
        return items.back();
    }

    // isEmpty: true when there are no items.
    bool isEmpty() const {
        return items.empty();
    }

    // size: how many items are in the stack.
    int size() const {
        return (int)items.size();
    }

    // clear: remove every item.
    void clear() {
        items.clear();
    }

    // getAt: read the item at a position counted from the BOTTOM
    // (0 = bottom, size()-1 = top). It is only used to DISPLAY the
    // stack on the web page and to count memory. It never changes
    // the stack, so it does not break the LIFO idea.
    T getAt(int index) const {
        if (index < 0 || index >= (int)items.size()) {
            return T();
        }
        return items[index];
    }
};

#endif
