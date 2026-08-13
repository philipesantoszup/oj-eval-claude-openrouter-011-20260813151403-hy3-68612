#ifndef SJTU_PRIORITY_QUEUE_HPP
#define SJTU_PRIORITY_QUEUE_HPP

#include <cstddef>
#include <functional>
#include "exceptions.hpp"

namespace sjtu {
/**
 * @brief a container like std::priority_queue which is a heap internal.
 * **Exception Safety**: The `Compare` operation might throw exceptions for certain data.
 * In such cases, any ongoing operation should be terminated, and the priority queue should be restored to its original state before the operation began.
 *
 * Implementation: leftist (max-)heap. The recursive in-place merge only mutates a
 * node's links *after* its (possibly throwing) comparison with the other root
 * succeeds, so any exception leaves the original trees untouched -> strong
 * exception safety for push/pop/merge. Merge is O(log n).
 */
template<typename T, class Compare = std::less<T>>
class priority_queue {
private:
    struct Node {
        T val;
        Node *left, *right;
        int dist;
        Node(const T &v) : val(v), left(nullptr), right(nullptr), dist(1) {}
    };

    Node *root;
    size_t sz;
    Compare cmp;

    static void swapNode(Node *&a, Node *&b) {
        Node *t = a;
        a = b;
        b = t;
    }

    static int distOf(Node *n) {
        return n ? n->dist : 0;
    }

    // In-place merge. Returns the merged root.
    // Only modifies nodes *after* the recursive call returns successfully, so a
    // thrown exception (from cmp) leaves both input trees unmodified.
    Node *merge(Node *a, Node *b) {
        if (!a) return b;
        if (!b) return a;
        if (cmp(a->val, b->val)) swapNode(a, b); // a becomes the larger (max) root
        a->right = merge(a->right, b);
        if (distOf(a->left) < distOf(a->right))
            swapNode(a->left, a->right);
        a->dist = 1 + distOf(a->right);
        return a;
    }

    static Node *clone(Node *n) {
        if (!n) return nullptr;
        Node *c = new Node(n->val);
        c->dist = n->dist;
        c->left = clone(n->left);
        c->right = clone(n->right);
        return c;
    }

    static void clear(Node *n) {
        if (!n) return;
        clear(n->left);
        clear(n->right);
        delete n;
    }

public:
    /**
     * @brief default constructor
     */
    priority_queue() : root(nullptr), sz(0) {}

    /**
     * @brief copy constructor
     * @param other the priority_queue to be copied
     */
    priority_queue(const priority_queue &other)
        : root(clone(other.root)), sz(other.sz), cmp(other.cmp) {}

    /**
     * @brief deconstructor
     */
    ~priority_queue() {
        clear(root);
        root = nullptr;
    }

    /**
     * @brief Assignment operator
     * @param other the priority_queue to be assigned from
     * @return a reference to this priority_queue after assignment
     */
    priority_queue &operator=(const priority_queue &other) {
        if (this == &other) return *this;
        clear(root);
        root = clone(other.root);
        sz = other.sz;
        cmp = other.cmp;
        return *this;
    }

    /**
     * @brief get the top element of the priority queue.
     * @return a reference of the top element.
     * @throws container_is_empty if empty() returns true
     */
    const T & top() const {
        if (!root) throw container_is_empty();
        return root->val;
    }

    /**
     * @brief push new element to the priority queue.
     * @param e the element to be pushed
     */
    void push(const T &e) {
        Node *n = new Node(e);
        try {
            root = merge(root, n);
        } catch (...) {
            delete n; // n was never attached
            throw runtime_error();
        }
        ++sz;
    }

    /**
     * @brief delete the top element from the priority queue.
     * @throws container_is_empty if empty() returns true
     */
    void pop() {
        if (!root) throw container_is_empty();
        Node *old = root;
        Node *l = old->left;
        Node *r = old->right;
        try {
            root = merge(l, r);
        } catch (...) {
            root = old; // restore untouched tree
            throw runtime_error();
        }
        delete old;
        --sz;
    }

    /**
     * @brief return the number of elements in the priority queue.
     * @return the number of elements.
     */
    size_t size() const {
        return sz;
    }

    /**
     * @brief check if the container is empty.
     * @return true if it is empty, false otherwise.
     */
    bool empty() const {
        return root == nullptr;
    }

    /**
     * @brief merge another priority_queue into this one.
     * The other priority_queue will be cleared after merging.
     * The complexity is at most O(logn).
     * @param other the priority_queue to be merged.
     */
    void merge(priority_queue &other) {
        if (this == &other) return;
        try {
            root = merge(root, other.root);
        } catch (...) {
            // merge did not mutate anything on throw -> both queues intact
            throw runtime_error();
        }
        sz += other.sz;
        other.root = nullptr;
        other.sz = 0;
    }
};

}

#endif
