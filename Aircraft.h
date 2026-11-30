#ifndef AIRCRAFT_H
#define AIRCRAFT_H

#include <iostream>
#include <string>
#include <vector>
#include <utility> // pentru std::pair

enum class Direction { UP, DOWN, LEFT, RIGHT };

class Aircraft {
protected:
    std::string name;
    int health;
    int headX;
    int headY;
    Direction dir;
    bool isDestroyed;

    // Functie ajutatoare care roteste coordonatele relative (dx, dy) in functie de directie
    std::pair<int, int> rotateOffset(int dx, int dy) const {
        switch (dir) {
            case Direction::UP:    return {headX + dx, headY + dy};
            case Direction::DOWN:  return {headX - dx, headY - dy};
            case Direction::LEFT:  return {headX + dy, headY + dx};
            case Direction::RIGHT: return {headX + dy, headY - dx};
        }
        return {headX, headY};
    }

public:
    Aircraft(const std::string& aircraftName, int hp, int x, int y, Direction direction)
        : name(aircraftName), health(hp), headX(x), headY(y), dir(direction), isDestroyed(false) {}

    virtual ~Aircraft() {}

    virtual bool takeHit(int hitX, int hitY) = 0;

    // Returneaza lista coordonatelor (linie, coloana) pentru aripi si coada
    virtual std::vector<std::pair<int, int>> getBodyCells() const = 0;

    std::string getName() const { return name; }
    int getHealth() const { return health; }
    bool getIsDestroyed() const { return isDestroyed; }
    int getHeadX() const { return headX; }
    int getHeadY() const { return headY; }
    // Verifica daca avionul ocupa celula (x, y)
    bool occupiesCell(int x, int y) const {
        if (x == headX && y == headY) return true;
        for (const auto& cell : getBodyCells()) {
            if (cell.first == x && cell.second == y) return true;
        }
        return false;
    }
};

// Bombardierul clasic (forma clasica de avion din jocul pe hartie)
class BomberPlane : public Aircraft {
public:
    BomberPlane(int x, int y, Direction direction = Direction::UP)
        : Aircraft("Bombardier Clasic", 3, x, y, direction) {}

    std::vector<std::pair<int, int>> getBodyCells() const override {
        std::vector<std::pair<int, int>> cells;
        // Aripile (5 celule pe randul din spatele capului)
        for (int dy = -2; dy <= 2; ++dy) {
            cells.push_back(rotateOffset(1, dy));
        }
        // Corpul (1 celula)
        cells.push_back(rotateOffset(2, 0));
        // Coada (3 celule)
        for (int dy = -1; dy <= 1; ++dy) {
            cells.push_back(rotateOffset(3, dy));
        }
        return cells;
    }

    bool takeHit(int hitX, int hitY) override {
        if (isDestroyed) return false;
        if (hitX == headX && hitY == headY) {
            health = 0;
            isDestroyed = true;
            std::cout << "[CRITIC] " << name << " lovit in CAP! Distrus instant!\n";
            return true;
        }
        health--;
        std::cout << "[LOVIT] " << name << " avariat! Viata ramasa: " << health << "\n";
        if (health <= 0) {
            isDestroyed = true;
            std::cout << "[DOBORAT] " << name << " s-a prabusit!\n";
            return true;
        }
        return false;
    }
};

// Avion de vanatoare (forma compacta delta, mai usor de strecurat pe harta)
class FighterJet : public Aircraft {
public:
    FighterJet(int x, int y, Direction direction = Direction::UP)
        : Aircraft("Avion de Vanatoare", 2, x, y, direction) {}

    std::vector<std::pair<int, int>> getBodyCells() const override {
        std::vector<std::pair<int, int>> cells;
        // Aripi scurte (3 celule)
        for (int dy = -1; dy <= 1; ++dy) {
            cells.push_back(rotateOffset(1, dy));
        }
        // Dubla coada (2 celule)
        cells.push_back(rotateOffset(2, -1));
        cells.push_back(rotateOffset(2, 1));
        return cells;
    }

    bool takeHit(int hitX, int hitY) override {
        if (isDestroyed) return false;
        health--;
        std::cout << "[LOVIT] " << name << " lovit! Viata ramasa: " << health << "\n";
        if (health <= 0) {
            isDestroyed = true;
            std::cout << "[DOBORAT] " << name << " a fost distrus!\n";
            return true;
        }
        return false;
    }
};

#endif