#pragma once
// Constantes globais do protótipo. Mude aqui para ajustar o "feeling" do jogo.

constexpr int   LARGURA      = 1024;   // resolução lógica (tamanho das artes)
constexpr int   ALTURA       = 720;
constexpr int   TAM_JOGADOR  = 64;     // tamanho de cada quadro do sprite (64x64)
constexpr float ESCALA_JOGADOR = 4.0f; // aumenta o personagem na tela (2.0 = 128x128)
constexpr float LARGURA_JOGADOR = TAM_JOGADOR * ESCALA_JOGADOR;
constexpr float VEL_JOGADOR  = 240.0f; // pixels por segundo
constexpr float MARGEM_BORDA = LARGURA_JOGADOR / 2.0f; // distância do centro do jogador até a borda da sala
constexpr float TEMPO_FADE   = 0.45f;  // segundos de fade-out (e de fade-in)
constexpr float SPAWN_ENTRADA = 100.0f; // onde o jogador aparece ao entrar pela esquerda

// ---- sprite sheet: assets/personagem/andando.png ----
// Quadros 64x64 lado a lado (esquerda -> direita; se houver várias linhas, lê linha por linha).
constexpr const char* ARQUIVO_SPRITE      = "personagem/andando.png";
constexpr float SPRITE_FPS                = 8.0f;  // velocidade da animação de caminhada
constexpr bool  SPRITE_OLHA_DIREITA       = true;  // o desenho original olha para a direita? (false = esquerda)
constexpr int   SPRITE_QUADRO_PARADO      = 0;     // quadro usado quando o personagem está parado
constexpr float SPRITE_AJUSTE_PES         = 0.0f;  // sobe/desce o sprite (px da tela) se ele "flutuar" ou afundar
