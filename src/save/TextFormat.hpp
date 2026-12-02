// Mini-lecteur de fichiers texte « clé=valeur » (une paire par ligne, # = commentaire).
// Tolérant : une valeur illisible ne fait jamais planter le jeu, on garde la valeur par défaut.
#pragma once

#include <algorithm>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace textformat {

using Pairs = std::map<std::string, std::string>;

inline std::string trim(const std::string& s) {
    const auto first = s.find_first_not_of(" \t\r");
    if (first == std::string::npos) return "";
    return s.substr(first, s.find_last_not_of(" \t\r") - first + 1);
}

inline Pairs parse(const std::string& text) {
    Pairs out;
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;
        const auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        out[trim(line.substr(0, eq))] = trim(line.substr(eq + 1));
    }
    return out;
}

inline std::string getString(const Pairs& p, const std::string& key, const std::string& def = "") {
    const auto it = p.find(key);
    return it == p.end() ? def : it->second;
}

inline float getFloat(const Pairs& p, const std::string& key, float def) {
    const auto it = p.find(key);
    if (it == p.end()) return def;
    try {
        return std::stof(it->second);
    } catch (...) {
        return def;
    }
}

inline int getInt(const Pairs& p, const std::string& key, int def) {
    const auto it = p.find(key);
    if (it == p.end()) return def;
    try {
        return std::stoi(it->second);
    } catch (...) {
        return def;
    }
}

inline bool getBool(const Pairs& p, const std::string& key, bool def) { return getInt(p, key, def ? 1 : 0) != 0; }

// "a,b,c" -> {"a","b","c"}
inline std::vector<std::string> split(const std::string& s, char sep = ',') {
    std::vector<std::string> out;
    std::string cur;
    std::istringstream in(s);
    while (std::getline(in, cur, sep)) {
        cur = trim(cur);
        if (!cur.empty()) out.push_back(cur);
    }
    return out;
}

inline std::string join(const std::set<std::string>& items, char sep = ',') {
    std::string out;
    for (const auto& i : items) {
        if (!out.empty()) out += sep;
        out += i;
    }
    return out;
}

}  // namespace textformat
