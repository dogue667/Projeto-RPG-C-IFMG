#pragma once
#include "raylib.h"

// Personagem. Se existir assets/personagem/andando.png usa o sprite sheet;
// senão desenha o personagem provisório (formas geométricas).
// x = centro horizontal (coordenada da sala); chao = linha onde ficam os pés.
class Player {
public:
    float x = 100.0f;
    bool  olhandoDireita = true;

    void carregarSprite();                  // chame depois de abrir a janela (seguro chamar várias vezes)
    void descarregarSprite();
    void mover(float direcao, float dt);    // direcao: -1, 0 ou 1
    void parar() { andando_ = false; }
    void desenhar(float camX, float chao) const;

private:
    void desenharProvisorio(float camX, float chao) const;
    void desenharSprite(float camX, float chao) const;

    bool  andando_ = false;
    float fase_ = 0.0f;     // fase da caminhada provisória
    float tempoAnim_ = 0.0f;
    Texture2D sprite_{};
    bool  temSprite_ = false;
    int   colunas_ = 0, quadros_ = 0;
};
