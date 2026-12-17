#include "test_framework.h"
#include "dsa/hash_table.h"
#include <string>

TEST(HashTableInsertAndSearchInt) {
    HashTable<int, std::string> table;
    table.insert(1, "one");
    table.insert(2, "two");
    table.insert(3, "three");

    ASSERT(table.search(1).has_value());
    ASSERT_EQ(std::string("one"), table.search(1).value());
    ASSERT_EQ(std::string("two"), table.search(2).value());
    ASSERT_EQ(std::string("three"), table.search(3).value());
}

TEST(HashTableSearchMissing) {
    HashTable<int, std::string> table;
    table.insert(1, "one");
    ASSERT_FALSE(table.search(99).has_value());
}

TEST(HashTableUpdateExistingKey) {
    HashTable<int, std::string> table;
    table.insert(1, "one");
    table.insert(1, "ONE");
    ASSERT_EQ(std::string("ONE"), table.search(1).value());
    ASSERT_EQ(1u, table.size());
}

TEST(HashTableRemove) {
    HashTable<int, std::string> table;
    table.insert(1, "one");
    table.insert(2, "two");
    ASSERT_TRUE(table.remove(1));
    ASSERT_FALSE(table.search(1).has_value());
    ASSERT_TRUE(table.search(2).has_value());
    ASSERT_EQ(1u, table.size());
}

TEST(HashTableRemoveMissing) {
    HashTable<int, std::string> table;
    table.insert(1, "one");
    ASSERT_FALSE(table.remove(99));
}

TEST(HashTableStringKeys) {
    HashTable<std::string, int> table;
    table.insert("paracetamol", 101);
    table.insert("amoxicillin", 102);
    ASSERT_EQ(101, table.search("paracetamol").value());
    ASSERT_EQ(102, table.search("amoxicillin").value());
    ASSERT_FALSE(table.search("ibuprofen").has_value());
}

TEST(HashTableRehash) {
    HashTable<int, int> table;
    for (int i = 0; i < 50; ++i) {
        table.insert(i, i * 10);
    }
    ASSERT_EQ(50u, table.size());
    for (int i = 0; i < 50; ++i) {
        ASSERT_TRUE(table.search(i).has_value());
        ASSERT_EQ(i * 10, table.search(i).value());
    }
}

TEST(HashTableEmpty) {
    HashTable<int, int> table;
    ASSERT_TRUE(table.empty());
    ASSERT_EQ(0u, table.size());
}
