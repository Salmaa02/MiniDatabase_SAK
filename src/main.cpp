/*
================================================================================
CSCE 1101 - Fundamentals of Computing II | Assignment 3: Mini Database
================================================================================
Team Members, AUC IDs & Contributions:
1. Salma Mohammed Amin - 900253077 (Dataset spotify.csv, Record.h, Database.h/.cpp)
2. Kenzy Louay - 900252314 (Index ADT Index.h, HashIndex.h/.cpp, QueryEngine.h/.cpp)
3. Amenah Ahmed - 900252442 (AVLIndex.h/.cpp, main.cpp, data/commands.txt)

Dataset Description & Sources:
Topic: Spotify Most-Streamed Tracks Dataset (300 real tracks)
Fields:
  - id (numeric, integer primary key, 1..300)
  - song_title (text, track name)
  - artists (text, performing artist(s))
  - genre (text, primary music genre)
  - release_year (numeric, year of release)
  - chart_rank (text, peak chart tier ex: ~1, ~5, ~10)
  - streams_millions (numeric, total Spotify streams in millions)
Format: Pipe-delimited text file (data/spotify.csv)
Sources: Public Spotify Global Chart streaming totals (AI collection thread
submitted alongside repository ).

Program Overview & Index ADT Architecture:
The Database class holds all Record structs in a std::vector<Record> and
maintains a polymorphic std::vector<Index*> of active indexes. Every CRUD
operation automatically updates all active indexes. QueryEngine parses user
commands, times query execution, and delegates queries to Database, which
routes queries to a suitable Index or falls back to a full table scan.

Text Diagram of Index ADT:
                  <<abstract>> Index
                  - fieldName: string
                  - numeric: bool
                  + insert(key, recordId)
                  + remove(key, recordId)
                  + searchExact(key)
                  + searchRange(min, max)
                  + getSorted(ascending)
                  + getMinMax(getMax)
                  + getTopK(k, highest)
                        /        \
               HashIndex          AVLIndex
               - buckets: vector  - root: AVLNode*
               - numKeys: size_t  - nodeCount: int
               + rehash()         + rotateLeft/Right()

Feature Map (F1-F8):
  F1 (Dataset):          data/spotify.csv, Database::loadFromFile (Database.cpp)
  F2 (Record CRUD):      Database::addRecord, updateRecord, deleteRecord, saveToFile (Database.cpp)
  F3 (Index ADT):        Index class (Index.h)
  F4 (Hash Index):       HashIndex class (HashIndex.h, HashIndex.cpp)
  F5 (AVL Index):        AVLIndex class (AVLIndex.h, AVLIndex.cpp)
  F6 (Index Management): Database::createIndex, dropIndex, findIndex (Database.cpp)
  F7 (Query Language):   QueryEngine::executeCommand, runBatchFile (QueryEngine.cpp)
  F8 (User Interface):   Console REPL & formatted tables in main.cpp & Record.h

Query Language Reference:
  FIND <field> = <value>                        -> FIND artists = "The Weeknd"
  RANGE <num_field> <min> <max>                 -> RANGE streams_millions 4000 6000
  SORT <field> <ASC|DESC>                       -> SORT release_year DESC
  MIN <field> / MAX <field>                     -> MAX streams_millions
  TOP <k> <field> <HIGH|LOW>                    -> TOP 5 streams_millions HIGH
  AND <f1> <op1> <v1> <f2> <op2> <v2>           -> AND genre = "Pop" release_year >= 2020
  STATS <num_field> WHERE <f> <op> <v>          -> STATS streams_millions WHERE genre = "Hip-Hop"
  ADD <id> <title> <artists> <genre> <yr> <rank> <st> -> ADD 301 "Test Song" "Artist" "Pop" 2025 "~1" 2500.5
  UPDATE <id> <field> <new_value>               -> UPDATE 301 streams_millions 2600.0
  DELETE <id>                                   -> DELETE 301
  SAVE                                          -> SAVE
  CREATE_INDEX <HASH|AVL> <field>               -> CREATE_INDEX AVL streams_millions
  DROP_INDEX <HASH|AVL> <field>                 -> DROP_INDEX HASH genre
  INDEXES                                       -> INDEXES
  RUN <filepath>                                -> RUN data/commands.txt
  HELP / EXIT                                   -> HELP

Compilation & Running Instructions:
  From the MiniDatabase/ root folder:
    g++ -std=c++17 -Wall src/*.cpp -o minidb
    ./minidb

Known Limitations:
  - String values containing spaces must be enclosed in double quotes ("...").
  - Compound AND queries support two conditions at a time.
================================================================================
*/

#include "Database.h"
#include "QueryEngine.h"
#include <iostream>
#include <string>

int main() {
    const std::string DEFAULT_DATASET = "data/spotify.csv";
    Database db(DEFAULT_DATASET);

    if (db.loadFromFile()) {
        std::cout << "Loaded " << db.getRecordCount() << " records from " << DEFAULT_DATASET << ".\n";
    } else {
        std::cout << "Warning: Could not open " << DEFAULT_DATASET << ". Starting with empty database.\n";
    }

    QueryEngine engine(db);
    std::cout << "Welcome to MiniDB! Type HELP for commands or EXIT to quit.\n";

    std::string line;
    while (true) {
        std::cout << "\nminidb> ";
        if (!std::getline(std::cin, line)) break;
        if (!engine.executeCommand(line)) break;
    }

    std::cout << "Goodbye!\n";
    return 0;
}