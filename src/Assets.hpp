#pragma once
#include "raylib.h"
#include <string>
#include <unordered_map>

// Cache de texturas com contagem de referências.
// Cada sala "adquire" o que usa ao entrar e "libera" ao sair -> sem vazamentos.
class Assets {
public:
    static std::string caminho(const std::string& rel) { return "assets/" + rel; }
    static bool existe(const std::string& rel);

    void adquirir(const std::string& rel);
    void liberar(const std::string& rel);
    const Texture2D& tex(const std::string& rel) const;
    void liberarTudo();

private:
    struct Item { Texture2D tex; int refs; };
    std::unordered_map<std::string, Item> itens_;
};
