#ifndef DATABASE_H
#define DATABASE_H

#include "Record.h"
#include "Index.h"
#include <vector>
#include <string>

/**
 * Class: Database
 
 *   - Stores all Spotify records in a std::vector<Record> and handles
 *     loading and saving data to the file.
 *   - Makes sure every record has a unique ID and keeps all indexes
 *     updated whenever a record is added, changed, or deleted.
 *   - Creates and removes HashIndex and AVLIndex objects when needed.
 *   - Chooses the best index to search for data, or searches all records
 *     if no suitable index is available.
 *   - Shows which search method was used.
 */
class Database {
private:
    std::vector<Record> records;
    std::vector<Index*> indexes;
    std::string dataFilePath;

    int findRecordPosById(int id) const;
    Index* findIndex(const std::string& field, bool requireOrdering) const;
    void manualSort(std::vector<Record>& list, const std::string& field, bool ascending) const;

public:
    Database(const std::string& filePath);
    ~Database();

    // F1 & F2: File Persistence & Record Management
    bool loadFromFile();
    bool saveToFile() const;
    bool addRecord(const Record& rec);
    bool updateRecord(int id, const std::string& field, const std::string& newVal);
    bool deleteRecord(int id);
    size_t getRecordCount() const { return records.size(); }

    // F6: Index Management
    bool createIndex(const std::string& type, const std::string& field);
    bool dropIndex(const std::string& type, const std::string& field);
    void listIndexes() const;

    // F7: Query Operations
    std::vector<Record> queryExact(const std::string& field, const std::string& value, std::string& methodUsed) const;
    std::vector<Record> queryRange(const std::string& field, double minVal, double maxVal, std::string& methodUsed) const;
    std::vector<Record> querySort(const std::string& field, bool ascending, std::string& methodUsed) const;
    std::vector<Record> queryMinMax(const std::string& field, bool getMax, std::string& methodUsed) const;
    std::vector<Record> queryTopK(const std::string& field, int k, bool highest, std::string& methodUsed) const;
    std::vector<Record> queryAnd(const std::string& f1, const std::string& op1, const std::string& v1,
                                 const std::string& f2, const std::string& op2, const std::string& v2,
                                 std::string& methodUsed) const;
    void queryStats(const std::string& targetNumericField, const std::string& condField,
                    const std::string& condOp, const std::string& condVal, std::string& methodUsed) const;
};

#endif