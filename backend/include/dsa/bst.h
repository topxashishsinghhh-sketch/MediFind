#pragma once
#include <string>
#include <optional>
#include <vector>

// Custom Binary Search Tree - Batch expiry-date indexing
// In-order traversal yields FEFO (First Expired, First Out) order.
struct BatchNode {
    int batchId;
    std::string expiryDate; // YYYY-MM-DD format
    int productId;
    BatchNode* left;
    BatchNode* right;

    BatchNode(int bid, const std::string& exp, int pid)
        : batchId(bid), expiryDate(exp), productId(pid), left(nullptr), right(nullptr) {}
};

class ExpiryBST {
private:
    BatchNode* root;

    void destroyTree(BatchNode* node);
    BatchNode* insertNode(BatchNode* node, int batchId, const std::string& expiryDate, int productId);
    BatchNode* searchNode(BatchNode* node, const std::string& expiryDate) const;
    void inorder(BatchNode* node, std::vector<BatchNode*>& result) const;
    BatchNode* findMin(BatchNode* node) const;
    BatchNode* removeNode(BatchNode* node, const std::string& expiryDate, int batchIdFilter);

public:
    ExpiryBST() : root(nullptr) {}
    ~ExpiryBST();

    ExpiryBST(const ExpiryBST&) = delete;
    ExpiryBST& operator=(const ExpiryBST&) = delete;

    void insert(int batchId, const std::string& expiryDate, int productId);
    std::optional<int> search(const std::string& expiryDate) const;
    void remove(const std::string& expiryDate);
    void removeBatch(const std::string& expiryDate, int batchId);
    void clear();

    std::vector<BatchNode*> getExpiryOrder() const;
    bool empty() const { return root == nullptr; }
};
