#include "Player.hpp"
#include "Assets.hpp"
#include "config.hpp"
#include <cmath>

void Player::carregarSprite() {
    if (temSprite_) return;
    if (!Assets::existe(ARQUIVO_SPRITE)) {
        TraceLog(LOG_WARNING, "Sprite assets/%s nao encontrado: usando personagem provisorio.", ARQUIVO_SPRITE);
        return;
    }
    sprite_ = LoadTexture(Assets::caminho(ARQUIVO_SPRITE).c_str());
    if (sprite_.id == 0 || sprite_.width < TAM_JOGADOR || sprite_.height < TAM_JOGADOR) {
        TraceLog(LOG_ERROR, "Nao consegui usar assets/%s (precisa ser PNG com quadros 64x64).", ARQUIVO_SPRITE);
        if (sprite_.id != 0) UnloadTexture(sprite_);
        sprite_ = Texture2D{};
        return;
    }
    SetTextureFilter(sprite_, TEXTURE_FILTER_POINT);
    colunas_ = sprite_.width / TAM_JOGADOR;
    quadros_ = colunas_ * (sprite_.height / TAM_JOGADOR);
    temSprite_ = true;
    TraceLog(LOG_INFO, "Sprite carregado: %d quadros (%d colunas).", quadros_, colunas_);
}

void Player::descarregarSprite() {
    if (temSprite_) UnloadTexture(sprite_);
    sprite_ = Texture2D{};
    temSprite_ = false;
}

void Player::mover(float direcao, float dt) {
    andando_ = direcao != 0.0f;
    if (andando_) {
        x += direcao * VEL_JOGADOR * dt;
        olhandoDireita = direcao > 0.0f;
        fase_ += dt * 11.0f;
        tempoAnim_ += dt;
    } else {
        fase_ = 0.0f;
        tempoAnim_ = 0.0f;
    }
}

void Player::desenhar(float camX, float chao) const {
    if (temSprite_) desenharSprite(camX, chao);
    else            desenharProvisorio(camX, chao);
}

void Player::desenharSprite(float camX, float chao) const {
    int q = SPRITE_QUADRO_PARADO;
    if (andando_ && quadros_ > 1) q = (int)(tempoAnim_ * SPRITE_FPS) % quadros_;
    if (q < 0 || q >= quadros_) q = 0;

    float sx = (float)((q % colunas_) * TAM_JOGADOR);
    float sy = (float)((q / colunas_) * TAM_JOGADOR);
    bool espelhar = (olhandoDireita != SPRITE_OLHA_DIREITA);
    Rectangle src{sx, sy, espelhar ? -(float)TAM_JOGADOR : (float)TAM_JOGADOR, (float)TAM_JOGADOR};
    Rectangle dst{x - camX - LARGURA_JOGADOR / 2.0f, chao - LARGURA_JOGADOR + SPRITE_AJUSTE_PES, LARGURA_JOGADOR, LARGURA_JOGADOR};
    DrawTexturePro(sprite_, src, dst, Vector2{0, 0}, 0.0f, WHITE);
}

void Player::desenharProvisorio(float camX, float chao) const {
    const float K  = ESCALA_JOGADOR;
    const float f  = olhandoDireita ? 1.0f : -1.0f;      // espelha tudo conforme a direção
    const float cx = x - camX;                            // centro na tela
    const float s  = andando_ ? std::sin(fase_) : 0.0f;
    const float bob = andando_ ? std::fabs(std::sin(fase_)) * 2.5f : 0.0f;
    const float topo = -TAM_JOGADOR - bob;                // topo da caixa, relativo aos pés (y=0)

    const Color contorno = {20, 12, 30, 255};
    const Color cabelo   = {70, 40, 40, 255};
    const Color pele     = {246, 214, 190, 255};
    const Color vestido  = {214, 120, 150, 255};
    const Color vestidoE = {170, 86, 118, 255};
    const Color meia     = {236, 232, 240, 255};
    const Color sapato   = {60, 36, 52, 255};

    auto PX = [&](float dx) { return cx + f * dx * K; };   // x da tela a partir do deslocamento espelhado
    auto PY = [&](float y)  { return chao + y * K; };      // y da tela a partir de y relativo aos pés
    auto R = [&](float dx, float y, float w, float h, Color c) { // retângulo espelhável
        float xa = PX(dx), xb = PX(dx + w);
        DrawRectangle((int)std::fmin(xa, xb), (int)PY(y), (int)std::ceil(w * K), (int)std::ceil(h * K), c);
    };
    auto C = [&](float dx, float y, float r, Color c) { DrawCircle((int)PX(dx), (int)PY(y), r * K, c); };
// personagem teste
    // sombra no chão
    DrawEllipse((int)cx, (int)chao, 20 * K, 4 * K, Color{0, 0, 0, 90});

    // pernas (alternam ao andar)
    float pa = s * 7.0f, pb = -s * 7.0f;
    R(-10 + pa - 1, topo + 46, 10, 15, contorno); R(-9 + pa, topo + 47, 8, 12, meia);   R(-10 + pa, topo + 59, 11, 5, sapato);
    R(2 + pb - 1,   topo + 46, 10, 15, contorno); R(3 + pb, topo + 47, 8, 12, meia);    R(2 + pb, topo + 59, 11, 5, sapato);

    // braço de trás
    R(-14 - s * 4, topo + 30, 6, 14, pele);

    // vestido (trapézio) com contorno
    DrawTriangle(Vector2{cx - 17 * K, PY(topo + 50)}, Vector2{cx + 17 * K, PY(topo + 50)}, Vector2{cx, PY(topo + 24)}, contorno);
    DrawTriangle(Vector2{cx - 15 * K, PY(topo + 48)}, Vector2{cx + 15 * K, PY(topo + 48)}, Vector2{cx, PY(topo + 27)}, vestido);
    R(-15, topo + 44, 30, 4, vestidoE);

    // braço da frente
    R(8 + s * 4, topo + 30, 6, 14, pele);

    // cabeça + cabelo
    C(0, topo + 17, 17, contorno);
    C(0, topo + 17, 15, pele);
    C(-3, topo + 12, 15, cabelo);        // massa do cabelo (para trás)
    R(-14, topo + 14, 6, 20, cabelo);    // mecha de trás
    R(8, topo + 14, 6, 20, cabelo);      // mecha da frente
    R(2, topo + 9, 13, 6, cabelo);       // franja
    R(8, topo + 18, 3, 4, contorno);     // olho
    R(10, topo + 18, 1, 2, Color{255, 255, 255, 255});
    R(-12, topo + 4, 6, 6, Color{230, 80, 110, 255}); // laço
}
