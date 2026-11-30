#include "World.hpp"
#include "config.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>

namespace {
std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}
bool simNao(const std::string& v) { return v == "sim" || v == "true" || v == "1"; }
float suave(float v) { v = v < 0 ? 0 : (v > 1 ? 1 : v); return v * v * (3.0f - 2.0f * v); }
} // namespace

// ------------------------------------------------------------------ salas.txt
bool World::carregar(const std::string& arquivo) {
    std::ifstream in(arquivo);
    if (!in) { TraceLog(LOG_ERROR, "Nao consegui abrir %s", arquivo.c_str()); return false; }

    salas_.clear();
    std::string linha;
    int n = 0;
    while (std::getline(in, linha)) {
        n++;
        size_t c = linha.find('#');
        if (c != std::string::npos) linha = linha.substr(0, c);
        linha = trim(linha);
        if (linha.empty()) continue;

        if (linha.rfind("[sala]", 0) == 0) {
            Scene s;
            s.id = trim(linha.substr(6));
            s.nome = s.id;
            salas_.push_back(s);
            continue;
        }
        if (salas_.empty()) { TraceLog(LOG_WARNING, "%s:%d fora de [sala]", arquivo.c_str(), n); continue; }

        size_t eq = linha.find('=');
        if (eq == std::string::npos) { TraceLog(LOG_WARNING, "%s:%d linha invalida", arquivo.c_str(), n); continue; }
        std::string k = trim(linha.substr(0, eq)), v = trim(linha.substr(eq + 1));
        Scene& s = salas_.back();
        std::istringstream vs(v);

        try {
            if (k == "nome") s.nome = v;
            else if (k == "painel") s.paineis.push_back(v);
            else if (k == "telas") s.telas = std::stoi(v);
            else if (k == "chao") s.chao = std::stof(v);
            else if (k == "voltar") s.voltar = simNao(v);
            else if (k == "saida_x") s.saidaX = std::stof(v);
            else if (k == "gatilho") s.gatilho = std::stof(v);
            else if (k == "x_final") s.xFinal = std::stof(v);
            else if (k == "escala") s.escala = std::stof(v);
            else if (k == "objeto") s.objeto = v;
            else if (k == "objeto_painel") s.objetoPainel = std::stoi(v);
            else if (k == "popup") s.popup = v;
            else if (k == "anim") vs >> s.anim >> s.animQuadros;
            else if (k == "prop") { Prop p; vs >> p.tex >> p.x >> p.escala; s.props.push_back(p); }
            else if (k == "efeito") {
                if (v == "memoria") s.efeito = Efeito::Memoria;
                else if (v == "queda") s.efeito = Efeito::Queda;
                else if (v == "escuro") s.efeito = Efeito::Escuro;
                else if (v == "nenhum") s.efeito = Efeito::Nenhum;
                else TraceLog(LOG_WARNING, "%s:%d efeito desconhecido '%s'", arquivo.c_str(), n, v.c_str());
            } else if (k == "evento") {
                if (v == "olhos_abrindo") s.evento = Evento::OlhosAbrindo;
                else if (v == "olho_fechando") s.evento = Evento::OlhoFechando;
                else if (v == "estante") s.evento = Evento::Estante;
                else if (v == "gaveta") s.evento = Evento::Gaveta;
                else if (v == "portas") s.evento = Evento::Portas;
                else if (v == "carrinho") s.evento = Evento::Carrinho;
                else if (v == "nenhum") s.evento = Evento::Nenhum;
                else TraceLog(LOG_WARNING, "%s:%d evento desconhecido '%s'", arquivo.c_str(), n, v.c_str());
            } else TraceLog(LOG_WARNING, "%s:%d chave desconhecida '%s'", arquivo.c_str(), n, k.c_str());
        } catch (...) {
            TraceLog(LOG_WARNING, "%s:%d valor invalido para '%s'", arquivo.c_str(), n, k.c_str());
        }
    }
    if (salas_.empty()) { TraceLog(LOG_ERROR, "%s nao tem nenhuma [sala]", arquivo.c_str()); return false; }
    validarArquivos();
    return true;
}

// Confere no início se todo arquivo citado existe (avisa no terminal).
bool World::validarArquivos() const {
    bool ok = true;
    for (const auto& s : salas_) {
        std::vector<std::string> lista = s.paineis;
        if (!s.objeto.empty()) lista.push_back(s.objeto);
        if (!s.popup.empty()) lista.push_back(s.popup);
        for (auto& p : s.props) lista.push_back(p.tex);
        for (int i = 0; i < s.animQuadros; i++) lista.push_back(s.anim + "_" + std::to_string(i) + ".png");
        for (auto& f : lista)
            if (!Assets::existe(f)) { TraceLog(LOG_ERROR, "[sala %s] arquivo nao existe: assets/%s", s.id.c_str(), f.c_str()); ok = false; }
    }
    return ok;
}

// ------------------------------------------------------------------ fluxo
void World::iniciar(const std::string& idInicial) {
    player_.carregarSprite();
    int idx = 0;
    for (size_t i = 0; i < salas_.size(); i++) if (salas_[i].id == idInicial) idx = (int)i;
    if (!idInicial.empty() && salas_[idx].id != idInicial)
        TraceLog(LOG_WARNING, "Sala '%s' nao encontrada; comecando na primeira.", idInicial.c_str());

    for (auto& s : salas_) s.reiniciar();
    if (atual_ >= 0) salas_[atual_].sair(assets_);
    atual_ = idx;
    salas_[atual_].entrar(assets_);
    player_.x = SPAWN_ENTRADA;
    player_.olhandoDireita = true;
    player_.parar();
    estado_ = Estado::Entrando;
    fade_ = 1.0f;
    fadeCor_ = BLACK;
}

void World::reiniciarJogo() { iniciar(salas_.empty() ? "" : salas_[0].id); }

void World::pularPara(int indice) {
    if (indice < 0 || indice >= (int)salas_.size() || estado_ != Estado::Jogando) return;
    iniciarTransicao(indice, indice >= atual_);
}

void World::iniciarTransicao(int destino, bool avancando) {
    destino_ = destino;
    avancando_ = avancando;
    estado_ = Estado::Saindo;
    fade_ = 0.0f;
    // memórias entram com um "flash" claro; o resto escurece
    fadeCor_ = (salas_[destino].efeito == Efeito::Memoria) ? Color{226, 214, 238, 255} : BLACK;
    player_.parar();
}

void World::trocarSala() {
    Scene& nova = salas_[destino_];
    nova.entrar(assets_);                 // carrega a nova antes de soltar a antiga
    salas_[atual_].sair(assets_);
    atual_ = destino_;
    if (avancando_) { player_.x = SPAWN_ENTRADA; player_.olhandoDireita = true; }
    else            { player_.x = nova.xEntradaVoltando(); player_.olhandoDireita = false; }
}

void World::descarregar() {
    if (atual_ >= 0) salas_[atual_].sair(assets_);
    assets_.liberarTudo();
    player_.descarregarSprite();
    atual_ = -1;
}

float World::camera() const {
    float c = player_.x - LARGURA / 2.0f;
    return std::max(0.0f, std::min(c, salas_[atual_].largura() - LARGURA));
}

void World::atualizar(float dt) {
    if (atual_ < 0) return;
    Scene& s = salas_[atual_];

    if (estado_ == Estado::Saindo) {
        fade_ += dt / TEMPO_FADE;
        if (fade_ >= 1.0f) { fade_ = 1.0f; trocarSala(); estado_ = Estado::Entrando; }
        s.atualizar(dt, player_);
        return;
    }
    if (estado_ == Estado::Entrando) {
        fade_ -= dt / TEMPO_FADE;
        if (fade_ <= 0.0f) { fade_ = 0.0f; estado_ = Estado::Jogando; }
        s.atualizar(dt, player_);
        return;
    }

    // ---- Jogando ----
    float dir = 0.0f;
    if (!s.controleBloqueado()) {
        if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))  dir -= 1.0f;
        if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) dir += 1.0f;
    }
    player_.mover(dir, dt);

    const float minX = MARGEM_BORDA;
    const float maxX = s.xSaida();
    const bool ultima = atual_ == (int)salas_.size() - 1;

    if (player_.x <= minX) {
        player_.x = minX;
        if (s.voltar && atual_ > 0 && dir < 0.0f) { iniciarTransicao(atual_ - 1, false); return; }
    }
    if (player_.x >= maxX) {
        player_.x = maxX;
        if (!ultima && s.podeSair() && dir > 0.0f) { iniciarTransicao(atual_ + 1, true); return; }
    }
    s.atualizar(dt, player_);
}

void World::desenhar() const {
    if (atual_ < 0) return;
    const Scene& s = salas_[atual_];
    const float cam = camera();

    Camera2D c{};
    c.offset = s.tremor();
    c.zoom = 1.0f;
    BeginMode2D(c);
    s.desenharFundo(assets_, player_, cam);
    player_.desenhar(cam, s.chao);
    EndMode2D();
    s.desenharFrente(assets_, cam);

    if (fade_ > 0.0f) {
        unsigned char a = (unsigned char)(suave(fade_) * 255.0f);
        DrawRectangle(0, 0, LARGURA, ALTURA, Color{fadeCor_.r, fadeCor_.g, fadeCor_.b, a});
    }
}
