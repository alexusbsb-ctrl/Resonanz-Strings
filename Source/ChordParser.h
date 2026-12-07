#pragma once

#include <algorithm>
#include <array>
#include <cctype>
#include <optional>
#include <regex>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace resonanz
{

// Ordem: mi agudo, si, sol, re, la, mi grave. -1 significa corda abafada.
inline std::optional<std::array<int, 6>> parseChord (const std::string& input)
{
    static const std::regex chordPattern (R"(^\s*([A-Ga-g][#b]?)([^/\s]*)(?:/([A-Ga-g][#b]?))?\s*$)");
    static const std::vector<std::pair<std::string, std::vector<int>>> qualities {
        { "maj7", { 0, 4, 7, 11 } }, { "m7b5", { 0, 3, 6, 10 } },
        { "dim7", { 0, 3, 6, 9 } }, { "sus2", { 0, 2, 7 } },
        { "sus4", { 0, 5, 7 } }, { "sus", { 0, 5, 7 } },
        { "add9", { 0, 4, 7, 2 } }, { "m9", { 0, 3, 7, 10, 2 } },
        { "m7", { 0, 3, 7, 10 } }, { "m6", { 0, 3, 7, 9 } },
        { "dim", { 0, 3, 6 } }, { "aug", { 0, 4, 8 } },
        { "+", { 0, 4, 8 } }, { "9", { 0, 4, 7, 10, 2 } },
        { "7", { 0, 4, 7, 10 } }, { "6", { 0, 4, 7, 9 } },
        { "5", { 0, 7 } }, { "min", { 0, 3, 7 } },
        { "m", { 0, 3, 7 } }, { "maj", { 0, 4, 7 } },
        { "", { 0, 4, 7 } }
    };

    std::smatch match;
    if (! std::regex_match (input, match, chordPattern) || match.size() < 4)
        return std::nullopt;

    const auto pitchClass = [] (const std::string& note) -> int
    {
        if (note.empty())
            return -1;
        int value = 0;
        switch (static_cast<char> (std::toupper (static_cast<unsigned char> (note[0]))))
        {
            case 'C': value = 0; break;
            case 'D': value = 2; break;
            case 'E': value = 4; break;
            case 'F': value = 5; break;
            case 'G': value = 7; break;
            case 'A': value = 9; break;
            case 'B': value = 11; break;
            default: return -1;
        }
        if (note.size() > 1)
            value += note[1] == '#' ? 1 : -1;
        return (value + 12) % 12;
    };

    const int root = pitchClass (match[1].str());
    if (root < 0)
        return std::nullopt;

    const auto qualityText = match[2].str();
    const auto quality = std::find_if (qualities.begin(), qualities.end(), [&qualityText] (const auto& item)
    {
        return item.first == qualityText;
    });
    if (quality == qualities.end())
        return std::nullopt;

    const int bass = match[3].matched ? pitchClass (match[3].str()) : root;
    if (bass < 0)
        return std::nullopt;

    std::set<int> tones;
    for (const int interval : quality->second)
        tones.insert ((root + interval) % 12);
    tones.insert (bass);

    constexpr std::array<int, 6> openNotes { 64, 59, 55, 50, 45, 40 };
    std::optional<std::array<int, 6>> best;
    int bestScore = 1000000;

    for (int position = 0; position <= 9; ++position)
    {
        const int high = position == 0 ? 3 : position + 3;
        std::array<int, 6> frets {};
        for (std::size_t string = 0; string < frets.size(); ++string)
        {
            frets[string] = -1;
            for (int fret = position; fret <= high; ++fret)
            {
                if (tones.count ((openNotes[string] + fret) % 12) != 0)
                {
                    frets[string] = fret;
                    break;
                }
            }
        }

        for (int string = 5; string >= 0; --string)
        {
            const auto index = static_cast<std::size_t> (string);
            if (frets[index] >= 0 && (openNotes[index] + frets[index]) % 12 == bass)
                break;
            frets[index] = -1;
        }

        int played = 0;
        std::set<int> covered;
        for (std::size_t string = 0; string < frets.size(); ++string)
        {
            if (frets[string] >= 0)
            {
                ++played;
                covered.insert ((openNotes[string] + frets[string]) % 12);
            }
        }
        if (played < 3)
            continue;

        int missing = 0;
        for (const int tone : tones)
            if (covered.count (tone) == 0)
                ++missing;

        const int score = missing * 10 + (6 - played) * 2 + position;
        if (score < bestScore)
        {
            bestScore = score;
            best = frets;
        }
    }
    return best;
}

} // namespace resonanz
