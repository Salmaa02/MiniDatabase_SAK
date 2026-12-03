#include "Database.h"
#include "HashIndex.h"
#include "AVLIndex.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <cmath>

Database::Database(const std::string& filePath) : dataFilePath(filePath) {}

Database::~Database() {
    for (Index* idx : indexes) {
        delete idx;
    }
}

static std::string trimStr(const std::string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

int Database::findRecordPosById(int id) const {
    for (size_t i = 0; i < records.size(); ++i) {
        if (records[i].id == id) return static_cast<int>(i);
    }
    return -1;
}

bool Database::loadFromFile() {
    std::ifstream file(dataFilePath);
    if (!file.is_open()) return false;

    records.clear();
    for (Index* idx : indexes) idx->clear();

    std::string line;
    while (std::getline(file, line)) {
        if (trimStr(line).empty()) continue;

        std::stringstream ss(line);
        std::string token;
        std::vector<std::string> parts;
        while (std::getline(ss, token, '|')) {
            parts.push_back(trimStr(token));
        }

        if (!parts.empty() && parts[0] == "id") continue;

        if (parts.size() >= 7) {
            try {
                Record r;
                r.id = std::stoi(parts[0]);
                r.song_title = parts[1];
                r.artists = parts[2];
                r.genre = parts[3];
                r.release_year = std::stoi(parts[4]);
                r.chart_rank = parts[5];
                r.streams_millions = std::stod(parts[6]);
                if (findRecordPosById(r.id) == -1) {
                    records.push_back(r);
                }
            } catch (...) {}
        }
    }

    for (Index* idx : indexes) {
        for (const auto& r : records) {
            idx->insert(r.getFieldAsString(idx->getFieldName()), r.id);
        }
    }
    return true;
}

bool Database::saveToFile() const {
    std::ofstream file(dataFilePath);
    if (!file.is_open()) return false;

    file << "id|song_title|artists|genre|release_year|chart_rank|streams_millions\n";
    for (const auto& r : records) {
        file << r.id << "|" << r.song_title << "|" << r.artists << "|"
             << r.genre << "|" << r.release_year << "|" << r.chart_rank << "|"
             << r.streams_millions << "\n";
    }
    return true;
}

bool Database::addRecord(const Record& rec) {
    if (findRecordPosById(rec.id) != -1) {
        return false;
    }
    records.push_back(rec);
    for (Index* idx : indexes) {
        idx->insert(rec.getFieldAsString(idx->getFieldName()), rec.id);
    }
    return true;
}

bool Database::updateRecord(int id, const std::string& field, const std::string& newVal) {
    if (field == "id" || !Record::isValidField(field)) return false;
    int pos = findRecordPosById(id);
    if (pos == -1) return false;

    Record& r = records[pos];
    std::string oldFieldStr = r.getFieldAsString(field);

    try {
        if (field == "song_title") r.song_title = newVal;
        else if (field == "artists") r.artists = newVal;
        else if (field == "genre") r.genre = newVal;
        else if (field == "release_year") r.release_year = std::stoi(newVal);
        else if (field == "chart_rank") r.chart_rank = newVal;
        else if (field == "streams_millions") r.streams_millions = std::stod(newVal);
    } catch (...) {
        return false;
    }

    std::string newFieldStr = r.getFieldAsString(field);
    for (Index* idx : indexes) {
        if (idx->getFieldName() == field) {
            idx->remove(oldFieldStr, id);
            idx->insert(newFieldStr, id);
        }
    }
    return true;
}

bool Database::deleteRecord(int id) {
    int pos = findRecordPosById(id);
    if (pos == -1) return false;

    Record target = records[pos];
    for (Index* idx : indexes) {
        idx->remove(target.getFieldAsString(idx->getFieldName()), id);
    }
    records.erase(records.begin() + pos);
    return true;
}

bool Database::createIndex(const std::string& type, const std::string& field) {
    if (!Record::isValidField(field)) return false;
    for (Index* idx : indexes) {
        if (idx->getFieldName() == field && idx->getType() == type) {
            return false;
        }
    }

    Index* newIdx = nullptr;
    bool isNum = Record::isNumericField(field);
    if (type == "HASH") {
        newIdx = new HashIndex(field, isNum);
    } else if (type == "AVL") {
        newIdx = new AVLIndex(field, isNum);
    } else {
        return false;
    }

    for (const auto& r : records) {
        newIdx->insert(r.getFieldAsString(field), r.id);
    }
    indexes.push_back(newIdx);
    return true;
}

bool Database::dropIndex(const std::string& type, const std::string& field) {
    for (size_t i = 0; i < indexes.size(); ++i) {
        if (indexes[i]->getFieldName() == field && indexes[i]->getType() == type) {
            delete indexes[i];
            indexes.erase(indexes.begin() + i);
            return true;
        }
    }
    return false;
}

void Database::listIndexes() const {
    if (indexes.empty()) {
        std::cout << "No active indexes.\n";
        return;
    }
    for (const Index* idx : indexes) {
        idx->printStats();
    }
}

// Routing decision: Prefer HashIndex for exact equality (O(1) vs O(log n)),
// but require supportsOrdering() == true (AVLIndex) for range, sort, min/max, and top-k.
Index* Database::findIndex(const std::string& field, bool requireOrdering) const {
    Index* fallback = nullptr;
    for (Index* idx : indexes) {
        if (idx->getFieldName() == field) {
            if (!requireOrdering) {
                if (idx->getType() == "HASH") return idx;
                fallback = idx;
            } else if (idx->supportsOrdering()) {
                return idx;
            }
        }
    }
    return fallback;
}

// Custom insertion sort implemented manually because std::sort is prohibited.
void Database::manualSort(std::vector<Record>& list, const std::string& field, bool ascending) const {
    bool isNum = Record::isNumericField(field);
    for (size_t i = 1; i < list.size(); ++i) {
        Record keyRec = list[i];
        int j = static_cast<int>(i) - 1;
        while (j >= 0) {
            bool swapNeeded = false;
            if (isNum) {
                double a = list[j].getNumericField(field);
                double b = keyRec.getNumericField(field);
                swapNeeded = ascending ? (a > b) : (a < b);
            } else {
                std::string a = list[j].getFieldAsString(field);
                std::string b = keyRec.getFieldAsString(field);
                swapNeeded = ascending ? (a > b) : (a < b);
            }
            if (swapNeeded) {
                list[j + 1] = list[j];
                j--;
            } else {
                break;
            }
        }
        list[j + 1] = keyRec;
    }
}

std::vector<Record> Database::queryExact(const std::string& field, const std::string& value, std::string& methodUsed) const {
    std::vector<Record> result;
    Index* idx = findIndex(field, false);
    if (idx) {
        methodUsed = "Used " + idx->getType() + " Index on '" + field + "'";
        std::vector<int> ids = idx->searchExact(value);
        for (int id : ids) {
            int pos = findRecordPosById(id);
            if (pos != -1) result.push_back(records[pos]);
        }
        return result;
    }

    methodUsed = "Full Table Scan on '" + field + "'";
    bool isNum = Record::isNumericField(field);
    for (const auto& r : records) {
        if (isNum) {
            try {
                if (std::abs(r.getNumericField(field) - std::stod(value)) < 1e-9) {
                    result.push_back(r);
                }
            } catch (...) {}
        } else {
            if (r.getFieldAsString(field) == value) result.push_back(r);
        }
    }
    return result;
}

std::vector<Record> Database::queryRange(const std::string& field, double minVal, double maxVal, std::string& methodUsed) const {
    std::vector<Record> result;
    Index* idx = findIndex(field, true);
    if (idx) {
        methodUsed = "Used AVL Index on '" + field + "'";
        std::vector<int> ids = idx->searchRange(minVal, maxVal);
        for (int id : ids) {
            int pos = findRecordPosById(id);
            if (pos != -1) result.push_back(records[pos]);
        }
        return result;
    }

    methodUsed = "Full Table Scan on '" + field + "'";
    for (const auto& r : records) {
        double v = r.getNumericField(field);
        if (v >= minVal - 1e-9 && v <= maxVal + 1e-9) result.push_back(r);
    }
    return result;
}

std::vector<Record> Database::querySort(const std::string& field, bool ascending, std::string& methodUsed) const {
    std::vector<Record> result;
    Index* idx = findIndex(field, true);
    if (idx) {
        methodUsed = "Used AVL Index on '" + field + "'";
        std::vector<int> ids = idx->getSorted(ascending);
        for (int id : ids) {
            int pos = findRecordPosById(id);
            if (pos != -1) result.push_back(records[pos]);
        }
        return result;
    }

    methodUsed = "Full Table Scan + Custom Sort on '" + field + "'";
    result = records;
    manualSort(result, field, ascending);
    return result;
}

std::vector<Record> Database::queryMinMax(const std::string& field, bool getMax, std::string& methodUsed) const {
    std::vector<Record> result;
    Index* idx = findIndex(field, true);
    if (idx) {
        methodUsed = "Used AVL Index on '" + field + "'";
        std::vector<int> ids = idx->getMinMax(getMax);
        for (int id : ids) {
            int pos = findRecordPosById(id);
            if (pos != -1) result.push_back(records[pos]);
        }
        return result;
    }

    methodUsed = "Full Table Scan on '" + field + "'";
    if (records.empty()) return result;
    bool isNum = Record::isNumericField(field);
    size_t bestIdx = 0;

    for (size_t i = 1; i < records.size(); ++i) {
        if (isNum) {
            double a = records[i].getNumericField(field);
            double b = records[bestIdx].getNumericField(field);
            if (getMax ? (a > b) : (a < b)) bestIdx = i;
        } else {
            std::string a = records[i].getFieldAsString(field);
            std::string b = records[bestIdx].getFieldAsString(field);
            if (getMax ? (a > b) : (a < b)) bestIdx = i;
        }
    }

    for (const auto& r : records) {
        if (isNum) {
            if (std::abs(r.getNumericField(field) - records[bestIdx].getNumericField(field)) < 1e-9)
                result.push_back(r);
        } else {
            if (r.getFieldAsString(field) == records[bestIdx].getFieldAsString(field))
                result.push_back(r);
        }
    }
    return result;
}

std::vector<Record> Database::queryTopK(const std::string& field, int k, bool highest, std::string& methodUsed) const {
    std::vector<Record> result;
    Index* idx = findIndex(field, true);
    if (idx) {
        methodUsed = "Used AVL Index on '" + field + "'";
        std::vector<int> ids = idx->getTopK(k, highest);
        for (int id : ids) {
            int pos = findRecordPosById(id);
            if (pos != -1) result.push_back(records[pos]);
        }
        return result;
    }

    methodUsed = "Full Table Scan + Custom Sort on '" + field + "'";
    std::vector<Record> sorted = records;
    manualSort(sorted, field, !highest);
    for (int i = 0; i < k && i < static_cast<int>(sorted.size()); ++i) {
        result.push_back(sorted[i]);
    }
    return result;
}

static bool matchCondition(const Record& r, const std::string& field, const std::string& op, const std::string& val) {
    if (Record::isNumericField(field)) {
        double recVal = r.getNumericField(field);
        double target = 0.0;
        try { target = std::stod(val); } catch (...) { return false; }
        if (op == "=") return std::abs(recVal - target) < 1e-9;
        if (op == ">") return recVal > target;
        if (op == "<") return recVal < target;
        if (op == ">=") return recVal >= target - 1e-9;
        if (op == "<=") return recVal <= target + 1e-9;
        return false;
    } else {
        std::string recVal = r.getFieldAsString(field);
        if (op == "=") return recVal == val;
        return false;
    }
}

std::vector<Record> Database::queryAnd(const std::string& f1, const std::string& op1, const std::string& v1,
                                       const std::string& f2, const std::string& op2, const std::string& v2,
                                       std::string& methodUsed) const {
    std::vector<Record> candidates;
    if (op1 == "=" && findIndex(f1, false)) {
        candidates = queryExact(f1, v1, methodUsed);
        methodUsed += " (filtered by " + f2 + ")";
    } else if (op2 == "=" && findIndex(f2, false)) {
        candidates = queryExact(f2, v2, methodUsed);
        methodUsed += " (filtered by " + f1 + ")";
    } else {
        candidates = records;
        methodUsed = "Full Table Scan (compound condition)";
    }

    std::vector<Record> result;
    for (const auto& r : candidates) {
        if (matchCondition(r, f1, op1, v1) && matchCondition(r, f2, op2, v2)) {
            result.push_back(r);
        }
    }
    return result;
}

void Database::queryStats(const std::string& targetNumericField, const std::string& condField,
                          const std::string& condOp, const std::string& condVal, std::string& methodUsed) const {
    std::vector<Record> candidates;
    if (condOp == "=" && findIndex(condField, false)) {
        candidates = queryExact(condField, condVal, methodUsed);
    } else {
        candidates = records;
        methodUsed = "Full Table Scan on '" + condField + "'";
    }

    int count = 0;
    double sum = 0.0;
    for (const auto& r : candidates) {
        if (matchCondition(r, condField, condOp, condVal)) {
            sum += r.getNumericField(targetNumericField);
            count++;
        }
    }

    std::cout << "[" << methodUsed << "]\n";
    if (count == 0) {
        std::cout << "Count: 0 | Average " << targetNumericField << ": N/A\n";
    } else {
        std::cout << "Count: " << count << " | Average " << targetNumericField << ": "
                  << (sum / count) << "\n";
    }
}