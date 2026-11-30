#include "raylib.h"
#include "World.hpp"
#include "config.hpp"
#include <cstdio>
#include <string>

// Uso: ./rpg [id_da_sala]   (ex.: ./rpg gaveta  -> começa direto na sala da gaveta, bom para gravar)
int main(int argc, char** argv) {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(LARGURA, ALTURA, "Prototipo RPG");
    SetWindowMinSize(LARGURA / 2, ALTURA / 2);
    SetTargetFPS(60);

    // permite rodar de qualquer pasta
    if (!DirectoryExists("assets")) ChangeDirectory(GetApplicationDirectory());

    World mundo;
    if (!mundo.carregar("assets/salas.txt")) {
        std::fprintf(stderr, "Erro: nao foi possivel carregar assets/salas.txt\n");
        CloseWindow();
        return 1;
    }
    mundo.iniciar(argc > 1 ? argv[1] : "");

    RenderTexture2D tela = LoadRenderTexture(LARGURA, ALTURA);
    SetTextureFilter(tela.texture, TEXTURE_FILTER_BILINEAR);
    bool debug = false;

    while (!WindowShouldClose()) {            // ESC fecha (tecla de saída padrão da Raylib)
        float dt = GetFrameTime();
        if (dt > 0.1f) dt = 0.1f;             // evita saltos após travadas

        if (IsKeyPressed(KEY_F11)) ToggleFullscreen();
        if (IsKeyPressed(KEY_F1)) debug = !debug;
        if (IsKeyPressed(KEY_R)) mundo.reiniciarJogo();
        if (IsKeyPressed(KEY_PAGE_DOWN)) mundo.pularPara(mundo.indiceAtual() + 1);
        if (IsKeyPressed(KEY_PAGE_UP))   mundo.pularPara(mundo.indiceAtual() - 1);

        mundo.atualizar(dt);

        BeginTextureMode(tela);
        ClearBackground(BLACK);
        mundo.desenhar();
        if (debug) {
            DrawRectangle(0, 0, 420, 56, Color{0, 0, 0, 160});
            DrawText(TextFormat("%d/%d  %s", mundo.indiceAtual() + 1, mundo.totalSalas(), mundo.salaAtual().id.c_str()), 8, 6, 20, WHITE);
            DrawText(TextFormat("x=%.0f  FPS=%d", mundo.posX(), GetFPS()), 8, 30, 20, WHITE);
        }
        EndTextureMode();

        // escala mantendo proporção (barras pretas se a janela for redimensionada)
        BeginDrawing();
        ClearBackground(BLACK);
        float esc = (float)GetScreenWidth() / LARGURA;
        float escY = (float)GetScreenHeight() / ALTURA;
        if (escY < esc) esc = escY;
        float w = LARGURA * esc, h = ALTURA * esc;
        Rectangle src{0, 0, (float)LARGURA, -(float)ALTURA};
        Rectangle dst{(GetScreenWidth() - w) / 2, (GetScreenHeight() - h) / 2, w, h};
        DrawTexturePro(tela.texture, src, dst, Vector2{0, 0}, 0.0f, WHITE);
        EndDrawing();
    }

    mundo.descarregar();
    UnloadRenderTexture(tela);
    CloseWindow();
    return 0;
}
