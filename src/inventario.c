// Inventario.c
#include <stdio.h>
#include <stdbool.h>
#include "inventario.h"
#include "entidades.h"
#include "ui.h"

#define COR_ITEM GREEN // todo item é de cura: quadrado verde (até existir sprite)

// FUNÇÃO: criarItem
// PARÂMETROS: nome - nome exibido; poder - HP que recupera; descricao - texto do inventário.
// POR QUE: monta o Item copiando os textos com limite de tamanho, sem repetir snprintf em cada lugar que cria um item.
// PARA QUE SERVE: RETORNA um Item pronto.
Item criarItem(const char *nome, int poder, const char *descricao){
    Item item = { 0 };
    snprintf(item.nome, sizeof(item.nome), "%s", nome);
    item.poder = poder;
    snprintf(item.descricao, sizeof(item.descricao), "%s", descricao);
    return item;
}

// FUNÇÃO: obterRetanguloItem
// PARÂMETROS: it - item no chão (somente leitura).
// POR QUE: o desenho e a coleta precisam usar exatamente a mesma área.
// PARA QUE SERVE: RETORNA o quadrado do item, centralizado no tile onde ele foi colocado.
Rectangle obterRetanguloItem(const ItemNoChao *it){
    float margem = (MAPA_TILE_SIZE - TAMANHO_ITEM) / 2.0f;
    return (Rectangle){ it->pos.x + margem, it->pos.y + margem, TAMANHO_ITEM, TAMANHO_ITEM };
}

// FUNÇÃO: adicionarItem
// PARÂMETROS: j - jogador; novoItem - item a guardar na mochila.
// POR QUE: a mochila tem tamanho fixo (MAX_MOCHILA).
// PARA QUE SERVE: guarda o item na primeira posição livre. RETORNA false se a mochila estiver cheia.
bool adicionarItem(Jogador *j, Item novoItem){
    if (j->qtdItens >= MAX_MOCHILA) return false;

    j->inventario[j->qtdItens] = novoItem;
    j->qtdItens++;
    return true;
}

// FUNÇÃO: removerItem
// PARÂMETROS: j - jogador; posicao - índice do item na mochila.
// POR QUE: ao tirar um item do meio do vetor sobraria um buraco.
// PARA QUE SERVE: apaga o item e puxa os seguintes uma posição para trás. Posição inválida é ignorada.
void removerItem(Jogador *j, int posicao){
    if (posicao < 0 || posicao >= j->qtdItens) return;

    for (int i = posicao; i < j->qtdItens - 1; i++){
        j->inventario[i] = j->inventario[i + 1];
    }
    j->qtdItens--;
}

// FUNÇÃO: usarItem
// PARÂMETROS: j - jogador; posicao - índice do item na mochila.
// POR QUE: todo item é de cura, então usar = recuperar vida e gastar o item.
// PARA QUE SERVE: soma o poder do item ao HP (limitado a HP_MAXIMO) e remove o item. Com a vida cheia nada acontece, para não desperdiçar o item.
void usarItem(Jogador *j, int posicao){
    if (posicao < 0 || posicao >= j->qtdItens) return;
    if (j->hp >= HP_MAXIMO) return;

    j->hp += j->inventario[posicao].poder;
    if (j->hp > HP_MAXIMO) j->hp = HP_MAXIMO;
    removerItem(j, posicao);
}

// FUNÇÃO: adicionarItemNoChao
// PARÂMETROS: itens - vetor de itens no chão; qtd - ponteiro para a quantidade em uso (é alterada); item - o que colocar; pos - canto do tile (pixels); fase - fase onde ele fica.
// POR QUE: o vetor tem tamanho fixo (MAX_ITENS_CHAO); passar do limite escreveria fora dele.
// PARA QUE SERVE: coloca o item no chão, na próxima posição livre. RETORNA false se o vetor estiver cheio.
bool adicionarItemNoChao(ItemNoChao *itens, int *qtd, Item item, Vector2 pos, int fase){
    if (*qtd >= MAX_ITENS_CHAO) return false;

    itens[*qtd] = (ItemNoChao){ item, pos, fase, true };
    (*qtd)++;
    return true;
}

// FUNÇÃO: pegarItemDoChao
// PARÂMETROS: jogador; itensChao e qtdItensChao - itens do jogo; faseAtual - fase onde a jogadora está.
// POR QUE: a coleta é feita ao apertar ENTER em cima do item.
// PARA QUE SERVE: se a hitbox da jogadora encosta num item ativo da fase, tenta guardá-lo na mochila. Se couber, o item some do chão. Pega no máximo um item por vez.
void pegarItemDoChao(Jogador *jogador, ItemNoChao *itensChao, int qtdItensChao, int faseAtual){
    Rectangle hitbox = obterHitbox(jogador);

    for (int i = 0; i < qtdItensChao; i++){
        if (!itensChao[i].ativo || itensChao[i].fase != faseAtual) continue;

        if (CheckCollisionRecs(hitbox, obterRetanguloItem(&itensChao[i]))){
            if (adicionarItem(jogador, itensChao[i].item)) itensChao[i].ativo = false;
            return; // um item por apertada de ENTER (se a mochila estava cheia, ele continua no chão)
        }
    }
}

// FUNÇÃO: desenharItensNoChao
// PARÂMETROS: itens e qtd - itens do jogo; fase - fase que está na tela.
// POR QUE: tira da main o laço de desenho dos itens.
// PARA QUE SERVE: desenha os itens ativos da fase. Deve ser chamada entre BeginMode2D e EndMode2D (usa coordenadas do mapa).
void desenharItensNoChao(const ItemNoChao *itens, int qtd, int fase){
    for (int i = 0; i < qtd; i++){
        if (itens[i].ativo && itens[i].fase == fase) DrawRectangleRec(obterRetanguloItem(&itens[i]), COR_ITEM);
    }
}

// FUNÇÃO: ajustarSelecao (uso interno deste arquivo)
// PARÂMETROS: jogador; menu.
// POR QUE: ao usar um item a mochila encolhe, e a seleção pode ficar apontando para um slot vazio.
// PARA QUE SERVE: mantém itemSelecionado entre 0 e qtdItens - 1 (ou 0 se a mochila estiver vazia).
static void ajustarSelecao(const Jogador *jogador, EstadoMenuInventario *menu){
    if (menu->itemSelecionado >= jogador->qtdItens) menu->itemSelecionado = jogador->qtdItens - 1;
    if (menu->itemSelecionado < 0) menu->itemSelecionado = 0;
}

// FUNÇÃO: atualizarMenuInventario
// PARÂMETROS: jogador; menu - controle do menu; estadoAtual - ponteiro para o estado do jogo (alterado ao fechar).
// POR QUE: o menu é controlado só pelo teclado: setas escolhem, ENTER usa, TAB ou ESC fecham.
// PARA QUE SERVE: lê o teclado e atualiza a seleção, usa o item escolhido ou volta para a exploração.
void atualizarMenuInventario(Jogador *jogador, EstadoMenuInventario *menu, EstadoJogo *estadoAtual){
    if (IsKeyPressed(KEY_TAB) || IsKeyPressed(KEY_ESCAPE)){
        *estadoAtual = ESTADO_EXPLORACAO;
        return;
    }

    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) menu->itemSelecionado--;
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) menu->itemSelecionado++;
    ajustarSelecao(jogador, menu);

    if (IsKeyPressed(KEY_ENTER) && jogador->qtdItens > 0){
        usarItem(jogador, menu->itemSelecionado);
        ajustarSelecao(jogador, menu); // a mochila encolheu: a seleção pode ter passado do fim
    }
}

// FUNÇÃO: desenharMenuInventario
// PARÂMETROS: jogador e menu (somente leitura); larguraTela e alturaTela - tamanho da janela.
// POR QUE: separa o desenho do menu da lógica de teclado.
// PARA QUE SERVE: desenha o painel com nome, HP e score, os slots da mochila e a descrição do item selecionado.
void desenharMenuInventario(const Jogador *jogador, const EstadoMenuInventario *menu, int larguraTela, int alturaTela){
    // Painel escuro semitransparente cobrindo a tela de exploração
    DrawRectangle(40, 40, larguraTela - 80, alturaTela - 80, Fade(BLACK, 0.9f));
    desenharTexto("MENU DO JOGADOR", 60, 60, 30, WHITE);

    // Informações da jogadora
    DrawRectangle(60, 120, 100, 100, DARKBLUE);
    desenharTexto(jogador->nome, 180, 120, 25, WHITE);
    desenharTexto(TextFormat("HP: %d / %d", jogador->hp, HP_MAXIMO), 180, 155, 20, GREEN);
    desenharTexto(TextFormat("Score: %d", jogador->score), 180, 190, 20, GOLD);

    // Slots da mochila
    for (int i = 0; i < MAX_MOCHILA; i++){
        Rectangle slot = { 60.0f + (i * 65), 350.0f, 60.0f, 60.0f };
        DrawRectangleRec(slot, GRAY);

        if (i < jogador->qtdItens){
            DrawRectangle((int)slot.x + 15, (int)slot.y + 15, 30, 30, COR_ITEM);
            desenharTexto(jogador->inventario[i].nome, (int)slot.x, (int)slot.y + 65, 10, WHITE);
        }

        // Borda amarela no slot selecionado
        if (i == menu->itemSelecionado && jogador->qtdItens > 0) DrawRectangleLinesEx(slot, 3, YELLOW);
    }

    // Descrição do item selecionado (substitui o antigo "Examinar")
    if (jogador->qtdItens > 0){
        const Item *it = &jogador->inventario[menu->itemSelecionado];
        DrawRectangle(60, 470, larguraTela - 120, 120, DARKGRAY);
        desenharTexto(it->nome, 80, 480, 24, YELLOW);
        desenharTexto(it->descricao, 80, 515, 18, WHITE);
    } else {
        desenharTexto("A mochila está vazia.", 60, 470, 20, LIGHTGRAY);
    }

    desenharTexto("Setas: escolher     ENTER: usar     TAB ou ESC: fechar", 60, alturaTela - 90, 16, LIGHTGRAY);
}