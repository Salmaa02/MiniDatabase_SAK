#ifndef RECORD_H
#define RECORD_H

#include <string>
#include <vector>
#include <iostream>
#include <iomanip>

/**
 * Class: Record
 * Represents one Spotify song in the database.
 *   - Stores 7 facts about each song:
 *     ID, song title, artists, genre, release year,
 *     chart rank, and streams (in millions).
 *   - Provides helper functions to access any field,
 *     making it easier to search and index records.
 *   - Displays song information in an organized table format.
 */
struct Record {
    int id;
    std::string song_title;
    std::string artists;
    std::string genre;
    int release_year;
    std::string chart_rank;
    double streams_millions;

    std::string getFieldAsString(const std::string& fieldName) const {
        if (fieldName == "id") return std::to_string(id);
        if (fieldName == "song_title") return song_title;
        if (fieldName == "artists") return artists;
        if (fieldName == "genre") return genre;
        if (fieldName == "release_year") return std::to_string(release_year);
        if (fieldName == "chart_rank") return chart_rank;
        if (fieldName == "streams_millions") return std::to_string(streams_millions);
        return "";
    }

    double getNumericField(const std::string& fieldName) const {
        if (fieldName == "id") return static_cast<double>(id);
        if (fieldName == "release_year") return static_cast<double>(release_year);
        if (fieldName == "streams_millions") return streams_millions;
        return 0.0;
    }

    // chart_rank is treated as text because values use tier prefixes (e.g., "~1", "~10")
    static bool isNumericField(const std::string& fieldName) {
        return (fieldName == "id" || fieldName == "release_year" || fieldName == "streams_millions");
    }

    static bool isValidField(const std::string& fieldName) {
        return (fieldName == "id" || fieldName == "song_title" || fieldName == "artists" ||
                fieldName == "genre" || fieldName == "release_year" || fieldName == "chart_rank" ||
                fieldName == "streams_millions");
    }

    //printing one Spotify record as a neatly organized row in a table display
    void printRow() const {
        std::cout << "| " << std::setw(4) << std::right << id
                  << " | " << std::setw(24) << std::left << song_title.substr(0, 24)
                  << " | " << std::setw(20) << std::left << artists.substr(0, 20)
                  << " | " << std::setw(14) << std::left << genre.substr(0, 14)
                  << " | " << std::setw(4) << std::right << release_year
                  << " | " << std::setw(4) << std::left << chart_rank.substr(0, 4)
                  << " | " << std::setw(8) << std::right << std::fixed << std::setprecision(3) << streams_millions
                  << " |\n";
    }

    static void printHeader() {
        std::cout << "+------+--------------------------+----------------------+----------------+------+------+----------+\n";
        std::cout << "|  ID  | Song Title               | Artists              | Genre          | Year | Rank | Streams  |\n";
        std::cout << "+------+--------------------------+----------------------+----------------+------+------+----------+\n";
    }

    static void printFooter() {
        std::cout << "+------+--------------------------+----------------------+----------------+------+------+----------+\n";
    }
};

#endif