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
 * Implemented as a leftist heap so that `merge` runs in O(log n).
 */
template<typename T, class Compare = std::less<T>>
class priority_queue {
private:
	struct Node {
		T val;
		Node *left;
		Node *right;
		int npl; // null path length; npl(nullptr) = -1, leaf npl = 0
		Node(const T &v) : val(v), left(nullptr), right(nullptr), npl(0) {}
	};

	Node *root;
	size_t current_size;
	Compare comp;

	Node *copyTree(const Node *node) {
		if (!node) return nullptr;
		Node *n = new Node(node->val);
		n->npl = node->npl;
		n->left = copyTree(node->left);
		n->right = copyTree(node->right);
		return n;
	}

	void clearTree(Node *node) {
		if (!node) return;
		clearTree(node->left);
		clearTree(node->right);
		delete node;
	}

	/**
	 * @brief Destructive leftist-heap merge.
	 *
	 * Exception safety: no node is mutated until the recursive call that produces its
	 * new right child returns successfully. Thus, if `comp` throws during a comparison,
	 * no node along the current path has been modified yet and the offending single node
	 * (the one being inserted / the other heap's root) is still detached, so the caller can
	 * restore the original state simply by keeping the original root pointers.
	 */
	Node *merge(Node *x, Node *y) {
		if (!x) return y;
		if (!y) return x;
		if (comp(x->val, y->val)) {
			// x < y, so y must become the new root
			return merge(y, x);
		}
		// x >= y: x is the root, merge y into x's right subtree
		x->right = merge(x->right, y);
		int ln = x->left ? x->left->npl : -1;
		int rn = x->right ? x->right->npl : -1;
		if (ln < rn) {
			Node *t = x->left;
			x->left = x->right;
			x->right = t;
		}
		x->npl = (x->right ? x->right->npl : -1) + 1;
		return x;
	}

public:
	/**
	 * @brief default constructor
	 */
	priority_queue() : root(nullptr), current_size(0) {}

	/**
	 * @brief copy constructor
	 * @param other the priority_queue to be copied
	 */
	priority_queue(const priority_queue &other) : root(nullptr), current_size(other.current_size) {
		root = copyTree(other.root);
	}

	/**
	 * @brief deconstructor
	 */
	~priority_queue() {
		clearTree(root);
	}

	/**
	 * @brief Assignment operator
	 * @param other the priority_queue to be assigned from
	 * @return a reference to this priority_queue after assignment
	 */
	priority_queue &operator=(const priority_queue &other) {
		if (this == &other) return *this;
		clearTree(root);
		root = copyTree(other.root);
		current_size = other.current_size;
		return *this;
	}

	/**
	 * @brief get the top element of the priority queue.
	 * @return a reference of the top element.
	 * @throws container_is_empty if empty() returns true
	 */
	const T &top() const {
		if (empty()) throw container_is_empty();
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
			current_size++;
		} catch (...) {
			delete n;
			throw runtime_error();
		}
	}

	/**
	 * @brief delete the top element from the priority queue.
	 * @throws container_is_empty if empty() returns true
	 */
	void pop() {
		if (empty()) throw container_is_empty();
		Node *old = root;
		Node *l = old->left;
		Node *r = old->right;
		// detach the old root so it stays intact until the merge of its
		// children succeeds; on failure we reattach and restore it.
		old->left = nullptr;
		old->right = nullptr;
		try {
			root = merge(l, r);
			current_size--;
		} catch (...) {
			old->left = l;
			old->right = r;
			throw runtime_error();
		}
		delete old;
	}

	/**
	 * @brief return the number of elements in the priority queue.
	 * @return the number of elements.
	 */
	size_t size() const {
		return current_size;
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
		if (!other.root) return;
		if (!root) {
			root = other.root;
			other.root = nullptr;
			current_size += other.current_size;
			other.current_size = 0;
			return;
		}
		Node *savedThis = root;
		Node *savedOther = other.root;
		try {
			root = merge(root, other.root);
			current_size += other.current_size;
			other.root = nullptr;
			other.current_size = 0;
		} catch (...) {
			root = savedThis;
			other.root = savedOther;
			throw runtime_error();
		}
	}
};

}

#endif
