#ifndef QUERY_ENGINE_H
#define QUERY_ENGINE_H

#include "Database.h"
#include <string>
#include <vector>

/**
 * Class: QueryEngine
 * Responsibilities:
 *   Tokenizes and parses user commands (including quoted multi-word strings).
 *   Validates input safely so malformed commands print clear error messages
 *   without crashing or looping infinitely.
 *   Measures query execution time in microseconds using std::chrono so users
 *   can compare indexed queries against full table scans.
 *   Supports both interactive REPL mode and batch script execution via RUN.
 */
class QueryEngine {
private:
    Database& db;

    std::vector<std::string> tokenize(const std::string& line) const;
    std::string toUpper(const std::string& s) const;
    void displayRecords(const std::vector<Record>& list, const std::string& methodUsed, double elapsedUs) const;

public:
    QueryEngine(Database& database);

    bool executeCommand(const std::string& rawLine);
    void runBatchFile(const std::string& filePath);
    void printHelp() const;
};

#endif