#include "AVLIndex.h"
#include <iostream>

AVLIndex::AVLIndex(const std::string& field, bool isNumeric)
    : Index(field, isNumeric), root(nullptr), nodeCount(0) {}

AVLIndex::~AVLIndex() {
    destroyTree(root);
}

void AVLIndex::destroyTree(AVLNode* node) {
    if (!node) return;
    destroyTree(node->left);
    destroyTree(node->right);
    delete node;
}

int AVLIndex::compareKeys(const std::string& s1, double n1, const std::string& s2, double n2) const {
    if (numeric) {
        if (n1 < n2 - 1e-9) return -1;
        if (n1 > n2 + 1e-9) return 1;
        return 0;
    }
    if (s1 < s2) return -1;
    if (s1 > s2) return 1;
    return 0;
}

int AVLIndex::getHeight(AVLNode* n) const {
    return n ? n->height : 0;
}

int AVLIndex::getBalance(AVLNode* n) const {
    return n ? getHeight(n->left) - getHeight(n->right) : 0;
}

void AVLIndex::updateHeight(AVLNode* n) {
    if (n) {
        int lh = getHeight(n->left);
        int rh = getHeight(n->right);
        n->height = 1 + (lh > rh ? lh : rh);
    }
}

AVLIndex::AVLNode* AVLIndex::rotateRight(AVLNode* y) {
    AVLNode* x = y->left;
    AVLNode* T2 = x->right;

    x->right = y;
    y->left = T2;

    updateHeight(y);
    updateHeight(x);

    return x;
}

AVLIndex::AVLNode* AVLIndex::rotateLeft(AVLNode* x) {
    AVLNode* y = x->right;
    AVLNode* T2 = y->left;

    y->left = x;
    x->right = T2;

    updateHeight(x);
    updateHeight(y);

    return y;
}

AVLIndex::AVLNode* AVLIndex::balanceNode(AVLNode* node) {
    updateHeight(node);
    int balance = getBalance(node);

    // Left-Left case
    if (balance > 1 && getBalance(node->left) >= 0)
        return rotateRight(node);

    // Left-Right case
    if (balance > 1 && getBalance(node->left) < 0) {
        node->left = rotateLeft(node->left);
        return rotateRight(node);
    }

    // Right-Right case
    if (balance < -1 && getBalance(node->right) <= 0)
        return rotateLeft(node);

    // Right-Left case
    if (balance < -1 && getBalance(node->right) > 0) {
        node->right = rotateRight(node->right);
        return rotateLeft(node);
    }

    return node;
}

AVLIndex::AVLNode* AVLIndex::insertNode(AVLNode* node, const std::string& sKey, double nKey, int recId) {
    if (!node) {
        nodeCount++;
        return new AVLNode(sKey, nKey, recId);
    }

    int cmp = compareKeys(sKey, nKey, node->strKey, node->numKey);
    if (cmp < 0) {
        node->left = insertNode(node->left, sKey, nKey, recId);
    } else if (cmp > 0) {
        node->right = insertNode(node->right, sKey, nKey, recId);
    } else {
        for (int id : node->recordIds) {
            if (id == recId) return node;
        }
        node->recordIds.push_back(recId);
        return node;
    }

    return balanceNode(node);
}

AVLIndex::AVLNode* AVLIndex::minValueNode(AVLNode* node) const {
    AVLNode* current = node;
    while (current && current->left) {
        current = current->left;
    }
    return current;
}

AVLIndex::AVLNode* AVLIndex::removeNode(AVLNode* node, const std::string& sKey, double nKey, int recId) {
    if (!node) return nullptr;

    int cmp = compareKeys(sKey, nKey, node->strKey, node->numKey);
    if (cmp < 0) {
        node->left = removeNode(node->left, sKey, nKey, recId);
    } else if (cmp > 0) {
        node->right = removeNode(node->right, sKey, nKey, recId);
    } else {
        for (size_t i = 0; i < node->recordIds.size(); ++i) {
            if (node->recordIds[i] == recId) {
                node->recordIds.erase(node->recordIds.begin() + i);
                break;
            }
        }

        // Keep the tree node alive if other records still share this indexed value
        if (!node->recordIds.empty()) {
            return node;
        }

        if (!node->left || !node->right) {
            AVLNode* temp = node->left ? node->left : node->right;
            delete node;
            nodeCount--;
            return temp;
        } else {
            AVLNode* temp = minValueNode(node->right);
            node->strKey = temp->strKey;
            node->numKey = temp->numKey;
            node->recordIds = temp->recordIds;
            temp->recordIds.clear();
            node->right = removeNode(node->right, temp->strKey, temp->numKey, -1);
        }
    }

    return balanceNode(node);
}

void AVLIndex::insert(const std::string& key, int recordId) {
    double nKey = 0.0;
    if (numeric) {
        try { nKey = std::stod(key); } catch (...) {}
    }
    root = insertNode(root, key, nKey, recordId);
}

void AVLIndex::remove(const std::string& key, int recordId) {
    double nKey = 0.0;
    if (numeric) {
        try { nKey = std::stod(key); } catch (...) {}
    }
    root = removeNode(root, key, nKey, recordId);
}

void AVLIndex::clear() {
    destroyTree(root);
    root = nullptr;
    nodeCount = 0;
}

std::vector<int> AVLIndex::searchExact(const std::string& key) const {
    double nKey = 0.0;
    if (numeric) {
        try { nKey = std::stod(key); } catch (...) {}
    }

    AVLNode* curr = root;
    while (curr) {
        int cmp = compareKeys(key, nKey, curr->strKey, curr->numKey);
        if (cmp == 0) return curr->recordIds;
        curr = (cmp < 0) ? curr->left : curr->right;
    }
    return {};
}

// Prunes subtrees outside [minVal, maxVal] for O(log n + m) range retrieval
void AVLIndex::rangeHelper(AVLNode* node, double minVal, double maxVal, std::vector<int>& out) const {
    if (!node) return;
    if (node->numKey > minVal) {
        rangeHelper(node->left, minVal, maxVal, out);
    }
    if (node->numKey >= minVal - 1e-9 && node->numKey <= maxVal + 1e-9) {
        for (int id : node->recordIds) out.push_back(id);
    }
    if (node->numKey < maxVal) {
        rangeHelper(node->right, minVal, maxVal, out);
    }
}

std::vector<int> AVLIndex::searchRange(double minVal, double maxVal) const {
    std::vector<int> result;
    if (!numeric) return result;
    rangeHelper(root, minVal, maxVal, result);
    return result;
}

void AVLIndex::inOrderHelper(AVLNode* node, std::vector<int>& out) const {
    if (!node) return;
    inOrderHelper(node->left, out);
    for (int id : node->recordIds) out.push_back(id);
    inOrderHelper(node->right, out);
}

void AVLIndex::reverseInOrderHelper(AVLNode* node, std::vector<int>& out) const {
    if (!node) return;
    reverseInOrderHelper(node->right, out);
    for (int id : node->recordIds) out.push_back(id);
    reverseInOrderHelper(node->left, out);
}

std::vector<int> AVLIndex::getSorted(bool ascending) const {
    std::vector<int> result;
    if (ascending) inOrderHelper(root, result);
    else reverseInOrderHelper(root, result);
    return result;
}

std::vector<int> AVLIndex::getMinMax(bool getMax) const {
    if (!root) return {};
    AVLNode* curr = root;
    if (getMax) {
        while (curr->right) curr = curr->right;
    } else {
        while (curr->left) curr = curr->left;
    }
    return curr->recordIds;
}

void AVLIndex::topKHelper(AVLNode* node, int k, bool highest, std::vector<int>& out) const {
    if (!node || static_cast<int>(out.size()) >= k) return;
    topKHelper(highest ? node->right : node->left, k, highest, out);
    for (int id : node->recordIds) {
        if (static_cast<int>(out.size()) < k) out.push_back(id);
    }
    topKHelper(highest ? node->left : node->right, k, highest, out);
}

std::vector<int> AVLIndex::getTopK(int k, bool highest) const {
    std::vector<int> result;
    if (k <= 0) return result;
    topKHelper(root, k, highest, result);
    return result;
}

void AVLIndex::printTreeVisual(AVLNode* node, const std::string& prefix, bool isLeft) const {
    if (!node) return;
    std::cout << prefix << (isLeft ? "|-- " : "\\-- ");
    if (numeric) std::cout << node->numKey;
    else std::cout << node->strKey;
    std::cout << " (" << node->recordIds.size() << " rec)\n";
    printTreeVisual(node->left, prefix + (isLeft ? "|   " : "    "), true);
    printTreeVisual(node->right, prefix + (isLeft ? "|   " : "    "), false);
}

void AVLIndex::printStats() const {
    std::cout << "AVL Index on '" << fieldName << "' | Nodes: " << nodeCount
              << " | Height: " << getHeight(root) << "\n";
    if (nodeCount > 0 && nodeCount <= 20) {
        std::cout << "Tree Structure:\n";
        printTreeVisual(root, "", false);
    } else if (nodeCount > 20) {
        std::cout << "(Tree structure hidden because node count > 20)\n";
    }
}