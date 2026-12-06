// Mundo.c
#include <stdio.h>
#include "mundo.h"

// FUNÇÃO: criarMundo
// PARÂMETROS: inimigos e qtdInimigos - vetor de inimigos (preenchido aqui); texInimigos - textura de cada inimigo (índice = fase - 1); itensChao e qtdItensChao - itens do chão (preenchido aqui); spawnInicial - recebe onde a jogadora começa.
// POR QUE: inimigos e itens são marcados nos próprios arquivos mapaN.txt. Criar tudo de uma vez, no começo, faz o jogo lembrar quem já foi derrotado e quais itens já foram pegos mesmo quando a jogadora volta a uma fase.
// PARA QUE SERVE: lê as marcações dos mapas de 1 a MAX_FASES e cria o inimigo (um por marcação) e as coxinhas de cada fase. RETORNA false se o mapa 1 não carregar. Mapas que não existirem são ignorados.
bool criarMundo(Inimigo *inimigos, int *qtdInimigos, const Texture2D *texInimigos, ItemNoChao *itensChao, int *qtdItensChao, PosTile *spawnInicial){
    *qtdInimigos = 0;
    *qtdItensChao = 0;
    *spawnInicial = (PosTile){ 1, 1 }; // reserva, caso o mapa 1 não tenha marcação de spawn

    for (int fase = 1; fase <= MAX_FASES; fase++){
        int linhas, colunas;
        MarcasMapa marcas;

        int **mapaTemp = carregarFase(fase, &linhas, &colunas, &marcas);
        if (mapaTemp == NULL){
            if (fase == 1) return false;
            continue; // fase que não existe: segue para a próxima
        }
        liberarMapa(mapaTemp, linhas); // só queríamos as marcações

        if (fase == 1 && marcas.temSpawn) *spawnInicial = marcas.spawn;

        for (int k = 0; k < marcas.qtdInimigos; k++){
            adicionarInimigoDaFase(inimigos, qtdInimigos, fase, marcas.inimigos[k].lin, marcas.inimigos[k].col, texInimigos[fase - 1]);
        }

        for (int k = 0; k < marcas.qtdItens; k++){
            Vector2 pos = { (float)(marcas.Itens[k].col * MAPA_TILE_SIZE), (float)(marcas.Itens[k].lin * MAPA_TILE_SIZE) };
            adicionarItemNoChao(itensChao, qtdItensChao, criarItem("Coxinha", 40, "Uma coxinha do RU fresquinha.\nRecupera 40 de vida."), pos, fase);
        }
    }
    return true;
}

// FUNÇÃO: atualizarPortasDaFase
// PARÂMETROS: mapa, linhas, colunas - mapa atual; inimigos e qtdInimigos - todos os inimigos; fase - fase do mapa atual.
// POR QUE: a regra "as portas abrem quando o inimigo da fase morre" é usada em três momentos: ao começar o jogo, ao trocar de fase e ao vencer uma batalha.
// PARA QUE SERVE: se não sobrou inimigo vivo na fase, abre as portas trancadas do mapa. Fases sem inimigo nascem com as portas abertas.
void atualizarPortasDaFase(int **mapa, int linhas, int colunas, const Inimigo *inimigos, int qtdInimigos, int fase){
    if (!faseTemInimigoVivo(inimigos, qtdInimigos, fase)) abrirPortasDaFase(mapa, linhas, colunas);
}
