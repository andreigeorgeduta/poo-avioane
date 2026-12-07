#ifndef PLAYER_H
#define PLAYER_H

#include <iostream>
#include <string>
#include <vector>
#include <random>
#include "Board.h"
#include "Aircraft.h"
#include "AircraftFactory.h"
#include "Exceptions.h"

class Player {
private:
    std::string name;
    Board ownBoard;
    Board radarBoard;
    std::vector<Aircraft*> fleet;

public:
    Player(const std::string& playerName, int boardSize = 10)
        : name(playerName), ownBoard(boardSize), radarBoard(boardSize) {}

    ~Player() {
        for (Aircraft* plane : fleet) {
            delete plane;
        }
        fleet.clear();
    }

    Player(const Player&) = delete;
    Player& operator=(const Player&) = delete;

    std::string getName() const { return name; }
    int getBoardSize() const { return ownBoard.getSize(); }
    char getOwnCell(int x, int y) const { return ownBoard.getCell(x, y); }
    char getRadarCell(int x, int y) const { return radarBoard.getCell(x, y); }

    void reset() {
        for (Aircraft* plane : fleet) {
            delete plane;
        }
        fleet.clear();
        int sz = ownBoard.getSize();
        ownBoard = Board(sz);
        radarBoard = Board(sz);
    }

    void addAircraft(Aircraft* aircraft) {
        try {
            ownBoard.placeAircraft(*aircraft);
            fleet.push_back(aircraft);
        } catch (...) {
            delete aircraft;
            throw;
        }
    }

    void autoPlaceFleet() {
        reset();
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> posDist(0, ownBoard.getSize() - 1);
        std::uniform_int_distribution<> dirDist(0, 3);

        std::vector<AircraftType> toPlace = {
            AircraftType::BOMBER,
            AircraftType::BOMBER,
            AircraftType::FIGHTER
        };

        Direction dirs[] = { Direction::UP, Direction::DOWN, Direction::LEFT, Direction::RIGHT };

        for (AircraftType type : toPlace) {
            bool placed = false;
            while (!placed) {
                int x = posDist(gen);
                int y = posDist(gen);
                Direction d = dirs[dirDist(gen)];
                try {
                    addAircraft(AircraftFactory::createAircraft(type, x, y, d));
                    placed = true;
                } catch (const GameException&) {
                }
            }
        }
    }

    // Foloseste dynamic_cast pentru a numara tipurile concrete de avioane active
    void getFleetCounts(int& bombers, int& fighters) const {
        bombers = 0;
        fighters = 0;
        for (const Aircraft* plane : fleet) {
            if (!plane->getIsDestroyed()) {
                if (dynamic_cast<const BomberPlane*>(plane) != nullptr) {
                    bombers++;
                } else if (dynamic_cast<const FighterJet*>(plane) != nullptr) {
                    fighters++;
                }
            }
        }
    }

    bool receiveShot(int x, int y) {
        char currentCell = ownBoard.getCell(x, y);

        if (currentCell == 'X' || currentCell == 'O') {
            throw AlreadyAttackedException();
        }

        if (currentCell == '.') {
            ownBoard.setCell(x, y, 'O');
            return false;
        }

        ownBoard.setCell(x, y, 'X');
        for (Aircraft* plane : fleet) {
            if (!plane->getIsDestroyed() && plane->occupiesCell(x, y)) {
                bool justDestroyed = plane->takeHit(x, y);
                if (justDestroyed) {
                    ownBoard.setCell(plane->getHeadX(), plane->getHeadY(), 'X');
                    for (const auto& cell : plane->getBodyCells()) {
                        ownBoard.setCell(cell.first, cell.second, 'X');
                    }
                }
                break;
            }
        }
        return true;
    }

    bool attack(Player& opponent, int x, int y) {
        bool isHit = opponent.receiveShot(x, y);
        radarBoard.setCell(x, y, isHit ? 'X' : 'O');
        return isHit;
    }

    bool hasLost() const {
        for (const Aircraft* plane : fleet) {
            if (!plane->getIsDestroyed()) {
                return false;
            }
        }
        return true;
    }
};

#endif