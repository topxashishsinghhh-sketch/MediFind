#include "dsa/bst.h"

ExpiryBST::~ExpiryBST() {
    destroyTree(root);
}

void ExpiryBST::destroyTree(BatchNode* node) {
    if (!node) return;
    destroyTree(node->left);
    destroyTree(node->right);
    delete node;
}

void ExpiryBST::clear() {
    destroyTree(root);
    root = nullptr;
}

BatchNode* ExpiryBST::insertNode(BatchNode* node, int batchId, const std::string& expiryDate, int productId) {
    if (!node) return new BatchNode(batchId, expiryDate, productId);
    if (expiryDate < node->expiryDate ||
        (expiryDate == node->expiryDate && batchId < node->batchId)) {
        node->left = insertNode(node->left, batchId, expiryDate, productId);
    } else {
        node->right = insertNode(node->right, batchId, expiryDate, productId);
    }
    return node;
}

BatchNode* ExpiryBST::searchNode(BatchNode* node, const std::string& expiryDate) const {
    if (!node) return nullptr;
    if (expiryDate == node->expiryDate) return node;
    if (expiryDate < node->expiryDate) return searchNode(node->left, expiryDate);
    return searchNode(node->right, expiryDate);
}

void ExpiryBST::inorder(BatchNode* node, std::vector<BatchNode*>& result) const {
    if (!node) return;
    inorder(node->left, result);
    result.push_back(node);
    inorder(node->right, result);
}

BatchNode* ExpiryBST::findMin(BatchNode* node) const {
    while (node && node->left) node = node->left;
    return node;
}

BatchNode* ExpiryBST::removeNode(BatchNode* node, const std::string& expiryDate, int batchIdFilter) {
    if (!node) return nullptr;
    if (expiryDate < node->expiryDate ||
        (expiryDate == node->expiryDate && batchIdFilter != -1 && batchIdFilter < node->batchId)) {
        node->left = removeNode(node->left, expiryDate, batchIdFilter);
    } else if (expiryDate > node->expiryDate ||
               (expiryDate == node->expiryDate && batchIdFilter != -1 && batchIdFilter > node->batchId)) {
        node->right = removeNode(node->right, expiryDate, batchIdFilter);
    } else {
        if (!node->left) {
            BatchNode* temp = node->right;
            delete node;
            return temp;
        }
        if (!node->right) {
            BatchNode* temp = node->left;
            delete node;
            return temp;
        }
        BatchNode* temp = findMin(node->right);
        node->expiryDate = temp->expiryDate;
        node->batchId = temp->batchId;
        node->productId = temp->productId;
        node->right = removeNode(node->right, temp->expiryDate, temp->batchId);
    }
    return node;
}

void ExpiryBST::insert(int batchId, const std::string& expiryDate, int productId) {
    root = insertNode(root, batchId, expiryDate, productId);
}

std::optional<int> ExpiryBST::search(const std::string& expiryDate) const {
    BatchNode* node = searchNode(root, expiryDate);
    if (node) return node->batchId;
    return std::nullopt;
}

void ExpiryBST::remove(const std::string& expiryDate) {
    root = removeNode(root, expiryDate, -1);
}

void ExpiryBST::removeBatch(const std::string& expiryDate, int batchId) {
    root = removeNode(root, expiryDate, batchId);
}

std::vector<BatchNode*> ExpiryBST::getExpiryOrder() const {
    std::vector<BatchNode*> result;
    inorder(root, result);
    return result;
}
