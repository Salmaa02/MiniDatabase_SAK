#include "QueryEngine.h"
#include <iostream>
#include <fstream>
#include <cctype>
#include <chrono>

QueryEngine::QueryEngine(Database& database) : db(database) {}

std::string QueryEngine::toUpper(const std::string& s) const {
    std::string res = s;
    for (char& c : res) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return res;
}

std::vector<std::string> QueryEngine::tokenize(const std::string& line) const {
    std::vector<std::string> tokens;
    std::string current;
    bool inQuotes = false;

    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (c == '"') {
            inQuotes = !inQuotes;
        } else if (std::isspace(static_cast<unsigned char>(c)) && !inQuotes) {
            if (!current.empty()) {
                tokens.push_back(current);
                current.clear();
            }
        } else {
            current += c;
        }
    }
    if (!current.empty()) tokens.push_back(current);
    return tokens;
}

void QueryEngine::displayRecords(const std::vector<Record>& list, const std::string& methodUsed, double elapsedUs) const {
    std::cout << "[" << methodUsed << " | Time: " << elapsedUs << " us] -> "
              << list.size() << " record(s) found.\n";
    if (list.empty()) return;

    Record::printHeader();
    for (const auto& r : list) {
        r.printRow();
    }
    Record::printFooter();
}

void QueryEngine::printHelp() const {
    std::cout << "\n==================== MINI-DB QUERY LANGUAGE REFERENCE ====================\n"
              << "Fields: id, song_title, artists, genre, release_year, chart_rank, streams_millions\n"
              << "1.  FIND <field> = <value>                        | Ex: FIND artists = \"The Weeknd\"\n"
              << "2.  RANGE <num_field> <min> <max>                 | Ex: RANGE streams_millions 4000 6000\n"
              << "3.  SORT <field> <ASC|DESC>                       | Ex: SORT release_year DESC\n"
              << "4.  MIN <field> / MAX <field>                     | Ex: MAX streams_millions\n"
              << "5.  TOP <k> <field> <HIGH|LOW>                    | Ex: TOP 5 streams_millions HIGH\n"
              << "6.  AND <f1> <op1> <v1> <f2> <op2> <v2>           | Ex: AND genre = \"Pop\" release_year >= 2020\n"
              << "7.  STATS <num_field> WHERE <f> <op> <v>          | Ex: STATS streams_millions WHERE genre = \"Hip-Hop\"\n"
              << "8.  ADD <id> <title> <artists> <genre> <yr> <rank> <st> | Ex: ADD 301 \"Levitating\" \"Dua Lipa\" \"Pop\" 2020 \"~1\" 2800.0\n"
              << "9.  UPDATE <id> <field> <new_value>               | Ex: UPDATE 301 streams_millions 2800.500\n"
              << "10. DELETE <id>                                   | Ex: DELETE 301\n"
              << "11. SAVE                                          | Ex: SAVE\n"
              << "12. CREATE_INDEX <HASH|AVL> <field>               | Ex: CREATE_INDEX AVL streams_millions\n"
              << "13. DROP_INDEX <HASH|AVL> <field>                 | Ex: DROP_INDEX HASH genre\n"
              << "14. INDEXES                                       | Ex: INDEXES\n"
              << "15. RUN <filepath>                                | Ex: RUN data/commands.txt\n"
              << "16. HELP / EXIT                                   | Ex: HELP\n"
              << "==========================================================================\n\n";
}

bool QueryEngine::executeCommand(const std::string& rawLine) {
    size_t firstNonSpace = rawLine.find_first_not_of(" \t\r\n");
    if (firstNonSpace == std::string::npos || rawLine[firstNonSpace] == '#') return true;

    std::vector<std::string> tokens = tokenize(rawLine);
    if (tokens.empty()) return true;

    std::string cmd = toUpper(tokens[0]);

    if (cmd == "EXIT") {
        return false;
    } else if (cmd == "HELP") {
        printHelp();
    } else if (cmd == "SAVE") {
        if (db.saveToFile()) std::cout << "Dataset saved successfully.\n";
        else std::cout << "Error: Could not save dataset.\n";
    } else if (cmd == "INDEXES") {
        db.listIndexes();
    } else if (cmd == "FIND") {
        if (tokens.size() != 4 || tokens[2] != "=" || !Record::isValidField(tokens[1])) {
            std::cout << "Error: Invalid syntax. Usage: FIND <field> = <value>\n";
            return true;
        }
        std::string method;
        auto start = std::chrono::high_resolution_clock::now();
        auto res = db.queryExact(tokens[1], tokens[3], method);
        auto end = std::chrono::high_resolution_clock::now();
        double us = std::chrono::duration<double, std::micro>(end - start).count();
        displayRecords(res, method, us);
    } else if (cmd == "RANGE") {
        if (tokens.size() != 4 || !Record::isNumericField(tokens[1])) {
            std::cout << "Error: Invalid syntax or non-numeric field. Usage: RANGE <num_field> <min> <max>\n";
            return true;
        }
        try {
            double lo = std::stod(tokens[2]);
            double hi = std::stod(tokens[3]);
            std::string method;
            auto start = std::chrono::high_resolution_clock::now();
            auto res = db.queryRange(tokens[1], lo, hi, method);
            auto end = std::chrono::high_resolution_clock::now();
            double us = std::chrono::duration<double, std::micro>(end - start).count();
            displayRecords(res, method, us);
        } catch (...) {
            std::cout << "Error: Range bounds must be valid numbers.\n";
        }
    } else if (cmd == "SORT") {
        if (tokens.size() != 3 || !Record::isValidField(tokens[1])) {
            std::cout << "Error: Invalid syntax. Usage: SORT <field> <ASC|DESC>\n";
            return true;
        }
        std::string dir = toUpper(tokens[2]);
        if (dir != "ASC" && dir != "DESC") {
            std::cout << "Error: Sort direction must be ASC or DESC.\n";
            return true;
        }
        std::string method;
        auto start = std::chrono::high_resolution_clock::now();
        auto res = db.querySort(tokens[1], dir == "ASC", method);
        auto end = std::chrono::high_resolution_clock::now();
        double us = std::chrono::duration<double, std::micro>(end - start).count();
        displayRecords(res, method, us);
    } else if (cmd == "MIN" || cmd == "MAX") {
        if (tokens.size() != 2 || !Record::isValidField(tokens[1])) {
            std::cout << "Error: Invalid syntax. Usage: MIN <field> or MAX <field>\n";
            return true;
        }
        std::string method;
        auto start = std::chrono::high_resolution_clock::now();
        auto res = db.queryMinMax(tokens[1], cmd == "MAX", method);
        auto end = std::chrono::high_resolution_clock::now();
        double us = std::chrono::duration<double, std::micro>(end - start).count();
        displayRecords(res, method, us);
    } else if (cmd == "TOP") {
        if (tokens.size() != 4 || !Record::isValidField(tokens[2])) {
            std::cout << "Error: Invalid syntax. Usage: TOP <k> <field> <HIGH|LOW>\n";
            return true;
        }
        try {
            int k = std::stoi(tokens[1]);
            std::string dir = toUpper(tokens[3]);
            if (k <= 0 || (dir != "HIGH" && dir != "LOW")) {
                std::cout << "Error: k must be > 0 and direction must be HIGH or LOW.\n";
                return true;
            }
            std::string method;
            auto start = std::chrono::high_resolution_clock::now();
            auto res = db.queryTopK(tokens[2], k, dir == "HIGH", method);
            auto end = std::chrono::high_resolution_clock::now();
            double us = std::chrono::duration<double, std::micro>(end - start).count();
            displayRecords(res, method, us);
        } catch (...) {
            std::cout << "Error: k must be an integer.\n";
        }
    } else if (cmd == "AND") {
        if (tokens.size() != 7 || !Record::isValidField(tokens[1]) || !Record::isValidField(tokens[4])) {
            std::cout << "Error: Invalid syntax. Usage: AND <f1> <op1> <v1> <f2> <op2> <v2>\n";
            return true;
        }
        std::string method;
        auto start = std::chrono::high_resolution_clock::now();
        auto res = db.queryAnd(tokens[1], tokens[2], tokens[3],
                               tokens[4], tokens[5], tokens[6], method);
        auto end = std::chrono::high_resolution_clock::now();
        double us = std::chrono::duration<double, std::micro>(end - start).count();
        displayRecords(res, method, us);
    } else if (cmd == "STATS") {
        if (tokens.size() != 6 || toUpper(tokens[2]) != "WHERE" ||
            !Record::isNumericField(tokens[1]) || !Record::isValidField(tokens[3])) {
            std::cout << "Error: Invalid syntax. Usage: STATS <num_field> WHERE <field> <op> <value>\n";
            return true;
        }
        std::string method;
        db.queryStats(tokens[1], tokens[3], tokens[4], tokens[5], method);
    } else if (cmd == "ADD") {
        if (tokens.size() != 8) {
            std::cout << "Error: Invalid syntax. Usage: ADD <id> <song_title> <artists> <genre> <release_year> <chart_rank> <streams_millions>\n";
            return true;
        }
        try {
            Record r;
            r.id = std::stoi(tokens[1]);
            r.song_title = tokens[2];
            r.artists = tokens[3];
            r.genre = tokens[4];
            r.release_year = std::stoi(tokens[5]);
            r.chart_rank = tokens[6];
            r.streams_millions = std::stod(tokens[7]);
            if (db.addRecord(r)) std::cout << "Record ID " << r.id << " added.\n";
            else std::cout << "Error: Record ID " << r.id << " already exists.\n";
        } catch (...) {
            std::cout << "Error: Invalid numeric values in ADD command.\n";
        }
    } else if (cmd == "UPDATE") {
        if (tokens.size() != 4) {
            std::cout << "Error: Invalid syntax. Usage: UPDATE <id> <field> <new_value>\n";
            return true;
        }
        try {
            int id = std::stoi(tokens[1]);
            if (db.updateRecord(id, tokens[2], tokens[3])) std::cout << "Record ID " << id << " updated.\n";
            else std::cout << "Error: Could not update record (invalid ID, field, or value).\n";
        } catch (...) {
            std::cout << "Error: ID must be an integer.\n";
        }
    } else if (cmd == "DELETE") {
        if (tokens.size() != 2) {
            std::cout << "Error: Invalid syntax. Usage: DELETE <id>\n";
            return true;
        }
        try {
            int id = std::stoi(tokens[1]);
            if (db.deleteRecord(id)) std::cout << "Record ID " << id << " deleted.\n";
            else std::cout << "Error: Record ID " << id << " not found.\n";
        } catch (...) {
            std::cout << "Error: ID must be an integer.\n";
        }
    } else if (cmd == "CREATE_INDEX") {
        if (tokens.size() != 3) {
            std::cout << "Error: Invalid syntax. Usage: CREATE_INDEX <HASH|AVL> <field>\n";
            return true;
        }
        std::string type = toUpper(tokens[1]);
        if (db.createIndex(type, tokens[2])) {
            std::cout << type << " index created on '" << tokens[2] << "'.\n";
        } else {
            std::cout << "Error: Could not create index (invalid type/field or already exists).\n";
        }
    } else if (cmd == "DROP_INDEX") {
        if (tokens.size() != 3) {
            std::cout << "Error: Invalid syntax. Usage: DROP_INDEX <HASH|AVL> <field>\n";
            return true;
        }
        std::string type = toUpper(tokens[1]);
        if (db.dropIndex(type, tokens[2])) {
            std::cout << type << " index dropped from '" << tokens[2] << "'.\n";
        } else {
            std::cout << "Error: Index not found.\n";
        }
    } else if (cmd == "RUN") {
        if (tokens.size() != 2) {
            std::cout << "Error: Invalid syntax. Usage: RUN <filepath>\n";
            return true;
        }
        runBatchFile(tokens[1]);
    } else {
        std::cout << "Error: Unknown command '" << tokens[0] << "'. Type HELP for syntax.\n";
    }

    return true;
}

void QueryEngine::runBatchFile(const std::string& filePath) {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        std::cout << "Error: Could not open command file '" << filePath << "'.\n";
        return;
    }

    std::cout << "=== Executing batch file: " << filePath << " ===\n";
    std::string line;
    int lineNum = 0;
    while (std::getline(file, line)) {
        lineNum++;
        size_t first = line.find_first_not_of(" \t\r\n");
        if (first == std::string::npos || line[first] == '#') continue;
        std::cout << "\n[Line " << lineNum << "] > " << line << "\n";
        if (!executeCommand(line)) break;
    }
    std::cout << "=== Batch execution finished ===\n";
}