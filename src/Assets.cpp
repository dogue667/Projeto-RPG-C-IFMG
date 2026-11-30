#include "Assets.hpp"
#include "config.hpp"

bool Assets::existe(const std::string& rel) { return FileExists(caminho(rel).c_str()); }

void Assets::adquirir(const std::string& rel) {
    auto it = itens_.find(rel);
    if (it != itens_.end()) { it->second.refs++; return; }

    Texture2D t{};
    if (existe(rel)) {
        t = LoadTexture(caminho(rel).c_str());
        if (t.id == 0) {   // existe mas a Raylib nao conseguiu ler (formato nao suportado?)
            TraceLog(LOG_ERROR, "FALHA AO LER IMAGEM: %s", caminho(rel).c_str());
            Image img = GenImageColor(LARGURA, ALTURA, MAGENTA);
            t = LoadTextureFromImage(img);
            UnloadImage(img);
        }
    } else {
        // Arquivo ausente: textura magenta para o erro ficar óbvio (sem travar o jogo).
        TraceLog(LOG_ERROR, "ASSET AUSENTE: %s", caminho(rel).c_str());
        Image img = GenImageColor(LARGURA, ALTURA, MAGENTA);
        t = LoadTextureFromImage(img);
        UnloadImage(img);
    }
    SetTextureFilter(t, TEXTURE_FILTER_POINT); // pixel art nítida
    itens_[rel] = Item{t, 1};
}

void Assets::liberar(const std::string& rel) {
    auto it = itens_.find(rel);
    if (it == itens_.end()) return;
    if (--it->second.refs <= 0) {
        UnloadTexture(it->second.tex);
        itens_.erase(it);
    }
}

const Texture2D& Assets::tex(const std::string& rel) const {
    static const Texture2D vazia{};
    auto it = itens_.find(rel);
    return it == itens_.end() ? vazia : it->second.tex;
}

void Assets::liberarTudo() {
    for (auto& kv : itens_) UnloadTexture(kv.second.tex);
    itens_.clear();
}
