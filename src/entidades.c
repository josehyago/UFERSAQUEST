// Entidades.c
#include <stdio.h>
#include "entidades.h"
#include "ui.h"

// FUNÇÃO: inicializarJogador
// PARÂMETROS: j - ponteiro para o jogador a preencher; posInicial - posição (pixels) onde ele nasce.
// POR QUE: toda struct precisa de valores iniciais; sem isso ficaria com "lixo" de memória.
// PARA QUE SERVE: define nome, vida, tamanhos, velocidade e zera mochila e animação. A textura (imagem) é carregada depois, na main.
void inicializarJogador(Jogador *j, Vector2 posInicial){
    snprintf(j->nome, sizeof(j->nome), "%s", "Caloura"); // copia o nome respeitando o tamanho do vetor
    j->hp = HP_MAXIMO;        // vida inicial
    j->score = 0;
    j->pos = posInicial;      // posição inicial passada como parâmetro
    j->tamanho = 80.0f;       // sprite desenhado com 80x80 pixels
    j->hitbox = 56.0f;        // área de colisão menor que o sprite, para caber em portas e corredores
    j->velocidade = 4.0f;     // pixels por frame
    j->qtdItens = 0;          // mochila começa vazia
    j->frameAtual = 0;
    j->tempoAnimacao = 0.0f;
    j->linhaAnimacao = 0;
    j->espelharSprite = false;
}

// Dados fixos de cada inimigo. O inimigo da fase N é a posição N-1 desta tabela.
// Para trocar nome, vida ou sprite de um inimigo, é só mudar a linha dele. Sprites que ainda não existem não travam o jogo.
typedef struct{
    const char *nome;   // nome mostrado no combate (máximo 19 letras)
    const char *sprite; // arquivo da imagem
    int hp;             // vida inicial
    bool boss;          // true = chefe final
} DadosInimigo;

#define PASTA_SPRITES "../assets/images/"

static const DadosInimigo CATALOGO[MAX_FASES] = {
    { "Bug de C",         PASTA_SPRITES "bug_de_c.png",         60,  false },
    { "naodef",           PASTA_SPRITES "naodef.png",           60,  false },
    { "naodef",           PASTA_SPRITES "naodef.png",           80,  false },
    { "Loop Infinito",    PASTA_SPRITES "loop_infinito.png",    80,  false },
    { "naodef",           PASTA_SPRITES "naodef.png",           100, false },
    { "Segfault Sombrio", PASTA_SPRITES "segfault_sombrio.png", 100, false },
    { "naodef",           PASTA_SPRITES "naodef.png",           120, false },
    { "naodef",           PASTA_SPRITES "naodef.png",           120, false },
    { "naodef",           PASTA_SPRITES "naodef.png",           140, false },
    { "naodef",           PASTA_SPRITES "naodef.png",           180, true  }
};

// FUNÇÃO: carregarTexturaInimigo
// PARÂMETROS: fase - fase do inimigo (1 a MAX_FASES).
// POR QUE: cada inimigo tem a sua própria imagem, definida na tabela CATALOGO.
// PARA QUE SERVE: RETORNA a textura do inimigo da fase, ou uma textura inválida (id 0) se o arquivo ainda não existir. Quem chamou deve descarregar com UnloadTexture ao fechar o jogo.
Texture2D carregarTexturaInimigo(int fase){
    if (fase < 1 || fase > MAX_FASES) return (Texture2D){ 0 };
    return carregarTexturaOpcional(CATALOGO[fase - 1].sprite);
}

// FUNÇÃO: inicializarInimigo (uso interno deste arquivo)
// PARÂMETROS: i - inimigo a preencher; dados - linha do CATALOGO; fase - fase onde ele vive; lin e col - tile onde ele nasce; textura - imagem dele.
// POR QUE: toda struct precisa de valores iniciais, e o nome, a vida e o tipo vêm do catálogo.
// PARA QUE SERVE: preenche o inimigo e o posiciona no centro do tile (lin, col), com a hitbox centralizada nele. A textura é só copiada (struct leve).
static void inicializarInimigo(Inimigo *i, const DadosInimigo *dados, int fase, int lin, int col, Texture2D textura){
    snprintf(i->nome, sizeof(i->nome), "%s", dados->nome); // copia o nome com limite de tamanho
    i->hp = dados->hp;
    i->boss = dados->boss;
    i->tamanho = 140.0f;   // lado do sprite do inimigo
    i->hitbox = 80.0f;     // colisão menor que o sprite e que 1 tile (100px), para caber em corredores

    // Centro do tile onde ele nasce; a hitbox (colada na base do sprite) fica centralizada nele.
    float centroX = col * MAPA_TILE_SIZE + MAPA_TILE_SIZE / 2.0f;
    float centroY = lin * MAPA_TILE_SIZE + MAPA_TILE_SIZE / 2.0f;
    i->pos = (Vector2){ centroX - i->tamanho / 2.0f, centroY - i->tamanho + i->hitbox / 2.0f };
    i->spawn = i->pos;     // lembra de onde veio

    i->fase = fase;        // fase em que ele aparece
    i->ativo = true;       // começa vivo
    i->textura = textura;  // imagem própria
}

// FUNÇÃO: adicionarInimigoDaFase
// PARÂMETROS: vetor - vetor de inimigos; qtd - ponteiro para a quantidade em uso (é alterada aqui); fase - fase do inimigo; lin e col - tile onde ele nasce (marcação do mapa); textura - imagem dele.
// POR QUE: cada fase tem o seu inimigo (nome, vida e sprite vêm do CATALOGO) e o vetor tem tamanho fixo (MAX_INIMIGOS).
// PARA QUE SERVE: cria o inimigo da fase na próxima posição livre do vetor. RETORNA false se o vetor estiver cheio ou a fase for inválida.
bool adicionarInimigoDaFase(Inimigo *vetor, int *qtd, int fase, int lin, int col, Texture2D textura){
    if (*qtd >= MAX_INIMIGOS || fase < 1 || fase > MAX_FASES) return false;

    inicializarInimigo(&vetor[*qtd], &CATALOGO[fase - 1], fase, lin, col, textura);
    (*qtd)++;
    return true;
}

// FUNÇÃO: faseTemInimigoVivo
// PARÂMETROS: vetor e qtd - os inimigos e quantos existem; fase - fase a verificar.
// POR QUE: as portas de uma fase abrem quando não resta nenhum inimigo vivo nela.
// PARA QUE SERVE: RETORNA true se ainda existe algum inimigo vivo na fase.
// COMPLEXIDADE: O(n), n = quantidade de inimigos.
bool faseTemInimigoVivo(const Inimigo *vetor, int qtd, int fase){
    for (int k = 0; k < qtd; k++){
        if (vetor[k].ativo && vetor[k].fase == fase) return true;
    }
    return false;
}

// FUNÇÃO: obterHitbox
// PARÂMETROS: j - ponteiro (somente leitura) para o jogador.
// POR QUE: o sprite (80px) é maior que a área de colisão (56px). Com o sprite inteiro, portas e corredores de 1 tile (100px) ficariam difíceis de atravessar.
// PARA QUE SERVE: RETORNA o retângulo de colisão, centralizado na horizontal e colado nos "pés" do sprite. Toda colisão do jogador (mapa, inimigo, itens, portas) deve usar esta função.
Rectangle obterHitbox(const Jogador *j){
    return (Rectangle){
        j->pos.x + (j->tamanho - j->hitbox) / 2.0f, // x: centraliza (a sobra é dividida entre os dois lados)
        j->pos.y + (j->tamanho - j->hitbox),        // y: base da hitbox alinhada com a base do sprite
        j->hitbox,                                  // largura da colisão
        j->hitbox                                   // altura da colisão
    };
}

// FUNÇÃO: obterHitboxInimigo
// PARÂMETROS: i - ponteiro (somente leitura) para o inimigo.
// POR QUE: o sprite (140px) é maior que um tile (100px); com ele inteiro como colisão o inimigo nunca caberia num corredor e encostaria na jogadora de longe.
// PARA QUE SERVE: RETORNA o retângulo de colisão do inimigo, centralizado na horizontal e colado na base do sprite (igual à hitbox da jogadora).
Rectangle obterHitboxInimigo(const Inimigo *i){
    return (Rectangle){
        i->pos.x + (i->tamanho - i->hitbox) / 2.0f, // x: centraliza
        i->pos.y + (i->tamanho - i->hitbox),        // y: base da hitbox alinhada com a base do sprite
        i->hitbox,
        i->hitbox
    };
}

// FUNÇÃO: moverJogador
// PARÂMETROS: j - jogador a mover; vetor_mapa, linhas, colunas - o mapa, para testar colisão.
// POR QUE: o movimento precisa respeitar paredes e manter a mesma velocidade em qualquer direção.
// PARA QUE SERVE: lê o teclado (WASD/setas), move o jogador testando colisão em cada eixo separado (assim ele "desliza" na parede) e atualiza a animação do sprite.
void moverJogador(Jogador *j, int **vetor_mapa, int linhas, int colunas){
    // Lê a direção desejada: dx/dy ficam em -1, 0 ou +1.
    float dx = 0, dy = 0;
    if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) dx += 1;
    if (IsKeyDown(KEY_LEFT)  || IsKeyDown(KEY_A)) dx -= 1;
    if (IsKeyDown(KEY_DOWN)  || IsKeyDown(KEY_S)) dy += 1;
    if (IsKeyDown(KEY_UP)    || IsKeyDown(KEY_W)) dy -= 1;

    bool movendo = (dx != 0 || dy != 0);

    // Na diagonal, multiplica por ~0.7071 (1/raiz de 2) para não andar mais rápido que na reta.
    if (dx != 0 && dy != 0){ dx *= 0.7071f; dy *= 0.7071f; }

    // Eixo X: move e, se a hitbox bater em algo, volta para a posição anterior.
    float xAnterior = j->pos.x;
    j->pos.x += dx * j->velocidade;
    if (checarColisaoComMapa(vetor_mapa, linhas, colunas, obterHitbox(j))) j->pos.x = xAnterior;

    // Eixo Y: mesma lógica (já usando o X validado).
    float yAnterior = j->pos.y;
    j->pos.y += dy * j->velocidade;
    if (checarColisaoComMapa(vetor_mapa, linhas, colunas, obterHitbox(j))) j->pos.y = yAnterior;

    // Escolhe a linha da spritesheet: 2 = lados, 0 = frente, 1 = costas.
    // O sprite lateral original olha para a esquerda, então ao ir para a direita ele é espelhado.
    if (dx != 0){ j->linhaAnimacao = 2; j->espelharSprite = (dx > 0); }
    if (dy > 0) j->linhaAnimacao = 0;
    if (dy < 0) j->linhaAnimacao = 1;

    if (movendo){
        // Acumula o tempo e troca de quadro a cada 0,15 s (ciclo de 4 quadros).
        j->tempoAnimacao += GetFrameTime();
        if (j->tempoAnimacao >= 0.15f){
            j->tempoAnimacao = 0.0f;
            j->frameAtual = (j->frameAtual + 1) % 4;
        }
    } else {
        // Parado: volta para o quadro em pé.
        j->frameAtual = 0;
        j->tempoAnimacao = 0.0f;
    }
}

// FUNÇÃO: inimigoTocado
// PARÂMETROS: j - jogador; i e qtd - os inimigos e quantos existem; fase - fase onde o jogador está.
// POR QUE: com vários inimigos a main não deve testar um por um; e a colisão fica num lugar só.
// PARA QUE SERVE: RETORNA o índice do primeiro inimigo vivo, da fase atual, cuja hitbox encosta na hitbox do jogador, ou -1 se nenhum encostou.
// COMPLEXIDADE: O(n), n = quantidade de inimigos.
int inimigoTocado(const Jogador *j, const Inimigo *i, int qtd, int fase){
    Rectangle hitboxJogador = obterHitbox(j);

    for (int k = 0; k < qtd; k++){
        // Só conta inimigo vivo e que esteja na fase em que o jogador está.
        if (!i[k].ativo || i[k].fase != fase) continue;

        if (CheckCollisionRecs(hitboxJogador, obterHitboxInimigo(&i[k]))) return k;
    }
    return -1;
}

// FUNÇÃO: desenharJogador
// PARÂMETROS: j - jogador (somente leitura).
// POR QUE: a imagem do personagem é uma grade de quadros; é preciso recortar só o quadro certo.
// PARA QUE SERVE: desenha o quadro atual da caloura.png (grade de 4 colunas x 3 linhas), escalado para o tamanho do sprite e espelhado quando necessário.
void desenharJogador(const Jogador *j){
    // Tamanho de um quadro dentro da imagem.
    float larguraQuadro = (float)j->textura.width / 4.0f;
    float alturaQuadro = (float)j->textura.height / 3.0f;

    // Largura negativa no recorte faz a Raylib espelhar a imagem horizontalmente.
    float larguraRecorte = j->espelharSprite ? -larguraQuadro : larguraQuadro;

    // Fonte = pedaço da imagem a copiar (coluna = frameAtual, linha = linhaAnimacao).
    Rectangle fonte = {
        j->frameAtual * larguraQuadro,
        j->linhaAnimacao * alturaQuadro,
        larguraRecorte,
        alturaQuadro
    };

    // Destino = onde e com que tamanho o quadro aparece no mapa.
    Rectangle destino = { j->pos.x, j->pos.y, j->tamanho, j->tamanho };
    Vector2 origem = { 0.0f, 0.0f }; // sem rotação, então a origem é o canto superior esquerdo

    DrawTexturePro(j->textura, fonte, destino, origem, 0.0f, WHITE);
}

// FUNÇÃO: desenharSpriteInimigo
// PARÂMETROS: i - inimigo (somente leitura); destino - retângulo da tela onde o sprite deve caber.
// POR QUE: o mapa e a tela de combate desenham o inimigo em tamanhos diferentes, e sprites que ainda não existem precisam de um substituto.
// PARA QUE SERVE: desenha a imagem do inimigo dentro de destino, sem deformar (mantém a proporção), centralizada na horizontal e colada na base. Se o inimigo ainda não tem sprite, desenha um quadrado colorido com o nome dele.
void desenharSpriteInimigo(const Inimigo *i, Rectangle destino){
    if (IsTextureValid(i->textura)){
        // Escala em que a imagem inteira cabe em destino (a menor das duas razões).
        float escalaX = destino.width / i->textura.width;
        float escalaY = destino.height / i->textura.height;
        float escala = (escalaX < escalaY) ? escalaX : escalaY;

        float largura = i->textura.width * escala;
        float altura = i->textura.height * escala;
        Rectangle fonte = { 0, 0, (float)i->textura.width, (float)i->textura.height };
        Rectangle dest = { destino.x + (destino.width - largura) / 2.0f, destino.y + destino.height - altura, largura, altura };
        DrawTexturePro(i->textura, fonte, dest, (Vector2){ 0, 0 }, 0.0f, WHITE);
        return;
    }

    // Sem sprite: quadrado com cor própria de cada fase (o chefe é vinho) e o nome escrito dentro.
    float lado = (destino.width < destino.height) ? destino.width : destino.height;
    Rectangle quadrado = { destino.x + (destino.width - lado) / 2.0f, destino.y + destino.height - lado, lado, lado };
    DrawRectangleRec(quadrado, i->boss ? MAROON : ColorFromHSV(i->fase * 36.0f, 0.55f, 0.85f));
    DrawRectangleLinesEx(quadrado, 3, BLACK);

    // Letra do tamanho que couber na largura do quadrado.
    int tamanhoTexto = (int)(lado / 8);
    while (tamanhoTexto > 10 && medirTexto(i->nome, tamanhoTexto) > lado - 10) tamanhoTexto--;
    desenharTexto(i->nome, (int)(quadrado.x + (lado - medirTexto(i->nome, tamanhoTexto)) / 2), (int)(quadrado.y + lado / 2 - tamanhoTexto / 2), tamanhoTexto, WHITE);
}

// FUNÇÃO: desenharInimigos
// PARÂMETROS: i e qtd - os inimigos e quantos existem; fase - fase que está na tela.
// POR QUE: tira da main o laço (e o filtro de fase/vivo) de desenho dos inimigos.
// PARA QUE SERVE: desenha todos os inimigos vivos da fase. Deve ser chamada entre BeginMode2D e EndMode2D (usa coordenadas do mapa).
// COMPLEXIDADE: O(n), n = quantidade de inimigos.
void desenharInimigos(const Inimigo *i, int qtd, int fase){
    for (int k = 0; k < qtd; k++){
        if (!i[k].ativo || i[k].fase != fase) continue;
        desenharSpriteInimigo(&i[k], (Rectangle){ i[k].pos.x, i[k].pos.y, i[k].tamanho, i[k].tamanho });
    }
}