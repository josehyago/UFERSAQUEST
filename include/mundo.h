// mundo.h
#ifndef MUNDO_H
#define MUNDO_H

#include "raylib.h"
#include "mapa.h"
#include "entidades.h"
#include "inventario.h"

// Funções do mundo (junta mapas, inimigos e itens)
bool criarMundo(Inimigo *inimigos, int *qtdInimigos, const Texture2D *texInimigos, ItemNoChao *itensChao, int *qtdItensChao, PosTile *spawnInicial);
void atualizarPortasDaFase(int **mapa, int linhas, int colunas, const Inimigo *inimigos, int qtdInimigos, int fase);

#endif