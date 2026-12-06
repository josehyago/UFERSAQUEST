// mapa.h
#ifndef MAPA_H
#define MAPA_H

#include "raylib.h"
#include "tipos.h"

// Definimos de cada bloco (Tile) em pixels.
#define MAPA_TILE_SIZE 100 // Cada bloco terá 100x100 pixels na tela
#define MAX_FASES 10 // mapa1.txt até mapa10.txt: cada fase tem um inimigo e a última é o chefe
#define MAX_MARCAS 4 // máximo de inimigos e de itens marcados em um mesmo mapa

// Valores que cada célula da matriz do mapa (arquivos mapaN.txt) pode assumir.
// Os números continuam iguais aos dos arquivos .txt; o enum só dá nome a eles.
typedef enum {
    TILE_VOLTA = -1,
    TILE_GRAMA = 0,
    TILE_PAREDE = 1,
    TILE_PORTA = 2,
    TILE_PORTA_TRANCADA = 3,
    TILE_TERRA = 4,

    // MARCAÇÕES: só existem nos arquivos .txt. Ao carregar a fase elas viram TILE_GRAMA e a posição fica guardada em MarcasMapa.
    MARCA_SPAWN = 5,   // onde a jogadora aparece ao chegar na fase (não colocar em cima de uma porta)
    MARCA_INIMIGO = 6, // onde nasce o inimigo da fase (o tipo vem da tabela CATALOGO, em entidades.c)
    MARCA_ITEM = 7  // uma coxinha no chão (recupera vida)
} TipoTile;

// Posição de um tile na matriz (linha e coluna, não em pixels).
typedef struct{
    int lin;
    int col;
} PosTile;

// Tudo que o arquivo do mapa marcou: spawn da jogadora, inimigos e itens.
typedef struct{
    bool temSpawn;
    PosTile spawn;
    int qtdInimigos;
    PosTile inimigos[MAX_MARCAS];
    int qtdItens;
    PosTile Itens[MAX_MARCAS];
} MarcasMapa;

// Imagem de cada tipo de bloco. Textura inválida (id 0) = o arquivo não existe e o bloco é desenhado com uma cor provisória.
typedef struct{
    Texture2D grama;
    Texture2D terra;
    Texture2D parede;
    Texture2D porta;
    Texture2D portaTrancada;
} TexturasMapa;

// Funções do mapa
int **inicializarMapa(const char *MapaTxt, int *linhas, int *colunas);
int **carregarFase(int fase, int *linhas, int *colunas, MarcasMapa *marcas);
void liberarMapa(int **vetor_mapa, int linhas);
void carregarTexturasMapa(TexturasMapa *t);
void descarregarTexturasMapa(TexturasMapa *t);
void desenharMapa(int **vetor_mapa, int linhas, int colunas, const TexturasMapa *t);
bool checarColisaoComMapa(int **vetor_mapa, int linhas, int colunas, Rectangle playerRec);
void abrirPortasDaFase(int **vetor_mapa, int linhas, int colunas);
void colocarJogadorNoTile(Jogador *j, int lin, int col);
int **checarTransicaoDeFase(int **vetor_mapa, int *linhas, int *colunas, Jogador *j, int *faseAtual);

#endif