// Lecteur JSON minimal (objets, tableaux, chaînes, nombres, booléens, null), pour les fichiers de projet.
// shortcut: pas de commentaires ni de virgule finale, \uXXXX limité au plan de base ; passer à une vraie bibliothèque si les fichiers grossissent.
#pragma once

#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

namespace pl {

struct Json {
    enum Type { Null, Bool, Number, String, Array, Object } type = Null;
    bool b = false;
    double n = 0.0;
    std::string s;
    std::vector<Json> a;
    std::vector<std::pair<std::string, Json>> o;   // l'ordre du fichier est conservé

    const Json* find(const std::string& key) const {
        for (const auto& kv : o) if (kv.first == key) return &kv.second;
        return nullptr;
    }
};

namespace detail {

class JsonParser {
public:
    JsonParser(const std::string& t) : t_(t) {}

    bool parse(Json& out, std::string& err) {
        if (!value(out, 0)) { err = err_ + " (position " + std::to_string(p_) + ")"; return false; }
        skip();
        if (p_ != t_.size()) { err = "texte après la fin du document (position " + std::to_string(p_) + ")"; return false; }
        return true;
    }

private:
    const std::string& t_;
    std::size_t p_ = 0;
    std::string err_;

    bool fail(const char* m) { err_ = m; return false; }
    void skip() { while (p_ < t_.size() && (t_[p_] == ' ' || t_[p_] == '\n' || t_[p_] == '\r' || t_[p_] == '\t')) ++p_; }
    bool eat(char c) { skip(); if (p_ < t_.size() && t_[p_] == c) { ++p_; return true; } return false; }
    bool word(const char* w) {
        std::size_t k = 0;
        while (w[k]) { if (p_ + k >= t_.size() || t_[p_ + k] != w[k]) return false; ++k; }
        p_ += k;
        return true;
    }

    bool str(std::string& out) {
        if (!eat('"')) return fail("chaîne attendue");
        out.clear();
        while (p_ < t_.size() && t_[p_] != '"') {
            char c = t_[p_++];
            if (c != '\\') { out += c; continue; }
            if (p_ >= t_.size()) break;
            c = t_[p_++];
            switch (c) {
                case 'n': out += '\n'; break;
                case 't': out += '\t'; break;
                case 'r': out += '\r'; break;
                case 'b': out += '\b'; break;
                case 'f': out += '\f'; break;
                case '"': case '\\': case '/': out += c; break;
                case 'u': {
                    if (p_ + 4 > t_.size()) return fail("\\u incomplet");
                    const unsigned cp = static_cast<unsigned>(std::strtoul(t_.substr(p_, 4).c_str(), nullptr, 16));
                    p_ += 4;
                    if (cp < 0x80) out += static_cast<char>(cp);
                    else if (cp < 0x800) { out += static_cast<char>(0xC0 | (cp >> 6)); out += static_cast<char>(0x80 | (cp & 0x3F)); }
                    else { out += static_cast<char>(0xE0 | (cp >> 12)); out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F)); out += static_cast<char>(0x80 | (cp & 0x3F)); }
                    break;
                }
                default: return fail("échappement inconnu");
            }
        }
        if (p_ >= t_.size()) return fail("chaîne non terminée");
        ++p_;
        return true;
    }

    bool value(Json& v, int depth) {
        if (depth > 64) return fail("imbrication trop profonde");
        skip();
        if (p_ >= t_.size()) return fail("valeur attendue");
        const char c = t_[p_];
        if (c == '{') {
            ++p_;
            v.type = Json::Object;
            if (eat('}')) return true;
            do {
                std::string key;
                if (!str(key)) return false;
                if (!eat(':')) return fail("':' attendu");
                Json child;
                if (!value(child, depth + 1)) return false;
                v.o.emplace_back(std::move(key), std::move(child));
            } while (eat(','));
            return eat('}') ? true : fail("'}' ou ',' attendu");
        }
        if (c == '[') {
            ++p_;
            v.type = Json::Array;
            if (eat(']')) return true;
            do {
                Json child;
                if (!value(child, depth + 1)) return false;
                v.a.push_back(std::move(child));
            } while (eat(','));
            return eat(']') ? true : fail("']' ou ',' attendu");
        }
        if (c == '"') { v.type = Json::String; return str(v.s); }
        if (word("true")) { v.type = Json::Bool; v.b = true; return true; }
        if (word("false")) { v.type = Json::Bool; v.b = false; return true; }
        if (word("null")) { v.type = Json::Null; return true; }
        char* end = nullptr;
        const double d = std::strtod(t_.c_str() + p_, &end);
        if (end == t_.c_str() + p_) return fail("valeur inconnue");
        p_ = static_cast<std::size_t>(end - t_.c_str());
        v.type = Json::Number;
        v.n = d;
        return true;
    }
};

}  // namespace detail

inline bool parseJson(const std::string& text, Json& out, std::string& error) {
    out = Json{};
    return detail::JsonParser(text).parse(out, error);
}

}  // namespace pl
