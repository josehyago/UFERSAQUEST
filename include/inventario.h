// inventario.h
#ifndef INVENTARIO_H
#define INVENTARIO_H

#include "raylib.h"
#include "mapa.h"
#include "tipos.h"

#define MAX_MOCHILA 10        // quantidade de slots da mochila do jogador
#define MAX_ITENS_CHAO 50     // quantidade máxima de itens espalhados pelo mapa
#define TAMANHO_ITEM 50.0f    // lado do quadrado do item no mapa (menor que o tile de 100px)

// Struct para itens do jogo. Todos os itens são de cura.
typedef struct{
    char nome[30];       // Nome do item que vai aparecer na tela (ex: "Coxinha")
    int poder;           // Quanto de HP o item recupera
    char descricao[120]; // Texto mostrado no inventário (pode ter \n para quebrar linha)
} Item;

// Struct para gerenciar os itens que ficam fisicamente no mapa
typedef struct{
    Item item; // Qual é o item real (traz o nome, tipo,poder e descrição)
    Vector2 pos; // Canto do "tile" do item; o quadrado de TAMANHO_ITEM é centralizado dentro dele
    int fase; // Em qual sala/fase esse item está (para não aparecer em todas)
    bool ativo; // true = está no chão. false = alguém pegou, não deve ser desenhado.
} ItemNoChao;

// Struct que agrupa as variáveis de controle do menu
typedef struct{
    int itemSelecionado; // Qual slot (0 a 9) a seta amarela está apontando
} EstadoMenuInventario;

// Funções do inventário
Item criarItem(const char *nome, int poder, const char *descricao);
Rectangle obterRetanguloItem(const ItemNoChao *it);
bool adicionarItem(Jogador *j, Item novoItem);
void removerItem(Jogador *j, int posicao);
void usarItem(Jogador *j, int posicao);
bool adicionarItemNoChao(ItemNoChao *itens, int *qtd, Item item, Vector2 pos, int fase);
void pegarItemDoChao(Jogador *jogador, ItemNoChao *itensChao, int qtdItensChao, int faseAtual);
void desenharItensNoChao(const ItemNoChao *itens, int qtd, int fase);
void atualizarMenuInventario(Jogador *jogador, EstadoMenuInventario *menu, EstadoJogo *estadoAtual);
void desenharMenuInventario(const Jogador *jogador, const EstadoMenuInventario *menu, int larguraTela, int alturaTela);


#endif