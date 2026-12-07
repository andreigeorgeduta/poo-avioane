#ifndef GAMEHISTORY_H
#define GAMEHISTORY_H

#include <iostream>
#include <vector>

template <typename T>
class GameHistory {
private:
    std::vector<T> entries;

public:
    void addEntry(const T& entry) {
        entries.push_back(entry);
    }

    size_t size() const {
        return entries.size();
    }

    const std::vector<T>& getEntries() const {
        return entries;
    }

    void clear() {
        entries.clear();
    }

    void printAll() const {
        std::cout << "\n=== ISTORICUL MECIULUI (" << entries.size() << " mutari) ===\n";
        for (size_t i = 0; i < entries.size(); ++i) {
            std::cout << "  " << (i + 1) << ". " << entries[i] << "\n";
        }
    }
};

#endif