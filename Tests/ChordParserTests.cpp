#include "ChordParser.h"

#include <cstdlib>
#include <iostream>

static void check (bool condition, const char* message)
{
    if (! condition)
    {
        std::cerr << "[FAIL] " << message << "\n";
        std::exit (1);
    }
    std::cout << "[PASS] " << message << "\n";
}

int main()
{
    const auto em = resonanz::parseChord ("Em");
    check (em.has_value(), "Reconhece acorde menor digitado");
    check (em && *em == std::array<int, 6> { 0, 0, 0, 2, 2, 0 }, "Em usa a digitacao aberta correta");
    check (resonanz::parseChord ("F#m7").has_value(), "Reconhece sustenido com setima");
    check (resonanz::parseChord ("Bb").has_value(), "Reconhece bemol");

    const auto slash = resonanz::parseChord ("G/B");
    check (slash.has_value(), "Reconhece acorde com baixo invertido");
    check (slash && (*slash)[4] == 2 && (*slash)[5] == -1, "G/B coloca Si como nota mais grave");
    check (resonanz::parseChord ("Csus4").has_value(), "Reconhece acorde suspenso");
    check (! resonanz::parseChord ("H7").has_value(), "Rejeita nome de acorde invalido");
    check (! resonanz::parseChord ("Cxyz").has_value(), "Rejeita qualidade desconhecida");

    std::cout << "Todos os testes do interpretador de acordes passaram.\n";
    return 0;
}
