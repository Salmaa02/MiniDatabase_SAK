#ifndef AVL_INDEX_H
#define AVL_INDEX_H

#include "Index.h"
#include <vector>
#include <string>

/**
 * Class: AVLIndex
 * Responsibilities:
 * - Implements the Index ADT using a self-balancing AVL Binary Search Tree.
 * - Guarantees O(log n) height after every insertion and deletion via single
 *   and double rotations (LL, RR, LR, RL).
 * - Supports exact lookup, numeric range search, ascending/descending sorted
 *   traversals, min/max retrieval, top-k retrieval, and ASCII tree visualization.
 */
class AVLIndex : public Index {
private:
    struct AVLNode {
        std::string strKey;
        double numKey;
        std::vector<int> recordIds;
        int height;
        AVLNode* left;
        AVLNode* right;

        AVLNode(const std::string& sKey, double nKey, int recId)
            : strKey(sKey), numKey(nKey), height(1), left(nullptr), right(nullptr) {
            recordIds.push_back(recId);
        }
    };

    AVLNode* root;
    int nodeCount;

    int compareKeys(const std::string& s1, double n1, const std::string& s2, double n2) const;
    int getHeight(AVLNode* n) const;
    int getBalance(AVLNode* n) const;
    void updateHeight(AVLNode* n);

    AVLNode* rotateRight(AVLNode* y);
    AVLNode* rotateLeft(AVLNode* x);
    AVLNode* balanceNode(AVLNode* node);

    AVLNode* insertNode(AVLNode* node, const std::string& sKey, double nKey, int recId);
    AVLNode* minValueNode(AVLNode* node) const;
    AVLNode* removeNode(AVLNode* node, const std::string& sKey, double nKey, int recId);
    void destroyTree(AVLNode* node);

    void rangeHelper(AVLNode* node, double minVal, double maxVal, std::vector<int>& out) const;
    void inOrderHelper(AVLNode* node, std::vector<int>& out) const;
    void reverseInOrderHelper(AVLNode* node, std::vector<int>& out) const;
    void topKHelper(AVLNode* node, int k, bool highest, std::vector<int>& out) const;
    void printTreeVisual(AVLNode* node, const std::string& prefix, bool isLeft) const;

public:
    AVLIndex(const std::string& field, bool isNumeric);
    ~AVLIndex() override;

    std::string getType() const override { return "AVL"; }
    bool supportsOrdering() const override { return true; }

    void insert(const std::string& key, int recordId) override;
    void remove(const std::string& key, int recordId) override;
    void clear() override;

    std::vector<int> searchExact(const std::string& key) const override;
    std::vector<int> searchRange(double minVal, double maxVal) const override;
    std::vector<int> getSorted(bool ascending) const override;
    std::vector<int> getMinMax(bool getMax) const override;
    std::vector<int> getTopK(int k, bool highest) const override;
    void printStats() const override;
};

#endif // AVL_INDEX_H