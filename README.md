# Protótipo RPG 2D (C++ / Raylib)

Protótipo navegável para gravar o trailer. Andar só para esquerda/direita, progressão da esquerda para a direita, transições com fade, e **salas específicas para cada animação** (gaveta, portas, olhos, queda, estante).

## Controles
| Tecla | Ação |
|---|---|
| `A` / `←` | andar para a esquerda |
| `D` / `→` | andar para a direita |
| `ESC` | fechar o jogo |
| `R` | reiniciar do começo (útil entre takes) |
| `PageDown` / `PageUp` | pular para a sala seguinte / anterior (só para gravação) |
| `F11` | tela cheia |
| `F1` | mostra nome da sala, posição e FPS |

Para começar direto numa sala: `./rpg gaveta` (use o `id` da sala no `salas.txt`).

## Instalar dependências (Zorin OS 18 / Ubuntu)
```bash
sudo apt update
sudo apt install build-essential git pkg-config libgl1-mesa-dev libx11-dev libxrandr-dev libxi-dev libxcursor-dev libxinerama-dev
```
Depois a Raylib (versão 5.x). Tente primeiro o pacote:
```bash
sudo apt install libraylib-dev
```
Se não existir no seu repositório, compile a Raylib:
```bash
git clone --depth 1 --branch 5.5 https://github.com/raysan5/raylib.git
cd raylib/src
make PLATFORM=PLATFORM_DESKTOP
sudo make install
sudo ldconfig
```

## Compilar e executar
```bash
make        # gera ./rpg
./rpg       # (ou: make run)
make clean  # limpa
```
Rode a partir da pasta do projeto (ou deixe o `rpg` ao lado da pasta `assets/`).

## Roteiro atual (ordem das salas)
| # | id | Artes | Observação |
|---|---|---|---|
| 1 | `quarto_azul` | imagem do WhatsApp (convertida p/ PNG) | **início do jogo** |
| 2 | `corredor_a` | corredor1→2→3 | 3 telas emendadas; armário, mesa e cadeira decoram o corredor2 |
| 3 | `corredor_estante` | corredor4→5, corredor6 | **anim**: ao passar do meio da 1ª tela a estante despenca (tremor + poeira) |
| 4 | `gaveta` | gaveta (GIF) + gaveta com chave | **anim**: passa da gaveta → ela abre → zoom na chave → porta abre; só dá para sair pela porta |
| 5 | `quarto` | quarto (após entrar) | |
| 6–10 | `memoria1`, `memoria2`, `memoria3_sozinha`, `memoria3_comoda`, `memoria4` | memórias | flash claro + vinheta; na memória 2 o carrinho desliza até você |
| 11 | `escola` | escola1→2→3 | 3 telas; sai pela porta aberta |
| 12 | `portas` | mundo das portas (GIF) | **anim**: as correntes da porta cinza caem quando você se aproxima |
| 13 | `ultima_cena` | última cena | |
| 14 | `final` | olho fechando (GIF) | **anim**: ao andar os olhos fecham, escurece e aparece FIM |

O jogo começa na **primeira** sala do `salas.txt`. Para testar outra sala sem mexer no arquivo: `./rpg gaveta`.

Salas `despertar` (olhos abrindo) e `queda` (teto) foram retiradas do roteiro; os quadros continuam em `assets/animacoes/olhos_abrindo_*.png` e os blocos podem ser recolocados no `salas.txt` quando quiser.

Não usadas (ficaram em `assets/referencia_nao_usadas/`): as 7 "Captura de tela" são só prints de quadros dos GIFs (a gaveta/portas já usam os quadros originais). `após esntrar no quarto (1).png` era **idêntica** à outra e foi descartada.

## Estrutura
```
RPG/
├── assets/
│   ├── salas.txt          <- ORDEM e configuração das salas (edite aqui!)
│   ├── cenarios/          <- fundos 1024x720
│   ├── objetos/           <- carrinho, armário, mesa, cadeira (recortados), gaveta com chave
│   └── animacoes/         <- quadros dos GIFs em PNG (gaveta_0.png...) + originais/*.gif
├── src/
│   ├── main.cpp           <- janela, loop, teclas
│   ├── World.*            <- lê salas.txt, movimento, transições/fade
│   ├── Scene.*            <- desenho de cada sala e eventos animados
│   ├── Player.*           <- personagem provisório 64x64
│   ├── Assets.*           <- cache de texturas (carrega/descarrega por sala)
│   └── config.hpp         <- tamanho, velocidade, tempo de fade
├── Makefile
└── README.md
```

## Adicionar, remover e reorganizar cenários (`assets/salas.txt`)
**A ordem dos blocos `[sala]` é a ordem do jogo**: sair pela direita vai para o bloco de baixo, pela esquerda para o de cima.

* **Reorganizar:** recorte um bloco `[sala] ...` inteiro e cole em outro lugar. Sem recompilar.
* **Remover:** apague o bloco (ou comente com `#`).
* **Adicionar uma tela simples:** copie a arte para `assets/cenarios/` e acrescente
  ```
  [sala] minha_sala
  chao   = 690
  painel = cenarios/minha_arte.png
  ```
* **Sala longa:** repita `painel = ...` (cada um vira 1 tela de 1024 px, emendadas na ordem).
* **`chao`** é o y (0–720) dos pés do personagem. Ajuste até ele "pisar" no chão da arte (`F1` ajuda).
* **Entrar numa porta ao invés da borda:** `saida_x = X` (X em pixels da sala inteira).

Chaves disponíveis: `nome`, `painel`, `telas`, `chao`, `voltar` (sim/nao), `saida_x`, `efeito` (`nenhum|memoria|queda|escuro`), `evento` (`nenhum|olhos_abrindo|olho_fechando|estante|gaveta|portas|carrinho`), `gatilho` (x que dispara o evento), `anim` (`prefixo quantidade_de_quadros`), `objeto`, `objeto_painel`, `escala`, `x_final`, `popup`, `prop` (`arquivo x escala`).

Ao abrir o jogo, qualquer arquivo citado que não exista é listado no terminal (e aparece uma tela magenta no lugar, sem travar).

## Personagem e sprite sheet
O personagem aparece com **128×128 px** (sprite 64×64 ampliado 2×). Para mudar o tamanho: `ESCALA_JOGADOR` em `src/config.hpp` (3.0 = 192 px) e rode `make` de novo.

Para usar o seu sprite, salve como **`assets/personagem/andando.png`** (não precisa recompilar):
* PNG com fundo transparente, quadros de **64×64 lado a lado** (esquerda → direita; com várias linhas, lê linha por linha). Ex.: 6 quadros = imagem de 384×64.
* Desenhado olhando para a **direita** (o jogo espelha para a esquerda). Se o seu olha para a esquerda, troque `SPRITE_OLHA_DIREITA` para `false` no `config.hpp`.
* O quadro 0 é usado quando o personagem está parado; ao andar, os quadros rodam em loop (`SPRITE_FPS`, padrão 8).
* Se ele "flutuar" ou afundar no chão, ajuste `SPRITE_AJUSTE_PES` (ou o `chao` da sala no `salas.txt`).

Sem o arquivo, o jogo usa o personagem provisório feito em código (`Player.cpp`), também ampliado.
