#ifndef GAMEMANAGER_H
#define GAMEMANAGER_H

#include <iostream>
#include <string>
#include <cctype>
#include <random>
#include "Player.h"
#include "GameHistory.h"

class GameManager {
private:
    GameHistory<std::string> matchLog;
    int lastBotHitX;
    int lastBotHitY;
    bool botHasTarget;

    // Constructor privat (specific Singleton)
    GameManager() : lastBotHitX(-1), lastBotHitY(-1), botHasTarget(false) {}

    // Transforma un text precum "B4" sau "b4" in coordonate (linie = 1, coloana = 4)
    bool parseCoordinates(const std::string& input, int& x, int& y, int boardSize) const {
        if (input.length() != 2) return false;
        char rowChar = std::toupper(input[0]);
        char colChar = input[1];

        if (rowChar < 'A' || rowChar >= 'A' + boardSize) return false;
        if (colChar < '0' || colChar >= '0' + boardSize) return false;

        x = rowChar - 'A';
        y = colChar - '0';
        return true;
    }

    Direction parseDirection(char dirChar) const {
        switch (std::toupper(dirChar)) {
            case 'U': return Direction::UP;
            case 'D': return Direction::DOWN;
            case 'L': return Direction::LEFT;
            case 'R': return Direction::RIGHT;
            default:  return Direction::UP;
        }
    }

    void setupHumanFleet(Player& human) {
        int choice = 0;
        std::cout << "\nCum doresti sa iti asezi flota (2 Bombardiere + 1 Avion de vanatoare)?\n";
        std::cout << "  1. Plasare automata (rapid)\n";
        std::cout << "  2. Plasare manuala (introduci coordonatele)\n";
        std::cout << "Alege (1 sau 2): ";
        std::cin >> choice;

        if (choice != 2) {
            human.autoPlaceFleet();
            std::cout << "[OK] Flota ta a fost plasata automat!\n";
            return;
        }

        std::vector<std::pair<AircraftType, std::string>> ships = {
            {AircraftType::BOMBER,  "Bombardierul #1 (3 HP, moare instant la lovitura in cap)"},
            {AircraftType::BOMBER,  "Bombardierul #2 (3 HP, moare instant la lovitura in cap)"},
            {AircraftType::FIGHTER, "Avionul de vanatoare (2 HP, forma compacta)"}
        };

        for (const auto& ship : ships) {
            bool placed = false;
            while (!placed) {
                human.displayBoards();
                std::cout << "\nPlaseaza " << ship.second << "\n";
                std::cout << "Introdu coordonata capului (ex: B4) si directia (U=Sus, D=Jos, L=Stanga, R=Dreapta), ex: B4 U -> ";
                
                std::string coordStr;
                char dirChar;
                std::cin >> coordStr >> dirChar;

                int x, y;
                if (!parseCoordinates(coordStr, x, y, human.getBoardSize())) {
                    std::cout << "[EROARE] Coordonata invalida! Foloseste litera A-J si cifra 0-9 (ex: C5).\n";
                    continue;
                }

                Direction dir = parseDirection(dirChar);
                try {
                    human.addAircraft(AircraftFactory::createAircraft(ship.first, x, y, dir));
                    placed = true;
                    std::cout << "[OK] Avion plasat!\n";
                } catch (const GameException& e) {
                    std::cout << e.what() << " Incearca alta pozitie.\n";
                }
            }
        }
    }

    void executeBotTurn(Player& bot, Player& human) {
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> dist(0, human.getBoardSize() - 1);

        int dx[] = {-1, 1, 0, 0};
        int dy[] = {0, 0, -1, 1};

        bool shotFired = false;
        while (!shotFired) {
            int tx = -1, ty = -1;

            // Daca Bot-ul a nimerit ceva anterior, incearca celulele vecine
            if (botHasTarget) {
                for (int k = 0; k < 4; ++k) {
                    int nx = lastBotHitX + dx[k];
                    int ny = lastBotHitY + dy[k];
                    if (nx >= 0 && nx < human.getBoardSize() && ny >= 0 && ny < human.getBoardSize()) {
                        try {
                            bool hit = bot.attack(human, nx, ny);
                            std::string logMsg = bot.getName() + " -> " + char('A' + nx) + std::to_string(ny) + (hit ? " [LOVIT]" : " [RATARE]");
                            matchLog.addEntry(logMsg);
                            if (hit) {
                                lastBotHitX = nx;
                                lastBotHitY = ny;
                            }
                            shotFired = true;
                            break;
                        } catch (const AlreadyAttackedException&) {
                            // Celula vecina deja atacata, trecem la urmatoarea
                        }
                    }
                }
                if (!shotFired) {
                    botHasTarget = false; // Nu mai sunt vecini liberi, revenim la cautare aleatorie
                }
            }

            if (!shotFired) {
                tx = dist(gen);
                ty = dist(gen);
                try {
                    bool hit = bot.attack(human, tx, ty);
                    std::string logMsg = bot.getName() + " -> " + char('A' + tx) + std::to_string(ty) + (hit ? " [LOVIT]" : " [RATARE]");
                    matchLog.addEntry(logMsg);
                    if (hit) {
                        botHasTarget = true;
                        lastBotHitX = tx;
                        lastBotHitY = ty;
                    }
                    shotFired = true;
                } catch (const AlreadyAttackedException&) {
                    // A nimerit o celula deja atacata, alege alta
                }
            }
        }
    }

public:
    // Interzicem copierea instantei Singleton
    GameManager(const GameManager&) = delete;
    GameManager& operator=(const GameManager&) = delete;

    // Punctul unic de acces la instanta GameManager
    static GameManager& getInstance() {
        static GameManager instance;
        return instance;
    }

    void startGame() {
        std::cout << "=========================================\n";
        std::cout << "       BINE AI VENIT LA AVIOANE POO      \n";
        std::cout << "=========================================\n";

        std::string playerName;
        std::cout << "Introdu numele tau de pilot: ";
        std::cin >> playerName;

        Player human(playerName, 10);
        Player bot("AI_Commander", 10);

        setupHumanFleet(human);
        bot.autoPlaceFleet();
        std::cout << "[OK] " << bot.getName() << " si-a pozitionat flota!\n";

        // Bucla principala a jocului
        while (!human.hasLost() && !bot.hasLost()) {
            human.displayBoards();
            human.printFleetStatus();
            bot.printFleetStatus();

            // Tura jucatorului
            bool validShot = false;
            while (!validShot) {
                std::cout << "\nIntrodu coordonatele unde tragi (ex: C4): ";
                std::string shotInput;
                std::cin >> shotInput;

                int x, y;
                if (!parseCoordinates(shotInput, x, y, human.getBoardSize())) {
                    std::cout << "[EROARE] Coordonate invalide! Introdu o litera (A-J) urmata de o cifra (0-9).\n";
                    continue;
                }

                try {
                    bool hit = human.attack(bot, x, y);
                    std::string logMsg = human.getName() + " -> " + char('A' + x) + std::to_string(y) + (hit ? " [LOVIT]" : " [RATARE]");
                    matchLog.addEntry(logMsg);
                    validShot = true;
                } catch (const GameException& e) {
                    std::cout << e.what() << "\n";
                }
            }

            if (bot.hasLost()) break;

            // Tura calculatorului
            executeBotTurn(bot, human);
        }

        // Sfarsitul jocului
        human.displayBoards();
        std::cout << "\n=========================================\n";
        if (bot.hasLost()) {
            std::cout << "   FELICITARI, " << human.getName() << "! AI CASTIGAT!   \n";
        } else {
            std::cout << "   AI PIERDUT! Flota ta a fost distrusa.  \n";
        }
        std::cout << "=========================================\n";

        matchLog.printAll();
    }
};

#endif