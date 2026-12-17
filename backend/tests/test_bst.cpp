#include "test_framework.h"
#include "dsa/bst.h"
#include <vector>

TEST(BSTInsertAndSearch) {
    ExpiryBST tree;
    tree.insert(101, "2027-06-01", 1);
    tree.insert(102, "2027-12-01", 1);
    tree.insert(103, "2027-03-15", 2);

    ASSERT(tree.search("2027-03-15").has_value());
    ASSERT_EQ(103, tree.search("2027-03-15").value());
    ASSERT_EQ(101, tree.search("2027-06-01").value());
    ASSERT_EQ(102, tree.search("2027-12-01").value());
}

TEST(BSTSearchMissing) {
    ExpiryBST tree;
    tree.insert(101, "2027-06-01", 1);
    ASSERT_FALSE(tree.search("2026-01-01").has_value());
}

TEST(BSTFEFOOrder) {
    ExpiryBST tree;
    tree.insert(101, "2027-12-01", 1);
    tree.insert(102, "2027-03-15", 1);
    tree.insert(103, "2027-06-01", 1);
    tree.insert(104, "2027-01-01", 1);

    auto order = tree.getExpiryOrder();
    ASSERT_EQ(4u, order.size());
    ASSERT_EQ(std::string("2027-01-01"), order[0]->expiryDate);
    ASSERT_EQ(std::string("2027-03-15"), order[1]->expiryDate);
    ASSERT_EQ(std::string("2027-06-01"), order[2]->expiryDate);
    ASSERT_EQ(std::string("2027-12-01"), order[3]->expiryDate);
}

TEST(BSTRemove) {
    ExpiryBST tree;
    tree.insert(101, "2027-06-01", 1);
    tree.insert(102, "2027-12-01", 1);
    tree.remove("2027-06-01");
    ASSERT_FALSE(tree.search("2027-06-01").has_value());
    ASSERT_TRUE(tree.search("2027-12-01").has_value());
}

TEST(BSTEmpty) {
    ExpiryBST tree;
    ASSERT_TRUE(tree.empty());
    ASSERT_FALSE(tree.search("2027-01-01").has_value());
}
