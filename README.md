# Avioane POO (C++)

Implementare în consolă a jocului clasic de strategie pe grid 10x10 (**Avioane**), realizată în C++ modern conform cerințelor laboratorului de Programare Orientată pe Obiecte (FMI Unibuc). Jucătorul își poate poziționa flota manual sau automat și concurează împotriva unui adversar AI cu țintire adaptivă.

## Reguli și Simboluri pe Hartă

Fiecare jucător dispune de o flotă formată din **2 Bombardiere Clasice** (3 HP — sunt doborâte instantaneu dacă sunt lovite în cap) și **1 Avion de Vânătoare** (2 HP — formă compactă, fără punct critic în cap).

* `H` (*Head*) — Capul avionului
* `#` — Aripile și coada avionului
* `X` — Lovitură reușită (avion avariat sau doborât)
* `O` — Ratare (lovitură în apă)
* `.` — Zonă liberă / necercetată

## Arhitectura Proiectului și Concepte POO

* **`Board.h` (Tema 1):** Gestionarea dinamică a matricei de joc (`char** grid`), implementarea completă **Rule of 3** (destructor, constructor de copiere pentru *deep copy*, operatorul de atribuire `operator=`), liste de inițializare, metode `const` și supraîncărcarea `operator<<` pentru afișarea tablei.
* **`Aircraft.h` (Tema 2):** Clasă de bază abstractă (`Aircraft`) cu destructor virtual și funcții virtuale pure (`takeHit`, `getBodyCells`), derivată în `BomberPlane` și `FighterJet` pentru comportament polimorfic la încasarea daunelor.
* **`Exceptions.h` (Tema 2):** Ierarhie proprie de excepții derivată din `std::exception` (`GameException`, `OutOfBoundsException`, `OverlapException`, `AlreadyAttackedException`) pentru validarea mutărilor și a plasării flotei.
* **`Player.h` (Tema 2):** Gestiunea flotei printr-o colecție polimorfică (`std::vector<Aircraft*>`), eliberarea sigură a memoriei la excepții (*exception safety*) și utilizarea **`dynamic_cast`** în `printFleetStatus()` pentru identificarea tipurilor concrete de aeronave active.
* **`GameHistory.h` (Tema 3):** Clasă generică **`template <typename T>`** utilizată pentru stocarea și afișarea istoricului mutărilor din meci.
* **`AircraftFactory.h` (Tema 3):** Implementarea **Factory Pattern** pentru centralizarea instanțierii obiectelor derivate din `Aircraft`.
* **`GameManager.h` (Tema 3):** Implementarea **Singleton Pattern** (`getInstance()`) pentru coordonarea fluxului de joc, validarea coordonatelor (`A0`–`J9`) și logica adversarului AI.

## Compilare și Rulare

Din directorul rădăcină al proiectului, compilează folosind `g++` (standard C++17 sau mai nou):

```bash
g++ -std=c++17 -Wall -Wextra main.cpp -o avioane
./avioane