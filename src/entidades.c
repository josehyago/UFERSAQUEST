// Entidades.c
#include <stdio.h>
#include "entidades.h"
#include "ui.h"
#include <math.h>
#include <stdlib.h>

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
    j->velocidade = 5.5f;     // pixels por frame (caminhando; correndo multiplica por MULT_CORRIDA)
    j->qtdItens = 0;          // mochila começa vazia
    j->frameAtual = 0;
    j->tempoAnimacao = 0.0f;
    j->linhaAnimacao = 0;
    j->espelharSprite = false;
    j->stamina = STAMINA_MAXIMA;
    j->exausta = false;
    j->correndo = false;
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
    { "Bug de C",           PASTA_SPRITES "bug_de_c.png",           60,  false },
    { "naodef",             PASTA_SPRITES "naodef.png",             60,  false },
    { "Lista Encadeada",    PASTA_SPRITES "lista_encadeada.png",    80,  false },
    { "Loop Infinito",      PASTA_SPRITES "loop_infinito.png",      80,  false },
    { "Arquivo Corrompido", PASTA_SPRITES "arquivo_corrompido.png", 100, false },
    { "Segfault Sombrio",   PASTA_SPRITES "segfault_sombrio.png",   100, false },
    { "naodef",             PASTA_SPRITES "naodef.png",             120, false },
    { "naodef",             PASTA_SPRITES "naodef.png",             120, false },
    { "Pilha Estourada",    PASTA_SPRITES "pilha_estourada.png",    140, false },
    { "naodef",             PASTA_SPRITES "naodef.png",             180, true  }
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
    i->tamanho = 160.0f;   // largura da área do sprite do inimigo (o quadro do sprite sheet cabe dentro dela, sem deformar)
    i->hitbox = 80.0f;     // colisão menor que o sprite e que 1 tile (100px), para caber em corredores

    // Centro do tile onde ele nasce; a hitbox (colada na base do sprite) fica centralizada nele.
    float centroX = col * MAPA_TILE_SIZE + MAPA_TILE_SIZE / 2.0f;
    float centroY = lin * MAPA_TILE_SIZE + MAPA_TILE_SIZE / 2.0f;
    i->pos = (Vector2){ centroX - i->tamanho / 2.0f, centroY - i->tamanho + i->hitbox / 2.0f };
    i->spawn = i->pos;     // lembra de onde veio

    i->fase = fase;        // fase em que ele aparece
    i->ativo = true;       // começa vivo
    i->textura = textura;  // imagem própria
    i->velocidade = INIMIGO_VELOCIDADE;
    i->raioVisao = INIMIGO_RAIO_VISAO;
    i->perseguindo = false;
    i->voltando = false;

    // Animação: cada inimigo começa num quadro diferente, para vários juntos não ficarem sincronizados.
    i->frameAtual = GetRandomValue(0, INIMIGO_COLUNAS - 1);
    i->tempoAnimacao = 0.0f;
    i->linhaAnimacao = 0;      // começa de frente
    i->espelharSprite = false;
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
    float dt = GetFrameTime();

    // NOVO: decide se está correndo (SHIFT + movendo + com stamina e não exausta)
    bool querCorrer = (IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT)) && movendo;
    j->correndo = querCorrer && !j->exausta && j->stamina > 0.0f;

    // NOVO: gasta stamina correndo; recupera quando não está correndo
    if (j->correndo){
        j->stamina -= STAMINA_GASTO_POR_SEG * dt;
        if (j->stamina <= 0.0f){
            j->stamina = 0.0f;
            j->exausta = true;   // acabou o fôlego
            j->correndo = false;
        }
    } else {
        j->stamina += STAMINA_RECUP_POR_SEG * dt;
        if (j->stamina > STAMINA_MAXIMA) j->stamina = STAMINA_MAXIMA;
        if (j->exausta && j->stamina >= STAMINA_MIN_PARA_CORRER) j->exausta = false;
    }

    // NOVO: velocidade final do frame (normal ou correndo)
    float velocidadeAtual = j->velocidade * (j->correndo ? MULT_CORRIDA : 1.0f);

    if (dx != 0 && dy != 0){ dx *= 0.7071f; dy *= 0.7071f; }

    float xAnterior = j->pos.x;
    j->pos.x += dx * velocidadeAtual;   // NOVO: usa velocidadeAtual
    if (checarColisaoComMapa(vetor_mapa, linhas, colunas, obterHitbox(j))) j->pos.x = xAnterior;

    float yAnterior = j->pos.y;
    j->pos.y += dy * velocidadeAtual;   // NOVO: usa velocidadeAtual
    if (checarColisaoComMapa(vetor_mapa, linhas, colunas, obterHitbox(j))) j->pos.y = yAnterior;

    if (dx != 0){ j->linhaAnimacao = 2; j->espelharSprite = (dx > 0); }
    if (dy > 0) j->linhaAnimacao = 0;
    if (dy < 0) j->linhaAnimacao = 1;

    if (movendo){
        // NOVO: animação mais rápida quando corre
        float tempoPorQuadro = j->correndo ? 0.09f : 0.15f;
        j->tempoAnimacao += dt;
        if (j->tempoAnimacao >= tempoPorQuadro){
            j->tempoAnimacao = 0.0f;
            j->frameAtual = (j->frameAtual + 1) % 4;
        }
    } else {
        j->frameAtual = 0;
        j->tempoAnimacao = 0.0f;
    }
}
// FUNÇÃO: temLinhaDeVisao (uso interno deste arquivo)
// PARÂMETROS: mapa, linhas, colunas - o mapa; de e para - pontos (pixels) entre os quais se quer saber se há parede.
// POR QUE: o inimigo não pode "enxergar" a jogadora através de uma parede.
// PARA QUE SERVE: caminha em linha reta de "de" até "para", de 20 em 20 pixels, testando um quadradinho em cada ponto. RETORNA false se algum ponto bater em parede.
static bool temLinhaDeVisao(int **mapa, int linhas, int colunas, Vector2 de, Vector2 para){
    float dx = para.x - de.x, dy = para.y - de.y;
    float dist = sqrtf(dx * dx + dy * dy);
    int passos = (int)(dist / 20.0f);

    for (int s = 1; s <= passos; s++){
        float t = (float)s / (float)passos;
        Rectangle sonda = { de.x + dx * t - 2.0f, de.y + dy * t - 2.0f, 4.0f, 4.0f };
        if (checarColisaoComMapa(mapa, linhas, colunas, sonda)) return false;
    }
    return true;
}

// FUNÇÃO: inimigoBate (uso interno deste arquivo)
// PARÂMETROS: mapa, linhas, colunas - o mapa; r - retângulo (hitbox do inimigo) a testar.
// POR QUE: o inimigo não pode atravessar paredes nem portas trancadas (checarColisaoComMapa) e também não deve pisar nas portas abertas, que levariam a jogadora para outra fase.
// PARA QUE SERVE: RETORNA true se o retângulo bate em parede, porta trancada ou porta aberta.
static bool inimigoBate(int **mapa, int linhas, int colunas, Rectangle r){
    if (checarColisaoComMapa(mapa, linhas, colunas, r)) return true;

    int minX = (int)(r.x / MAPA_TILE_SIZE), maxX = (int)((r.x + r.width) / MAPA_TILE_SIZE);
    int minY = (int)(r.y / MAPA_TILE_SIZE), maxY = (int)((r.y + r.height) / MAPA_TILE_SIZE);
    if (minX < 0) minX = 0;
    if (minY < 0) minY = 0;
    if (maxX >= colunas) maxX = colunas - 1;
    if (maxY >= linhas) maxY = linhas - 1;

    for (int i = minY; i <= maxY; i++){
        for (int j = minX; j <= maxX; j++){
            if (mapa[i][j] != TILE_PORTA && mapa[i][j] != TILE_VOLTA) continue;
            Rectangle bloco = { (float)(j * MAPA_TILE_SIZE), (float)(i * MAPA_TILE_SIZE), MAPA_TILE_SIZE, MAPA_TILE_SIZE };
            if (CheckCollisionRecs(r, bloco)) return true;
        }
    }
    return false;
}

// FUNÇÃO: centroDaHitboxEm (uso interno deste arquivo)
// PARÂMETROS: i - inimigo (só o tamanho e a hitbox são usados); pos - posição do canto do sprite.
// POR QUE: precisamos saber onde fica o CENTRO da hitbox tanto na posição atual quanto na posição de origem (spawn).
// PARA QUE SERVE: RETORNA o centro da hitbox (centralizada na horizontal e colada na base do sprite) para a posição pos.
static Vector2 centroDaHitboxEm(const Inimigo *i, Vector2 pos){
    return (Vector2){ pos.x + i->tamanho / 2.0f, pos.y + i->tamanho - i->hitbox / 2.0f };
}

// FUNÇÃO: tileDoPonto (uso interno deste arquivo)
// PARÂMETROS: p - ponto em pixels.
// PARA QUE SERVE: RETORNA a linha e a coluna do tile onde o ponto está.
static PosTile tileDoPonto(Vector2 p){
    return (PosTile){ (int)(p.y / MAPA_TILE_SIZE), (int)(p.x / MAPA_TILE_SIZE) };
}

// FUNÇÃO: proximoPassoParaVoltar (uso interno deste arquivo)
// PARÂMETROS: mapa, linhas, colunas - o mapa; origem - tile onde o inimigo está; destino - tile de origem dele (spawn); proximo - recebe o centro (em pixels) do próximo tile do caminho.
// POR QUE: voltar em linha reta até o spawn travaria em paredes e quinas. Uma busca em largura (BFS) acha o caminho mais curto passando só por grama e terra.
// PARA QUE SERVE: RETORNA true e preenche *proximo com o centro do primeiro tile do menor caminho até o destino; RETORNA false se não existe caminho ou se origem e destino são o mesmo tile.
// COMPLEXIDADE: O(linhas * colunas) no pior caso (cada tile entra na fila no máximo uma vez).
static bool proximoPassoParaVoltar(int **mapa, int linhas, int colunas, PosTile origem, PosTile destino, Vector2 *proximo){
    if (origem.lin < 0 || origem.lin >= linhas || origem.col < 0 || origem.col >= colunas) return false;
    if (destino.lin < 0 || destino.lin >= linhas || destino.col < 0 || destino.col >= colunas) return false;
    if (origem.lin == destino.lin && origem.col == destino.col) return false;

    int total = linhas * colunas;
    int *anterior = (int *) malloc(total * sizeof(int)); // de qual tile viemos (-2 = ainda não visitado, -1 = é a origem)
    int *fila = (int *) malloc(total * sizeof(int));
    if (anterior == NULL || fila == NULL){
        free(anterior);
        free(fila);
        return false;
    }
    for (int k = 0; k < total; k++) anterior[k] = -2;

    const int dLin[4] = { 0, 0, -1, 1 };
    const int dCol[4] = { 1, -1, 0, 0 };
    int ini = origem.lin * colunas + origem.col;
    int fim = destino.lin * colunas + destino.col;
    int cabeca = 0, cauda = 0;
    bool achou = false;

    fila[cauda++] = ini;
    anterior[ini] = -1;

    while (cabeca < cauda && !achou){
        int atual = fila[cabeca++];
        int lin = atual / colunas, col = atual % colunas;

        for (int k = 0; k < 4; k++){
            int nl = lin + dLin[k], nc = col + dCol[k];
            if (nl < 0 || nl >= linhas || nc < 0 || nc >= colunas) continue;

            int idx = nl * colunas + nc;
            if (anterior[idx] != -2) continue; // já visitado

            int tipo = mapa[nl][nc];
            if (tipo != TILE_GRAMA && tipo != TILE_TERRA) continue; // só anda no chão livre

            anterior[idx] = atual;
            if (idx == fim){ achou = true; break; }
            fila[cauda++] = idx;
        }
    }

    if (achou){
        // Volta do destino até o tile logo depois da origem: esse é o primeiro passo do caminho.
        int passo = fim;
        while (anterior[passo] != ini) passo = anterior[passo];
        *proximo = (Vector2){ (passo % colunas) * MAPA_TILE_SIZE + MAPA_TILE_SIZE / 2.0f, (passo / colunas) * MAPA_TILE_SIZE + MAPA_TILE_SIZE / 2.0f };
    }

    free(anterior);
    free(fila);
    return achou;
}

// FUNÇÃO: moverInimigo (uso interno deste arquivo)
// PARÂMETROS: in - inimigo; mapa, linhas, colunas - o mapa; vx e vy - deslocamento deste quadro em pixels.
// POR QUE: perseguir e voltar usam o mesmo movimento, com colisão em cada eixo separado (assim ele "desliza" nas paredes).
// PARA QUE SERVE: move o inimigo. RETORNA true se ele realmente saiu do lugar.
static bool moverInimigo(Inimigo *in, int **mapa, int linhas, int colunas, float vx, float vy){
    Vector2 antes = in->pos;

    float xAnterior = in->pos.x;
    in->pos.x += vx;
    if (inimigoBate(mapa, linhas, colunas, obterHitboxInimigo(in))) in->pos.x = xAnterior;

    float yAnterior = in->pos.y;
    in->pos.y += vy;
    if (inimigoBate(mapa, linhas, colunas, obterHitboxInimigo(in))) in->pos.y = yAnterior;

    return in->pos.x != antes.x || in->pos.y != antes.y;
}

// FUNÇÃO: animarInimigo
// PARÂMETROS: i - inimigo; tempoPorQuadro - segundos que cada quadro do sprite sheet fica na tela.
// POR QUE: o inimigo agora é um sprite sheet (4 quadros por linha) e precisa trocar de quadro com o tempo.
// PARA QUE SERVE: avança o quadro atual quando o tempo acumulado passa de tempoPorQuadro. Chamada por atualizarInimigos (mapa) e pela main durante o combate.
void animarInimigo(Inimigo *i, float tempoPorQuadro){
    i->tempoAnimacao += GetFrameTime();
    if (i->tempoAnimacao >= tempoPorQuadro){
        i->tempoAnimacao = 0.0f;
        i->frameAtual = (i->frameAtual + 1) % INIMIGO_COLUNAS;
    }
}

// FUNÇÃO: atualizarInimigos
// PARÂMETROS: vetor e qtd - os inimigos e quantos existem; fase - fase atual; j - jogadora (somente leitura); mapa, linhas, colunas - para colisão e visão.
// POR QUE: os inimigos precisam reagir à jogadora, e essa lógica fica num lugar só (a main não testa um por um).
// PARA QUE SERVE: para cada inimigo vivo da fase atual:
//   1) se a jogadora está no raio de visão e sem parede no meio, ele a PERSEGUE;
//   2) se a perdeu de vista, ele VOLTA ao ponto onde nasceu (spawn), andando pelo menor caminho livre, e para lá;
//   3) já no spawn, fica parado (só animando).
// Inimigos de outras fases são devolvidos ao spawn, para não ficarem parados no meio do caminho quando a jogadora voltar.
// COMPLEXIDADE: O(n * (d + linhas * colunas)), n = inimigos e d = passos de 20px da linha de visão.
void atualizarInimigos(Inimigo *vetor, int qtd, int fase, const Jogador *j, int **mapa, int linhas, int colunas){
    Rectangle hbJogador = obterHitbox(j);
    Vector2 centroJogador = { hbJogador.x + hbJogador.width / 2.0f, hbJogador.y + hbJogador.height / 2.0f };

    for (int k = 0; k < qtd; k++){
        Inimigo *in = &vetor[k];
        bool estavaPerseguindo = in->perseguindo; // guarda o estado do quadro anterior (histerese da visão)
        in->perseguindo = false;

        if (!in->ativo) continue;

        // Inimigo de outra fase: volta direto para o spawn (a jogadora não o vê).
        if (in->fase != fase){
            in->pos = in->spawn;
            in->voltando = false;
            continue;
        }

        Vector2 centro = centroDaHitboxEm(in, in->pos);
        float dx = centroJogador.x - centro.x;
        float dy = centroJogador.y - centro.y;
        float dist = sqrtf(dx * dx + dy * dy);

        // Quem já está perseguindo só desiste um pouco mais longe do que o raio de visão normal.
        float raio = in->raioVisao * (estavaPerseguindo ? INIMIGO_FATOR_PERDA : 1.0f);

        float vx = 0.0f, vy = 0.0f; // direção do movimento (para escolher a linha da animação)
        bool andou = false;

        if (dist <= raio && dist >= 1.0f && temLinhaDeVisao(mapa, linhas, colunas, centro, centroJogador)){
            // 1) PERSEGUINDO: direção normalizada (tamanho 1) vezes a velocidade.
            in->perseguindo = true;
            in->voltando = false;
            vx = dx / dist * in->velocidade;
            vy = dy / dist * in->velocidade;
            andou = moverInimigo(in, mapa, linhas, colunas, vx, vy);

        } else {
            // Perdeu a jogadora de vista: se não está no spawn, começa/continua a voltar.
            float rx = in->spawn.x - in->pos.x;
            float ry = in->spawn.y - in->pos.y;
            float distSpawn = sqrtf(rx * rx + ry * ry);

            if (distSpawn <= in->velocidade){
                // 3) CHEGOU: encaixa exatamente no spawn e para.
                in->pos = in->spawn;
                in->voltando = false;
            } else {
                // 2) VOLTANDO: segue o caminho livre até o tile do spawn e, no tile final, vai reto ao ponto exato.
                in->voltando = true;
                Vector2 alvo = centroDaHitboxEm(in, in->spawn);
                Vector2 proximo = alvo;
                PosTile tileAtual = tileDoPonto(centro);
                PosTile tileSpawn = tileDoPonto(alvo);

                bool mesmoTile = (tileAtual.lin == tileSpawn.lin && tileAtual.col == tileSpawn.col);
                if (!mesmoTile && !proximoPassoParaVoltar(mapa, linhas, colunas, tileAtual, tileSpawn, &proximo)){
                    // Sem caminho (não deveria acontecer): volta de vez, para ele nunca ficar preso.
                    in->pos = in->spawn;
                    in->voltando = false;
                } else {
                    float px = proximo.x - centro.x;
                    float py = proximo.y - centro.y;
                    float distPasso = sqrtf(px * px + py * py);

                    if (distPasso > 0.01f){
                        float passo = (distPasso < in->velocidade) ? distPasso : in->velocidade; // não passa do ponto
                        vx = px / distPasso * passo;
                        vy = py / distPasso * passo;
                        andou = moverInimigo(in, mapa, linhas, colunas, vx, vy);
                        if (!andou){ // travou numa quina: encaixa no spawn em vez de ficar preso
                            in->pos = in->spawn;
                            in->voltando = false;
                        }
                    }
                }
            }
        }

        // Escolhe a linha do sprite sheet pela direção em que ele está indo.
        if (andou){
            if (fabsf(vx) > fabsf(vy)){
                in->linhaAnimacao = 2;          // de lado
                in->espelharSprite = (vx > 0);  // o sprite de lado olha para a esquerda; indo para a direita, espelha
            } else {
                in->linhaAnimacao = (vy > 0) ? 0 : 1; // descendo = frente, subindo = costas
                in->espelharSprite = false;
            }
        }
        animarInimigo(in, andou ? INIMIGO_TEMPO_QUADRO_ANDANDO : INIMIGO_TEMPO_QUADRO_PARADO);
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
// PARA QUE SERVE: desenha o QUADRO atual do sprite sheet do inimigo (coluna = frameAtual, linha = linhaAnimacao) dentro de destino, sem deformar (mantém a proporção), centralizado na horizontal e colado na base. Se o inimigo ainda não tem sprite, desenha um quadrado colorido com o nome dele.
void desenharSpriteInimigo(const Inimigo *i, Rectangle destino){
    if (IsTextureValid(i->textura)){
        // Tamanho de um quadro dentro do sprite sheet (INIMIGO_COLUNAS x INIMIGO_LINHAS).
        float larguraQuadro = (float)i->textura.width / INIMIGO_COLUNAS;
        float alturaQuadro = (float)i->textura.height / INIMIGO_LINHAS;

        // Garante que coluna e linha nunca saiam da grade, mesmo se a imagem tiver menos quadros do que o esperado.
        int coluna = i->frameAtual % INIMIGO_COLUNAS;
        int linha = i->linhaAnimacao;
        if (linha < 0 || linha >= INIMIGO_LINHAS) linha = 0;

        // Largura negativa no recorte faz a Raylib espelhar a imagem horizontalmente.
        Rectangle fonte = { coluna * larguraQuadro, linha * alturaQuadro, i->espelharSprite ? -larguraQuadro : larguraQuadro, alturaQuadro };

        // Escala em que o QUADRO inteiro cabe em destino (a menor das duas razões), sem deformar.
        float escalaX = destino.width / larguraQuadro;
        float escalaY = destino.height / alturaQuadro;
        float escala = (escalaX < escalaY) ? escalaX : escalaY;

        float largura = larguraQuadro * escala;
        float altura = alturaQuadro * escala;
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

// FUNÇÃO: desenharBarraStamina
// PARÂMETROS: j - jogador (somente leitura).
// POR QUE: a jogadora precisa saber quanto fôlego ainda tem para correr.
// PARA QUE SERVE: desenha a barra de stamina no canto inferior esquerdo da tela (HUD, fora do BeginMode2D). Fica laranja quando exausta.
void desenharBarraStamina(const Jogador *j){
    const float largura = 200.0f, altura = 18.0f;
    Rectangle fundo = { 20.0f, GetScreenHeight() - altura - 20.0f, largura, altura };

    float proporcao = j->stamina / STAMINA_MAXIMA;
    if (proporcao < 0.0f) proporcao = 0.0f;
    if (proporcao > 1.0f) proporcao = 1.0f;

    Color cor = j->exausta ? ORANGE : SKYBLUE;

    DrawRectangleRec(fundo, Fade(BLACK, 0.6f));
    DrawRectangleRec((Rectangle){ fundo.x, fundo.y, largura * proporcao, altura }, cor);
    DrawRectangleLinesEx(fundo, 2, WHITE);
    desenharTexto("STAMINA", (int)fundo.x, (int)fundo.y - 22, 18, WHITE);
}