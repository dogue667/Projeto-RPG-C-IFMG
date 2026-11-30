#pragma once
#include "Assets.hpp"
#include "Player.hpp"
#include "Scene.hpp"
#include <string>
#include <vector>

// Lê assets/salas.txt, mantém a lista ordenada de salas, move o jogador e faz as transições.
class World {
public:
    bool carregar(const std::string& arquivo);         // false se o arquivo for inválido
    void iniciar(const std::string& idInicial = "");   // entra na primeira sala (ou na indicada)
    void atualizar(float dt);
    void desenhar() const;                             // desenha em coordenadas lógicas 1024x720
    void reiniciarJogo();
    void pularPara(int indice);                        // atalho para gravação (PageUp/PageDown)
    void descarregar();

    int  indiceAtual() const { return atual_; }
    int  totalSalas() const { return (int)salas_.size(); }
    const Scene& salaAtual() const { return salas_[atual_]; }
    float posX() const { return player_.x; }

private:
    enum class Estado { Jogando, Saindo, Entrando };

    void iniciarTransicao(int destino, bool avancando);
    void trocarSala();
    float camera() const;
    bool validarArquivos() const;

    Assets assets_;
    std::vector<Scene> salas_;
    Player player_;
    int atual_ = -1;
    int destino_ = -1;
    bool avancando_ = true;
    Estado estado_ = Estado::Entrando;
    float fade_ = 1.0f;       // 0 = tela limpa, 1 = tela coberta
    Color fadeCor_ = BLACK;
};
