#include "HashIndex.h"
#include <iostream>
#include <cmath>

HashIndex::HashIndex(const std::string& field, bool isNumeric, size_t initialCapacity)
    : Index(field, isNumeric), buckets(initialCapacity), numKeys(0) {}

// Why normalize numeric keys: "2020" and "2020.0" or "5704.179" from std::to_string
// must map to the identical canonical string so user queries match stored keys.
std::string HashIndex::normalizeKey(const std::string& rawKey) const {
    if (!numeric) return rawKey;
    try {
        double val = std::stod(rawKey);
        return std::to_string(val);
    } catch (...) {
        return rawKey;
    }
}

// Custom hash function: integer bit-mixing for numbers; DJB2 polynomial rolling hash for text.
size_t HashIndex::hashFunction(const std::string& key, size_t mod) const {
    if (numeric) {
        try {
            double val = std::stod(key);
            long long scaled = static_cast<long long>(std::llround(val * 10000.0));
            size_t h = static_cast<size_t>(scaled ^ (scaled >> 16));
            return h % mod;
        } catch (...) {}
    }
    size_t hash = 5381;
    for (char c : key) {
        hash = ((hash << 5) + hash) + static_cast<unsigned char>(c);
    }
    return hash % mod;
}

// Dynamic resizing: keeps average chain length O(1) as records are inserted.
void HashIndex::rehash() {
    size_t newCapacity = buckets.size() * 2 + 1;
    std::vector<std::vector<HashEntry>> newBuckets(newCapacity);
    for (const auto& chain : buckets) {
        for (const auto& entry : chain) {
            size_t idx = hashFunction(entry.key, newCapacity);
            newBuckets[idx].push_back(entry);
        }
    }
    buckets = std::move(newBuckets);
}

void HashIndex::insert(const std::string& rawKey, int recordId) {
    std::string key = normalizeKey(rawKey);
    size_t idx = hashFunction(key, buckets.size());

    for (auto& entry : buckets[idx]) {
        if (entry.key == key) {
            for (int id : entry.recordIds) {
                if (id == recordId) return;
            }
            entry.recordIds.push_back(recordId);
            return;
        }
    }

    HashEntry newEntry;
    newEntry.key = key;
    newEntry.recordIds.push_back(recordId);
    buckets[idx].push_back(newEntry);
    numKeys++;

    if (static_cast<double>(numKeys) / buckets.size() > MAX_LOAD_FACTOR) {
        rehash();
    }
}

void HashIndex::remove(const std::string& rawKey, int recordId) {
    std::string key = normalizeKey(rawKey);
    size_t idx = hashFunction(key, buckets.size());
    auto& chain = buckets[idx];

    for (size_t i = 0; i < chain.size(); ++i) {
        if (chain[i].key == key) {
            auto& ids = chain[i].recordIds;
            for (size_t j = 0; j < ids.size(); ++j) {
                if (ids[j] == recordId) {
                    ids.erase(ids.begin() + j);
                    break;
                }
            }
            if (ids.empty()) {
                chain.erase(chain.begin() + i);
                numKeys--;
            }
            return;
        }
    }
}

void HashIndex::clear() {
    size_t cap = buckets.size();
    buckets.assign(cap, std::vector<HashEntry>());
    numKeys = 0;
}

std::vector<int> HashIndex::searchExact(const std::string& rawKey) const {
    std::string key = normalizeKey(rawKey);
    size_t idx = hashFunction(key, buckets.size());
    for (const auto& entry : buckets[idx]) {
        if (entry.key == key) {
            return entry.recordIds;
        }
    }
    return {};
}

std::vector<int> HashIndex::searchRange(double, double) const { return {}; }
std::vector<int> HashIndex::getSorted(bool) const { return {}; }
std::vector<int> HashIndex::getMinMax(bool) const { return {}; }
std::vector<int> HashIndex::getTopK(int, bool) const { return {}; }

void HashIndex::printStats() const {
    std::cout << "Hash Index on '" << fieldName
              << "' | Unique Keys: " << numKeys
              << " | Buckets: " << buckets.size()
              << " | Load Factor: " << (static_cast<double>(numKeys) / buckets.size()) << "\n";
}