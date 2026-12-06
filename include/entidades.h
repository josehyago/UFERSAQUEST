// entidades.h
#ifndef ENTIDADES_H
#define ENTIDADES_H

#include "raylib.h"
#include "inventario.h"
#include "tipos.h"

#define HP_MAXIMO 100 // vida máxima (e inicial) do jogador

// Cria as características do jogador
struct Jogador{
    char nome[20];
    int hp; // pontos de vida
    int score; // pontuação atual do jogador
    Vector2 pos; // posição (x,y) do canto superior esquerdo do SPRITE
    float tamanho; // lado do quadrado do sprite desenhado na tela (80px)
    float hitbox; // lado do quadrado de colisão (56px, menor que o sprite)
    float velocidade; // quantidade de pixels que o jogador se move por frame
    Item inventario[MAX_MOCHILA]; // Mochila com MAX_MOCHILA espaços máximos.
    int qtdItens; // Contador essencial para saber quantos espaços estão ocupados.

    // Variáveis para a animação da spritesheet
    Texture2D textura; 
    int frameAtual;       // Quadro atual (0 a 3)
    float tempoAnimacao;  // Controla a velocidade da animação
    int linhaAnimacao;    // 0 = Frente, 1 = Costas, 2 = Lados
    bool espelharSprite; // Controla o espelhamento horizontal
};

#define MAX_INIMIGOS 10 // 9 inimigos + 1 boss  

// Cria as características do inimigo
typedef struct{
    char nome[20];
    int hp;
    bool boss; // true = chefe final (derrotá-lo termina o jogo)
    Vector2 pos;
    Vector2 spawn; // onde o inimigo nasceu (para voltar depois de perseguir, salvar o jogo, etc.)
    float tamanho;
    float hitbox; // lado do quadrado de colisão (menor que o sprite e menor que um tile)
    int fase; // em qual fase ele está (só aparece e só luta nessa fase)
    bool ativo; // flag booleana: true se o inimigo estiver vivo, false se for derrotado
    Texture2D textura; // adicionado recentemente
} Inimigo;

// Funções de entidades
void inicializarJogador(Jogador *j, Vector2 posInicial);
Texture2D carregarTexturaInimigo(int fase);
bool adicionarInimigoDaFase(Inimigo *vetor, int *qtd, int fase, int lin, int col, Texture2D textura);
bool faseTemInimigoVivo(const Inimigo *vetor, int qtd, int fase);
void moverJogador(Jogador *j, int **mapa, int linhas, int colunas);
Rectangle obterHitbox(const Jogador *j);
Rectangle obterHitboxInimigo(const Inimigo *i);
int inimigoTocado(const Jogador *j, const Inimigo *i, int qtd, int fase);
void desenharJogador(const Jogador *j);
void desenharSpriteInimigo(const Inimigo *i, Rectangle destino);
void desenharInimigos(const Inimigo *i, int qtd, int fase);

#endif