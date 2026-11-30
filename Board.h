#ifndef BOARD_H
#define BOARD_H

#include <iostream>
#include "Aircraft.h"
#include "Exceptions.h"

class Board {
private:
    char** grid;
    int size;

    void allocateMemory() {
        grid = new char*[size];
        for (int i = 0; i < size; ++i) {
            grid[i] = new char[size];
            for (int j = 0; j < size; ++j) {
                grid[i][j] = '.'; // '.' reprezinta apa / zona libera
            }
        }
    }

    void freeMemory() {
        if (grid != nullptr) {
            for (int i = 0; i < size; ++i) {
                delete[] grid[i];
            }
            delete[] grid;
            grid = nullptr;
        }
    }

public:
    Board(int boardSize = 10) : size(boardSize), grid(nullptr) {
        allocateMemory();
    }

    ~Board() {
        freeMemory();
    }

    Board(const Board& other) : size(other.size), grid(nullptr) {
        allocateMemory();
        for (int i = 0; i < size; ++i) {
            for (int j = 0; j < size; ++j) {
                this->grid[i][j] = other.grid[i][j];
            }
        }
    }

    Board& operator=(const Board& other) {
        if (this != &other) {
            freeMemory();
            size = other.size;
            allocateMemory();
            for (int i = 0; i < size; ++i) {
                for (int j = 0; j < size; ++j) {
                    this->grid[i][j] = other.grid[i][j];
                }
            }
        }
        return *this;
    }

    // Plaseaza un avion pe tabla si arunca exceptii daca pozitia e invalida
    void placeAircraft(const Aircraft& aircraft) {
        int hx = aircraft.getHeadX();
        int hy = aircraft.getHeadY();
        std::vector<std::pair<int, int>> body = aircraft.getBodyCells();

        // 1. Validam MAI INTAI toate celulele (cap + corp) inainte sa desenam ceva
        if (hx < 0 || hx >= size || hy < 0 || hy >= size) {
            throw OutOfBoundsException();
        }
        if (grid[hx][hy] != '.') {
            throw OverlapException();
        }

        for (const auto& cell : body) {
            int r = cell.first;
            int c = cell.second;
            if (r < 0 || r >= size || c < 0 || c >= size) {
                throw OutOfBoundsException();
            }
            if (grid[r][c] != '.') {
                throw OverlapException();
            }
        }

        // 2. Daca toate celulele sunt valide, le marcam pe matrice
        grid[hx][hy] = 'H'; // Head (Capul avionului)
        for (const auto& cell : body) {
            grid[cell.first][cell.second] = '#'; // Aripi si coada
        }
    }

    // Supraincarcarea operatorului << pentru a printa tabla direct cu std::cout << board;
    friend std::ostream& operator<<(std::ostream& out, const Board& board) {
        out << "   ";
        for (int j = 0; j < board.size; ++j) {
            out << j << " ";
        }
        out << "\n";

        for (int i = 0; i < board.size; ++i) {
            char rowLabel = 'A' + i; // Linii etichetate A, B, C... J
            out << " " << rowLabel << " ";
            for (int j = 0; j < board.size; ++j) {
                out << board.grid[i][j] << " ";
            }
            out << "\n";
        }
        return out;
    }
    int getSize() const { return size; }

    char getCell(int x, int y) const {
        if (x < 0 || x >= size || y < 0 || y >= size) {
            throw OutOfBoundsException();
        }
        return grid[x][y];
    }

    void setCell(int x, int y, char value) {
        if (x < 0 || x >= size || y < 0 || y >= size) {
            throw OutOfBoundsException();
        }
        grid[x][y] = value;
    }
};

#endif