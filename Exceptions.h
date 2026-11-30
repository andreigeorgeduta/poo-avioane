#ifndef EXCEPTIONS_H
#define EXCEPTIONS_H

#include <exception>
#include <string>

// Clasa de baza pentru exceptiile jocului nostru
class GameException : public std::exception {
protected:
    std::string message;
public:
    explicit GameException(const std::string& msg) : message(msg) {}

    // Suprascriem functia standard what() care returneaza textul erorii
    const char* what() const noexcept override {
        return message.c_str();
    }
};

class OutOfBoundsException : public GameException {
public:
    OutOfBoundsException()
        : GameException("[EROARE] Avionul iese in afara tablei de joc (10x10)!") {}
};

class OverlapException : public GameException {
public:
    OverlapException()
        : GameException("[EROARE] Avionul se suprapune peste un alt avion deja plasat!") {}
};

class AlreadyAttackedException : public GameException {
public:
    AlreadyAttackedException()
        : GameException("[EROARE] Ai tras deja in aceasta casuta! Alege alte coordonate.") {}
};

#endif