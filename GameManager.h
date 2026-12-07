#ifndef GAMEMANAGER_H
#define GAMEMANAGER_H

#include <string>
#include <vector>
#include <random>
#include "raylib.h"
#include "Player.h"
#include "GameHistory.h"

enum class GamePhase {
    SETUP,
    PLAYER_TURN,
    BOT_THINKING,
    GAME_OVER
};

class GameManager {
private:
    GameHistory<std::string> matchLog;
    GamePhase phase;
    Direction currentDir;
    int shipsPlaced;
    std::string statusBanner;
    Color statusColor;

    int lastBotHitX;
    int lastBotHitY;
    bool botHasTarget;
    float botTimer;
    bool playerWon;

    // Dimensiuni UI
    static constexpr int SCREEN_W = 1100;
    static constexpr int SCREEN_H = 730;
    static constexpr int CELL_SIZE = 42;
    static constexpr int LEFT_GRID_X = 65;
    static constexpr int RIGHT_GRID_X = 615;
    static constexpr int GRID_Y = 165;

    GameManager()
        : phase(GamePhase::SETUP),
          currentDir(Direction::UP),
          shipsPlaced(0),
          statusBanner("Plaseaza Bombardier #1 (Click Stanga = Pune, R / Click Dreapta = Roteste)"),
          statusColor(SKYBLUE),
          lastBotHitX(-1),
          lastBotHitY(-1),
          botHasTarget(false),
          botTimer(0.0f),
          playerWon(false) {}

    void resetMatch(Player& human, Player& bot) {
        human.reset();
        bot.autoPlaceFleet();
        matchLog.clear();
        phase = GamePhase::SETUP;
        currentDir = Direction::UP;
        shipsPlaced = 0;
        lastBotHitX = -1;
        lastBotHitY = -1;
        botHasTarget = false;
        botTimer = 0.0f;
        playerWon = false;
        statusBanner = "Plaseaza Bombardier #1 (Click Stanga = Pune, R / Click Dreapta = Roteste)";
        statusColor = SKYBLUE;
    }

    AircraftType getNextShipType() const {
        if (shipsPlaced < 2) return AircraftType::BOMBER;
        return AircraftType::FIGHTER;
    }

    std::string getNextShipLabel() const {
        if (shipsPlaced == 0) return "Bombardier #1 (3 HP, cap critic)";
        if (shipsPlaced == 1) return "Bombardier #2 (3 HP, cap critic)";
        return "Avion de Vanatoare (2 HP, compact)";
    }

    // Calculeaza celulele de previzualizare si verifica daca pozitia este valida
    bool getPreviewCells(const Player& human, int hx, int hy, std::vector<std::pair<int, int>>& outCells) const {
        outCells.clear();
        outCells.push_back({hx, hy});

        std::vector<std::pair<int, int>> body;
        if (getNextShipType() == AircraftType::BOMBER) {
            BomberPlane temp(hx, hy, currentDir);
            body = temp.getBodyCells();
        } else {
            FighterJet temp(hx, hy, currentDir);
            body = temp.getBodyCells();
        }

        for (const auto& cell : body) {
            outCells.push_back(cell);
        }

        int sz = human.getBoardSize();
        for (const auto& c : outCells) {
            if (c.first < 0 || c.first >= sz || c.second < 0 || c.second >= sz) {
                return false;
            }
            if (human.getOwnCell(c.first, c.second) != '.') {
                return false;
            }
        }
        return true;
    }

    void executeBotTurn(Player& bot, Player& human) {
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> dist(0, human.getBoardSize() - 1);

        int dx[] = {-1, 1, 0, 0};
        int dy[] = {0, 0, -1, 1};
        bool shotFired = false;

        while (!shotFired) {
            if (botHasTarget) {
                for (int k = 0; k < 4; ++k) {
                    int nx = lastBotHitX + dx[k];
                    int ny = lastBotHitY + dy[k];
                    if (nx >= 0 && nx < human.getBoardSize() && ny >= 0 && ny < human.getBoardSize()) {
                        try {
                            bool hit = bot.attack(human, nx, ny);
                            std::string msg = std::string("AI_Commander -> ") + char('A' + nx) + std::to_string(ny) + (hit ? " [LOVIT!]" : " [RATARE]");
                            matchLog.addEntry(msg);
                            statusBanner = msg;
                            statusColor = hit ? RED : LIGHTGRAY;
                            if (hit) {
                                lastBotHitX = nx;
                                lastBotHitY = ny;
                            }
                            shotFired = true;
                            break;
                        } catch (const AlreadyAttackedException&) {
                        }
                    }
                }
                if (!shotFired) botHasTarget = false;
            }

            if (!shotFired) {
                int tx = dist(gen);
                int ty = dist(gen);
                try {
                    bool hit = bot.attack(human, tx, ty);
                    std::string msg = std::string("AI_Commander -> ") + char('A' + tx) + std::to_string(ty) + (hit ? " [LOVIT!]" : " [RATARE]");
                    matchLog.addEntry(msg);
                    statusBanner = msg;
                    statusColor = hit ? RED : LIGHTGRAY;
                    if (hit) {
                        botHasTarget = true;
                        lastBotHitX = tx;
                        lastBotHitY = ty;
                    }
                    shotFired = true;
                } catch (const AlreadyAttackedException&) {
                }
            }
        }
    }

    void drawGrid(const Player& player, bool isOwnBoard, int startX, int startY, int hoverRow, int hoverCol) const {
        int size = player.getBoardSize();

        // Card de fundal pentru grila
        DrawRectangleRounded(
            Rectangle{float(startX - 38), float(startY - 38), float(size * CELL_SIZE + 52), float(size * CELL_SIZE + 52)},
            0.04f, 8, Color{30, 41, 59, 255}
        );

        // Etichete coloane (0-9) si linii (A-J)
        for (int i = 0; i < size; ++i) {
            char colTxt[2] = { char('0' + i), '\0' };
            DrawText(colTxt, startX + i * CELL_SIZE + 15, startY - 26, 18, Color{148, 163, 184, 255});

            char rowTxt[2] = { char('A' + i), '\0' };
            DrawText(rowTxt, startX - 24, startY + i * CELL_SIZE + 11, 18, Color{148, 163, 184, 255});
        }

        // Celulele propriu-zise
        for (int r = 0; r < size; ++r) {
            for (int c = 0; c < size; ++c) {
                int x = startX + c * CELL_SIZE;
                int y = startY + r * CELL_SIZE;
                Rectangle cellRect = { float(x + 2), float(y + 2), float(CELL_SIZE - 4), float(CELL_SIZE - 4) };

                char val = isOwnBoard ? player.getOwnCell(r, c) : player.getRadarCell(r, c);
                Color tileColor = Color{18, 30, 52, 255}; // Apa

                if (val == '#') {
                    tileColor = Color{16, 185, 129, 255}; // Corp avion (Verde smarald)
                } else if (val == 'H') {
                    tileColor = Color{245, 158, 11, 255}; // Cap avion (Auriu/Portocaliu)
                } else if (val == 'X') {
                    tileColor = Color{220, 38, 38, 255};  // Lovitura (Rosu aprins)
                } else if (val == 'O') {
                    tileColor = Color{51, 65, 85, 255};   // Ratare (Gri-albastrui)
                }

                // Efect de hover pe radarul inamic
                if (!isOwnBoard && phase == GamePhase::PLAYER_TURN && r == hoverRow && c == hoverCol && val == '.') {
                    tileColor = Color{37, 63, 105, 255};
                }

                DrawRectangleRounded(cellRect, 0.15f, 4, tileColor);

                // Detalii grafice pe simboluri
                if (val == 'H') {
                    DrawText("H", x + 14, y + 10, 22, Color{15, 23, 42, 255});
                } else if (val == 'X') {
                    DrawLineEx(Vector2{float(x + 10), float(y + 10)}, Vector2{float(x + CELL_SIZE - 10), float(y + CELL_SIZE - 10)}, 3.5f, WHITE);
                    DrawLineEx(Vector2{float(x + CELL_SIZE - 10), float(y + 10)}, Vector2{float(x + 10), float(y + CELL_SIZE - 10)}, 3.5f, WHITE);
                } else if (val == 'O') {
                    DrawCircleLines(x + CELL_SIZE / 2, y + CELL_SIZE / 2, 9.0f, Color{148, 163, 184, 255});
                }

                // Tinta de hover pe radar
                if (!isOwnBoard && phase == GamePhase::PLAYER_TURN && r == hoverRow && c == hoverCol) {
                    DrawRectangleLinesEx(cellRect, 2.0f, SKYBLUE);
                }
            }
        }
    }

public:
    GameManager(const GameManager&) = delete;
    GameManager& operator=(const GameManager&) = delete;

    static GameManager& getInstance() {
        static GameManager instance;
        return instance;
    }

    void startGame() {
        InitWindow(SCREEN_W, SCREEN_H, "Avioane POO - Tactical Air Combat (C++ & Raylib)");
        SetTargetFPS(60);

        Player human("Comandant", 10);
        Player bot("AI_Commander", 10);
        bot.autoPlaceFleet();

        Rectangle autoBtn = { 65.0f, 102.0f, 195.0f, 30.0f };
        Rectangle rotateBtn = { 275.0f, 102.0f, 175.0f, 30.0f };
        Rectangle restartBtn = { 890.0f, 22.0f, 155.0f, 34.0f };

        while (!WindowShouldClose()) {
            Vector2 mouse = GetMousePosition();

            // Calculam celula peste care se afla mouse-ul pe fiecare grila
            int leftCol = (mouse.x >= LEFT_GRID_X && mouse.x < LEFT_GRID_X + 10 * CELL_SIZE) ? int((mouse.x - LEFT_GRID_X) / CELL_SIZE) : -1;
            int leftRow = (mouse.y >= GRID_Y && mouse.y < GRID_Y + 10 * CELL_SIZE) ? int((mouse.y - GRID_Y) / CELL_SIZE) : -1;

            int rightCol = (mouse.x >= RIGHT_GRID_X && mouse.x < RIGHT_GRID_X + 10 * CELL_SIZE) ? int((mouse.x - RIGHT_GRID_X) / CELL_SIZE) : -1;
            int rightRow = (mouse.y >= GRID_Y && mouse.y < GRID_Y + 10 * CELL_SIZE) ? int((mouse.y - GRID_Y) / CELL_SIZE) : -1;

            // Buton global de Restart / Joc Nou
            if ((CheckCollisionPointRec(mouse, restartBtn) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) ||
                (phase == GamePhase::GAME_OVER && IsKeyPressed(KEY_SPACE))) {
                resetMatch(human, bot);
            }

            // LOGICA PE FAZE DE JOC
            if (phase == GamePhase::SETUP) {
                // Rotire avion (tasta R, Click Dreapta sau butonul Roteste)
                if (IsKeyPressed(KEY_R) || IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) ||
                    (CheckCollisionPointRec(mouse, rotateBtn) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))) {
                    currentDir = static_cast<Direction>((static_cast<int>(currentDir) + 1) % 4);
                }

                // Plasare automata rapida
                if (IsKeyPressed(KEY_A) || (CheckCollisionPointRec(mouse, autoBtn) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))) {
                    human.autoPlaceFleet();
                    shipsPlaced = 3;
                    phase = GamePhase::PLAYER_TURN;
                    statusBanner = "Flota plasata automat! Da click pe RADAR INAMIC pentru a ataca.";
                    statusColor = GREEN;
                }

                // Plasare manuala cu click pe tabla din stanga
                if (leftRow != -1 && leftCol != -1 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    try {
                        human.addAircraft(AircraftFactory::createAircraft(getNextShipType(), leftRow, leftCol, currentDir));
                        shipsPlaced++;
                        if (shipsPlaced >= 3) {
                            phase = GamePhase::PLAYER_TURN;
                            statusBanner = "Toate avioanele sunt pe pozitie! Trage pe RADAR INAMIC.";
                            statusColor = GREEN;
                        } else {
                            statusBanner = "Plaseaza " + getNextShipLabel();
                            statusColor = SKYBLUE;
                        }
                    } catch (const GameException& e) {
                        statusBanner = e.what();
                        statusColor = RED;
                    }
                }
            } else if (phase == GamePhase::PLAYER_TURN) {
                if (rightRow != -1 && rightCol != -1 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    try {
                        bool hit = human.attack(bot, rightRow, rightCol);
                        std::string msg = std::string("Tu -> ") + char('A' + rightRow) + std::to_string(rightCol) + (hit ? " [LOVIT!]" : " [RATARE]");
                        matchLog.addEntry(msg);
                        statusBanner = msg;
                        statusColor = hit ? GOLD : LIGHTGRAY;

                        if (bot.hasLost()) {
                            phase = GamePhase::GAME_OVER;
                            playerWon = true;
                            statusBanner = "VICTORIE! Ai doborat intreaga flota inamica! Apasa SPACE pentru meci nou.";
                            statusColor = GREEN;
                        } else {
                            phase = GamePhase::BOT_THINKING;
                            botTimer = 0.35f;
                        }
                    } catch (const GameException& e) {
                        statusBanner = e.what();
                        statusColor = RED;
                    }
                }
            } else if (phase == GamePhase::BOT_THINKING) {
                botTimer -= GetFrameTime();
                if (botTimer <= 0.0f) {
                    executeBotTurn(bot, human);
                    if (human.hasLost()) {
                        phase = GamePhase::GAME_OVER;
                        playerWon = false;
                        statusBanner = "INFRANGERE! Flota ta a fost distrusa. Apasa SPACE pentru revansa.";
                        statusColor = RED;
                    } else {
                        phase = GamePhase::PLAYER_TURN;
                    }
                }
            }

            // RANDARE GRAFICA
            BeginDrawing();
            ClearBackground(Color{15, 23, 42, 255});

            // Bara de sus (Header)
            DrawRectangle(0, 0, SCREEN_W, 74, Color{22, 33, 55, 255});
            DrawText("AVIOANE POO // TACTICAL COMMAND", 28, 22, 26, SKYBLUE);

            DrawRectangleRounded(restartBtn, 0.2f, 6, Color{51, 65, 85, 255});
            DrawText("Joc Nou [SPACE]", 904, 30, 16, WHITE);

            // Contoare flota (folosind dynamic_cast)
            int hBombers = 0, hFighters = 0, bBombers = 0, bFighters = 0;
            human.getFleetCounts(hBombers, hFighters);
            bot.getFleetCounts(bBombers, bFighters);

            DrawText(TextFormat("FLOTA TA  (Bombardiere: %d | Vanatoare: %d)", hBombers, hFighters), 28, 80, 17, Color{16, 185, 129, 255});
            DrawText(TextFormat("RADAR INAMIC  (Bombardiere: %d | Vanatoare: %d)", bBombers, bFighters), 578, 80, 17, Color{248, 113, 113, 255});

            // Butoane active doar in faza de plasare
            if (phase == GamePhase::SETUP) {
                DrawRectangleRounded(autoBtn, 0.2f, 6, Color{14, 116, 144, 255});
                DrawText("Plasare Automata [A]", 78, 109, 15, WHITE);

                DrawRectangleRounded(rotateBtn, 0.2f, 6, Color{71, 85, 105, 255});
                DrawText("Roteste Avion [R]", 293, 109, 15, WHITE);
            } else {
                DrawText("Legenda:  [H] Cap Critic   [#] Corp Avion   [X] Lovitura   [O] Ratare", 578, 109, 15, Color{148, 163, 184, 255});
            }

            // Desenarea celor doua grile
            drawGrid(human, true, LEFT_GRID_X, GRID_Y, leftRow, leftCol);
            drawGrid(bot, false, RIGHT_GRID_X, GRID_Y, rightRow, rightCol);

            // Desenam previzualizarea avionului in faza SETUP
            if (phase == GamePhase::SETUP && leftRow != -1 && leftCol != -1) {
                std::vector<std::pair<int, int>> preview;
                bool isValid = getPreviewCells(human, leftRow, leftCol, preview);
                Color ghostColor = isValid ? Color{16, 185, 129, 140} : Color{239, 68, 68, 150};

                for (size_t i = 0; i < preview.size(); ++i) {
                    int pr = preview[i].first;
                    int pc = preview[i].second;
                    if (pr >= 0 && pr < 10 && pc >= 0 && pc < 10) {
                        int px = LEFT_GRID_X + pc * CELL_SIZE;
                        int py = GRID_Y + pr * CELL_SIZE;
                        DrawRectangleRounded(
                            Rectangle{float(px + 2), float(py + 2), float(CELL_SIZE - 4), float(CELL_SIZE - 4)},
                            0.15f, 4, (i == 0 && isValid) ? Color{245, 158, 11, 180} : ghostColor
                        );
                    }
                }
            }

            // Panoul de jos: Status curent + Ultimele mutari din GameHistory<std::string>
            DrawRectangleRounded(Rectangle{28.0f, 595.0f, 1044.0f, 118.0f}, 0.06f, 6, Color{22, 33, 55, 255});
            DrawText(statusBanner.c_str(), 45, 608, 19, statusColor);

            DrawText("Jurnal Lupta (GameHistory):", 45, 638, 15, Color{148, 163, 184, 255});
            const auto& logs = matchLog.getEntries();
            int startIdx = (logs.size() > 3) ? int(logs.size() - 3) : 0;
            int lineY = 658;
            for (int i = startIdx; i < int(logs.size()); ++i) {
                DrawText(("> " + logs[i]).c_str(), 55, lineY, 15, Color{203, 213, 225, 255});
                lineY += 18;
            }

            EndDrawing();
        }

        CloseWindow();
    }
};

#endif