#ifndef HASH_INDEX_H
#define HASH_INDEX_H

#include "Index.h"
#include <vector>
#include <string>

/**
 * Class: HashIndex
 * Responsibilities:
 *   Implements the Index ADT using a custom separate-chaining hash table.
 *   Provides O(1) average-time exact-match lookups on both text and numeric fields.
 *   Stores a std::vector<int> of Record IDs per unique key to support duplicate values.
 *   Automatically doubles capacity (+1 to stay odd) and rehashes all entries whenever
 *   the load factor (numKeys / bucketCount) exceeds MAX_LOAD_FACTOR (0.75).
 */
class HashIndex : public Index {
private:
    struct HashEntry {
        std::string key;
        std::vector<int> recordIds;
    };

    std::vector<std::vector<HashEntry>> buckets;
    size_t numKeys;
    static constexpr double MAX_LOAD_FACTOR = 0.75;

    std::string normalizeKey(const std::string& rawKey) const;
    size_t hashFunction(const std::string& key, size_t mod) const;
    void rehash();

public:
    HashIndex(const std::string& field, bool isNumeric, size_t initialCapacity = 31);

    std::string getType() const override { return "HASH"; }
    bool supportsOrdering() const override { return false; }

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

#endif