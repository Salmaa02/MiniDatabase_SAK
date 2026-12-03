#ifndef INDEX_H
#define INDEX_H

#include <string>
#include <vector>

/**
 * Class: Index (Abstract Data Type)
 *
 *   - Provides a common interface for HashIndex and AVLIndex.
 *   - Allows the Database and QueryEngine to use different index types
 *     without needing to know how each one works internally.
 *   - Connects field values to the IDs of matching records.
 *     This also handles duplicate values, such as multiple songs
 *     belonging to the "Pop" genre.
 *
 * Design Decision:
 *   - HashIndex does not keep data sorted, so it cannot efficiently
 *     handle range queries, sorting, finding minimum/maximum values,
 *     or top-k queries.
 *   - The supportsOrdering() function indicates whether an index
 *     supports ordered operations.
 *   - HashIndex returns false because it does not support ordering.
 *   - If an ordered query is requested, the Database tries to use
 *     an AVLIndex instead. If no suitable index is available,
 *     it searches through all records.
 */
class Index {
protected:
    std::string fieldName;
    bool numeric;

public:
    Index(const std::string& field, bool isNumeric)
        : fieldName(field), numeric(isNumeric) {}

    virtual ~Index() {}

    std::string getFieldName() const { return fieldName; }
    bool isNumeric() const { return numeric; }

    virtual std::string getType() const = 0;
    virtual bool supportsOrdering() const = 0;

    // Core index maintenance operations
    virtual void insert(const std::string& key, int recordId) = 0;
    virtual void remove(const std::string& key, int recordId) = 0;
    virtual void clear() = 0;

    // Query operations returning lists of matching Record IDs
    virtual std::vector<int> searchExact(const std::string& key) const = 0;
    virtual std::vector<int> searchRange(double minVal, double maxVal) const = 0;
    virtual std::vector<int> getSorted(bool ascending) const = 0;
    virtual std::vector<int> getMinMax(bool getMax) const = 0;
    virtual std::vector<int> getTopK(int k, bool highest) const = 0;

    // Diagnostics & tree/bucket structure display
    virtual void printStats() const = 0;
};

#endif