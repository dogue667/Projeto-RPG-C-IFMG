#pragma once
#include "raylib.h"
#include "Assets.hpp"
#include "Player.hpp"
#include <string>
#include <vector>

enum class Efeito { Nenhum, Memoria, Queda, Escuro };
enum class Evento { Nenhum, OlhosAbrindo, OlhoFechando, Estante, Gaveta, Portas, Carrinho };

struct Prop { std::string tex; float x; float escala; };

// Uma sala = 1 ou mais "painéis" (imagens 1024x720) emendados na horizontal,
// mais um efeito visual opcional e um evento animado opcional.
// Os campos públicos são preenchidos a partir de assets/salas.txt.
class Scene {
public:
    // ---- dados (vêm do salas.txt) ----
    std::string id, nome;
    std::vector<std::string> paineis;
    int     telas   = 1;        // largura mínima da sala (em telas) quando há poucos painéis
    float   chao    = 672.0f;   // y dos pés do jogador
    Efeito  efeito  = Efeito::Nenhum;
    Evento  evento  = Evento::Nenhum;
    bool    voltar  = true;     // permite voltar à sala anterior pela borda esquerda
    float   saidaX  = -1.0f;    // x (px da sala) que funciona como saída à direita (ex.: uma porta)
    float   gatilho = -1.0f;    // x (px da sala) que dispara o evento
    float   xFinal  = -1.0f;    // posição final do objeto animado (carrinho)
    float   escala  = 1.0f;     // escala do objeto animado
    std::string anim;           // prefixo dos quadros: animacoes/gaveta  -> gaveta_0.png ...
    int     animQuadros = 0;
    std::string objeto;         // textura extra (estante caída / carrinho)
    int     objetoPainel = 0;   // painel que é trocado pela textura "objeto" (evento estante)
    std::string popup;          // imagem em tela cheia (gaveta com chave)
    std::vector<Prop> props;    // móveis decorativos

    // ---- ciclo de vida ----
    float largura() const;
    float xSaida() const;                 // x onde acontece a transição para a direita
    float xEntradaVoltando() const;       // onde o jogador aparece ao voltar para esta sala
    void  entrar(Assets& a);              // carrega texturas
    void  sair(Assets& a);                // descarrega texturas
    void  reiniciar();                    // zera o estado do evento

    void  atualizar(float dt, const Player& p);
    bool  controleBloqueado() const;      // true durante cutscenes curtas
    bool  podeSair() const;               // saída à direita liberada?
    Vector2 tremor() const;               // deslocamento de câmera (tremor de terra)

    void  desenharFundo(const Assets& a, const Player& p, float camX) const;
    void  desenharFrente(const Assets& a, float camX) const;

private:
    std::vector<std::string> arquivos() const;
    std::string quadro(int i) const;
    std::vector<std::string> carregados_;

    float t_ = 0.0f;       // tempo total na sala
    float stageT_ = 0.0f;  // tempo no estágio atual
    int   stage_ = 0;
    bool  fim_ = false;
    mutable float playerX_ = 0.0f;
};
