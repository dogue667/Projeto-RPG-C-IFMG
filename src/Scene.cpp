#include "Scene.hpp"
#include "config.hpp"
#include <algorithm>
#include <cmath>
#include <set>

namespace {
float clamp01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }
float easeOut(float v) { v = clamp01(v); return 1.0f - (1.0f - v) * (1.0f - v) * (1.0f - v); }

void desenharTexTela(const Texture2D& t, float x, float y, Color tint = WHITE) {
    DrawTexture(t, (int)x, (int)y, tint);
}
} // namespace

// ------------------------------------------------------------------ dados
float Scene::largura() const {
    int n = std::max<int>((int)paineis.size(), telas);
    return (float)n * LARGURA;
}
float Scene::xSaida() const { return saidaX >= 0 ? saidaX : largura() - MARGEM_BORDA; }
float Scene::xEntradaVoltando() const {
    return saidaX >= 0 ? saidaX - 90.0f : largura() - SPAWN_ENTRADA;
}

std::string Scene::quadro(int i) const { return anim + "_" + std::to_string(i) + ".png"; }

std::vector<std::string> Scene::arquivos() const {
    std::set<std::string> s(paineis.begin(), paineis.end());
    if (!objeto.empty()) s.insert(objeto);
    if (!popup.empty())  s.insert(popup);
    for (auto& p : props) s.insert(p.tex);
    for (int i = 0; i < animQuadros; i++) s.insert(quadro(i));
    return std::vector<std::string>(s.begin(), s.end());
}

void Scene::entrar(Assets& a) {
    sair(a);
    carregados_ = arquivos();
    for (auto& f : carregados_) a.adquirir(f);
}
void Scene::sair(Assets& a) {
    for (auto& f : carregados_) a.liberar(f);
    carregados_.clear();
}
void Scene::reiniciar() { t_ = stageT_ = 0; stage_ = 0; fim_ = false; }

// ------------------------------------------------------------------ lógica
bool Scene::controleBloqueado() const {
    switch (evento) {
        case Evento::OlhosAbrindo: return t_ < 3.8f;                // só enquanto os olhos abrem (relógio, não depende do estágio)
        case Evento::Gaveta:       return stage_ == 1;              // durante o zoom da chave
        case Evento::OlhoFechando: return stage_ >= 4 && stageT_ > 1.2f; // fim do jogo
        default: return false;
    }
}
bool Scene::podeSair() const {
    if (evento == Evento::Gaveta) return stage_ >= 3;   // porta só abre depois da gaveta
    return true;
}

Vector2 Scene::tremor() const {
    if (evento == Evento::Estante && stage_ >= 1 && stageT_ < 0.9f) {
        float k = 1.0f - stageT_ / 0.9f;
        return Vector2{std::sin(stageT_ * 90.0f) * 7.0f * k, std::cos(stageT_ * 70.0f) * 5.0f * k};
    }
    return Vector2{0, 0};
}

void Scene::atualizar(float dt, const Player& p) {
    t_ += dt; stageT_ += dt; playerX_ = p.x;
    const bool passou = gatilho >= 0 && p.x >= gatilho;

    switch (evento) {
    case Evento::OlhosAbrindo: // 6 quadros de 0,6 s; depois libera o controle
        if (stage_ < 5) { if (stageT_ >= 0.6f) { stage_++; stageT_ = 0; } }
        else if (!fim_ && stageT_ >= 0.5f) fim_ = true;
        break;

    case Evento::OlhoFechando: // 5 quadros de 0,5 s ao passar do gatilho
        if (stage_ == 0 && !fim_ && passou) { fim_ = true; stageT_ = 0; }   // fim_ = "iniciou"
        else if (fim_ && stage_ < 4 && stageT_ >= 0.5f) { stage_++; stageT_ = 0; }
        break;

    case Evento::Estante:
        if (stage_ == 0 && passou) { stage_ = 1; stageT_ = 0; }
        break;

    case Evento::Gaveta:
        if (stage_ == 0 && passou) { stage_ = 1; stageT_ = 0; }                   // gaveta abre + zoom da chave
        else if (stage_ == 1 && stageT_ >= 3.4f) { stage_ = 2; stageT_ = 0; }     // porta entreabre
        else if (stage_ == 2 && stageT_ >= 0.6f) { stage_ = 3; stageT_ = 0; }     // porta aberta
        break;

    case Evento::Portas:      // correntes caem em 3 passos de 0,5 s
        if (stage_ == 0 && passou) { stage_ = 1; stageT_ = 0; }
        else if (stage_ >= 1 && stage_ < 3 && stageT_ >= 0.5f) { stage_++; stageT_ = 0; }
        break;

    case Evento::Carrinho:
        if (stage_ == 0 && passou) { stage_ = 1; stageT_ = 0; }
        break;

    default: break;
    }
}

// ------------------------------------------------------------------ desenho
void Scene::desenharFundo(const Assets& a, const Player& p, float camX) const {
    const float W = (float)LARGURA, H = (float)ALTURA;
    const bool olhos = evento == Evento::OlhosAbrindo || evento == Evento::OlhoFechando;

    if (olhos) {
        // sala escura: fundo quase preto, piso discreto e os olhos fixos na tela
        DrawRectangle(0, 0, LARGURA, ALTURA, Color{4, 4, 9, 255});
        DrawRectangleGradientV(0, (int)chao - 4, LARGURA, ALTURA - (int)chao + 4, Color{22, 18, 36, 255}, Color{8, 6, 14, 255});
        DrawRectangle(0, (int)chao - 4, LARGURA, 2, Color{44, 36, 70, 255});
        int q = (evento == Evento::OlhosAbrindo) ? stage_ : stage_;
        BeginBlendMode(BLEND_ADDITIVE);
        desenharTexTela(a.tex(quadro(q)), 0, 0);
        EndBlendMode();
    } else if (efeito == Efeito::Queda) {
        // "sala que cai": teto em zoom pulsante, parallax, tremor e poeira subindo
        const Texture2D& tx = a.tex(paineis.empty() ? std::string() : paineis[0]);
        float pulso = 1.22f + 0.05f * std::sin(t_ * 2.4f);
        float w = W * pulso, h = H * pulso;
        float par = ((playerX_ / largura()) - 0.5f) * -70.0f;
        float tx_ = std::sin(t_ * 37.0f) * 2.0f, ty_ = std::cos(t_ * 29.0f) * 2.0f;
        Rectangle src{0, 0, (float)tx.width, (float)tx.height};
        Rectangle dst{(W - w) / 2 + par + tx_, (H - h) / 2 + ty_, w, h};
        DrawTexturePro(tx, src, dst, Vector2{0, 0}, 0.0f, Color{210, 210, 225, 255});
        DrawRectangleGradientV(0, 0, LARGURA, ALTURA, Color{0, 0, 0, 40}, Color{0, 0, 0, 235});
        for (int i = 0; i < 40; i++) {               // riscos de vento, subindo
            float sx = std::fmod(i * 197.0f + 41.0f, W);
            float vel = 700.0f + (i % 7) * 140.0f;
            float y = H - std::fmod(t_ * vel + i * 83.0f, H + 160.0f) + 40.0f;
            DrawRectangle((int)sx, (int)y, 2, 30 + (i % 5) * 14, Color{255, 255, 255, (unsigned char)(30 + (i % 4) * 14)});
        }
    } else if (!anim.empty() && animQuadros > 0) {
        int q = std::min(stage_, animQuadros - 1);   // estágio = quadro do GIF
        desenharTexTela(a.tex(quadro(q)), -camX, 0);
    } else {
        for (size_t i = 0; i < paineis.size(); i++) {
            float x = (float)i * LARGURA - camX;
            if (x > W || x + W < 0) continue;
            bool troca = evento == Evento::Estante && (int)i == objetoPainel && stage_ >= 1;
            desenharTexTela(a.tex(paineis[i]), x, 0);
            if (troca) {
                float al = clamp01((stageT_ - 0.10f) / 0.30f);   // crossfade rápido: "a estante cai"
                desenharTexTela(a.tex(objeto), x, 0, Color{255, 255, 255, (unsigned char)(al * 255)});
            }
        }
    }

    // props decorativos (base apoiada no chão)
    for (auto& pr : props) {
        const Texture2D& t = a.tex(pr.tex);
        float w = t.width * pr.escala, h = t.height * pr.escala;
        DrawTextureEx(t, Vector2{pr.x - w / 2 - camX, chao - 10 - h}, 0.0f, pr.escala, WHITE);
    }

    // carrinho que desliza até o jogador (memória 2)
    if (evento == Evento::Carrinho && stage_ >= 1) {
        const Texture2D& t = a.tex(objeto);
        float w = t.width * escala, h = t.height * escala;
        float x = (W + 200.0f) + (xFinal - (W + 200.0f)) * easeOut(stageT_ / 1.8f);
        DrawEllipse((int)(x - camX), (int)chao, (int)(w * 0.4f), 5, Color{0, 0, 0, 90});
        DrawTextureEx(t, Vector2{x - w / 2 - camX, chao - h + 4}, 0.0f, escala, WHITE);
    }

    // brilho suave ao redor do jogador nas salas escuras
    if (olhos || efeito == Efeito::Escuro) {
        BeginBlendMode(BLEND_ADDITIVE);
        // brilho feito com círculos concêntricos (funciona em qualquer versão da Raylib)
        for (int i = 0; i < 14; i++)
            DrawCircle((int)(p.x - camX), (int)chao - 30, 190.0f * (1.0f - i / 14.0f), Color{70, 60, 110, 9});
        EndBlendMode();
    }
}

void Scene::desenharFrente(const Assets& a, float camX) const {
    (void)camX;
    const float W = (float)LARGURA;

    if (efeito == Efeito::Memoria) {   // vinheta + cintilar de lembrança
        float flick = 0.5f + 0.08f * std::sin(t_ * 5.0f) + 0.04f * std::sin(t_ * 13.0f);
        unsigned char a1 = (unsigned char)(flick * 150);
        DrawRectangleGradientV(0, 0, LARGURA, 150, Color{0, 0, 0, a1}, Color{0, 0, 0, 0});
        DrawRectangleGradientV(0, ALTURA - 150, LARGURA, 150, Color{0, 0, 0, 0}, Color{0, 0, 0, a1});
        DrawRectangleGradientH(0, 0, 160, ALTURA, Color{0, 0, 0, a1}, Color{0, 0, 0, 0});
        DrawRectangleGradientH(LARGURA - 160, 0, 160, ALTURA, Color{0, 0, 0, 0}, Color{0, 0, 0, a1});
    }

    if (evento == Evento::Estante && stage_ >= 1 && stageT_ < 1.6f) {   // poeira caindo
        float al = 1.0f - clamp01(stageT_ / 1.6f);
        for (int i = 0; i < 30; i++) {
            float x = 560.0f + std::fmod(i * 61.0f, 460.0f) - 0;
            float y = -20.0f + stageT_ * (260.0f + (i % 6) * 60.0f) - (i % 5) * 30.0f;
            DrawRectangle((int)x, (int)y, 3 + (i % 3), 3 + (i % 3), Color{190, 170, 200, (unsigned char)(al * 140)});
        }
    }

    if (evento == Evento::Gaveta && stage_ == 1 && !popup.empty()) {   // zoom da chave
        float v = stageT_, al = 0.0f;
        if (v > 0.6f && v < 1.0f) al = (v - 0.6f) / 0.4f;
        else if (v >= 1.0f && v <= 3.0f) al = 1.0f;
        else if (v > 3.0f) al = 1.0f - (v - 3.0f) / 0.4f;
        al = clamp01(al);
        desenharTexTela(a.tex(popup), 0, 0, Color{255, 255, 255, (unsigned char)(al * 255)});
    }

    if (evento == Evento::OlhoFechando && stage_ >= 4 && stageT_ > 1.2f) {   // FIM
        float al = clamp01((stageT_ - 1.2f) / 2.0f);
        DrawRectangle(0, 0, LARGURA, ALTURA, Color{0, 0, 0, (unsigned char)(al * 255)});
        float al2 = clamp01((stageT_ - 2.8f) / 1.5f);
        const char* txt = "FIM";
        int tw = MeasureText(txt, 40);
        DrawText(txt, (int)(W / 2) - tw / 2, ALTURA / 2 - 20, 40, Color{220, 210, 240, (unsigned char)(al2 * 255)});
    }
}
