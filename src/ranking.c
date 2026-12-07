// ranking.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ranking.h"
#include "ui.h"

// FUNÇÃO: criarNoRanking (uso interno deste arquivo)
// PARÂMETROS: nome - nome do jogador; pontuacao - pontos feitos.
// POR QUE: cada posição do ranking é um nó da lista encadeada, alocado com malloc.
// PARA QUE SERVE: RETORNA o nó novo (com prox = NULL) ou NULL se faltar memória.
static NoRanking *criarNoRanking(const char *nome, int pontuacao){
    NoRanking *novo = (NoRanking *) malloc(sizeof(NoRanking));
    if (novo == NULL) return NULL;

    snprintf(novo->nome, sizeof(novo->nome), "%s", nome); // copia respeitando o tamanho do vetor
    novo->pontuacao = pontuacao;
    novo->prox = NULL;
    return novo;
}

// FUNÇÃO: inserirOrdenado
// PARÂMETROS: cabeca - início da lista (pode ser NULL); nome e pontuacao - o registro novo.
// POR QUE: se a lista já nasce ordenada, mostrar o ranking é só percorrê-la.
// PARA QUE SERVE: insere mantendo a ordem decrescente de pontuação (em empate, quem fez primeiro fica na frente). RETORNA a nova cabeça da lista.
// COMPLEXIDADE: O(n).
NoRanking *inserirOrdenado(NoRanking *cabeca, const char *nome, int pontuacao){
    NoRanking *novo = criarNoRanking(nome, pontuacao);
    if (novo == NULL) return cabeca;

    // Lista vazia ou pontuação maior que a do primeiro: o novo vira a cabeça.
    if (cabeca == NULL || pontuacao > cabeca->pontuacao){
        novo->prox = cabeca;
        return novo;
    }

    // Anda até o último nó que tem pontuação maior ou igual à do novo.
    NoRanking *atual = cabeca;
    while (atual->prox != NULL && atual->prox->pontuacao >= pontuacao) atual = atual->prox;

    novo->prox = atual->prox;
    atual->prox = novo;
    return cabeca;
}

// FUNÇÃO: limitarRanking
// PARÂMETROS: cabeca - início da lista; maximo - quantos nós podem ficar.
// POR QUE: sem limite o arquivo cresceria para sempre; só o top MAX_RANKING interessa.
// PARA QUE SERVE: mantém os "maximo" primeiros nós e libera o resto. RETORNA a cabeça (a mesma).
NoRanking *limitarRanking(NoRanking *cabeca, int maximo){
    NoRanking *atual = cabeca;
    for (int k = 1; atual != NULL && k < maximo; k++) atual = atual->prox;

    if (atual != NULL){
        liberarRanking(atual->prox); // tudo depois do último nó permitido
        atual->prox = NULL;
    }
    return cabeca;
}

// FUNÇÃO: salvarRanking
// PARÂMETROS: cabeca - início da lista; caminho - arquivo de destino.
// POR QUE: o ranking precisa sobreviver ao fechamento do jogo.
// PARA QUE SERVE: grava uma linha "pontuacao;nome" por nó. RETORNA false se não conseguiu abrir o arquivo.
bool salvarRanking(const NoRanking *cabeca, const char *caminho){
    FILE *arquivo = fopen(caminho, "w");
    if (arquivo == NULL) return false;

    for (const NoRanking *atual = cabeca; atual != NULL; atual = atual->prox){
        fprintf(arquivo, "%d;%s\n", atual->pontuacao, atual->nome);
    }
    fclose(arquivo);
    return true;
}

// FUNÇÃO: carregarRanking
// PARÂMETROS: caminho - arquivo com linhas "pontuacao;nome".
// POR QUE: reconstrói a lista no começo do jogo. Lê linha a linha: uma linha estragada é ignorada e o resto continua sendo lido (o fscanf antigo parava na primeira).
// PARA QUE SERVE: RETORNA a lista (ordenada, limitada a MAX_RANKING) ou NULL se o arquivo não existe ou está vazio.
NoRanking *carregarRanking(const char *caminho){
    FILE *arquivo = fopen(caminho, "r");
    if (arquivo == NULL) return NULL;

    NoRanking *cabeca = NULL;
    char linha[128];

    while (fgets(linha, sizeof(linha), arquivo) != NULL){
        char *separador = strchr(linha, ';');
        if (separador == NULL) continue; // linha sem ';' não é um registro

        *separador = '\0';
        char *fimNumero = NULL;
        long pontos = strtol(linha, &fimNumero, 10);
        if (fimNumero == linha) continue; // antes do ';' não há número: linha inválida

        // Nome = o que vem depois do ';', sem quebra de linha nem espaços nas pontas.
        char *nome = separador + 1;
        size_t n = strlen(nome);
        while (n > 0 && (nome[n-1] == '\n' || nome[n-1] == '\r' || nome[n-1] == ' ')) nome[--n] = '\0';
        while (*nome == ' ') nome++;
        if (nome[0] == '\0') continue;

        cabeca = inserirOrdenado(cabeca, nome, (int)pontos);
    }
    fclose(arquivo);
    return limitarRanking(cabeca, MAX_RANKING);
}

// FUNÇÃO: liberarRanking
// PARÂMETROS: cabeca - início da lista.
// POR QUE: cada nó veio de um malloc.
// PARA QUE SERVE: libera a lista inteira.
void liberarRanking(NoRanking *cabeca){
    while (cabeca != NULL){
        NoRanking *prox = cabeca->prox;
        free(cabeca);
        cabeca = prox;
    }
}

// Registra a pontuação da partida e prepara o destaque para a tela do ranking.
void registrarPontuacao(NoRanking **ranking, const char *nome, int pontos, char *nomeDestaque, int *pontosDestaque){
    snprintf(nomeDestaque, MAX_NOME_JOGADOR, "%s", nome);
    *pontosDestaque = pontos;
    if (pontos <= 0) return;

    *ranking = inserirOrdenado(*ranking, nome, pontos);
    *ranking = limitarRanking(*ranking, MAX_RANKING);
    if (!salvarRanking(*ranking, ARQUIVO_RANKING)) printf("Nao foi possivel salvar %s.\n", ARQUIVO_RANKING);
}

// FUNÇÃO: calcularPontosPorTempo
// PARÂMETROS: tempoRestante - segundos que sobravam no cronômetro ao responder; tempoLimite - tempo total da pergunta.
// POR QUE: quem responde mais rápido deve ganhar mais pontos.
// PARA QUE SERVE: RETORNA PONTOS_BASE_ACERTO (100) + até PONTOS_BONUS_TEMPO (200) proporcional ao tempo que sobrou. Ex.: responder na hora = 300 pontos.
int calcularPontosPorTempo(float tempoRestante, float tempoLimite){
    if (tempoLimite <= 0.0f) return PONTOS_BASE_ACERTO;
    if (tempoRestante < 0.0f) tempoRestante = 0.0f;
    if (tempoRestante > tempoLimite) tempoRestante = tempoLimite;

    int bonus = (int)((tempoRestante / tempoLimite) * PONTOS_BONUS_TEMPO);
    return PONTOS_BASE_ACERTO + bonus;
}

// FUNÇÃO: atualizarTelaNome
// PARÂMETROS: nome - buffer com o nome digitado (MAX_NOME_JOGADOR); tamanho - quantas letras já tem.
// POR QUE: o nome vai para o ranking e para o jogo. Esta função só LÊ o teclado; o desenho fica em desenharTelaNome (o código antigo chamava BeginDrawing aqui dentro, o que brigava com o desenho da main).
// PARA QUE SERVE: adiciona as letras digitadas, apaga com BACKSPACE, confirma com ENTER (nome vazio vira "Calouro") e cancela com ESC. RETORNA o que aconteceu neste quadro.
ResultadoNome atualizarTelaNome(char *nome, int *tamanho){
    int tecla = GetCharPressed();
    while (tecla > 0){
        // Só caracteres imprimíveis ASCII (32 a 126), e enquanto couber no vetor.
        if (tecla >= 32 && tecla <= 126 && *tamanho < MAX_NOME_JOGADOR - 1){
            nome[*tamanho] = (char)tecla;
            (*tamanho)++;
            nome[*tamanho] = '\0';
        }
        tecla = GetCharPressed();
    }

    if (IsKeyPressed(KEY_BACKSPACE) && *tamanho > 0){
        (*tamanho)--;
        nome[*tamanho] = '\0';
    }

    if (IsKeyPressed(KEY_ESCAPE)) return NOME_CANCELADO;

    if (IsKeyPressed(KEY_ENTER)){
        // Tira espaços do fim; se não sobrar nada, usa o nome padrão.
        while (*tamanho > 0 && nome[*tamanho - 1] == ' ') nome[--(*tamanho)] = '\0';
        if (*tamanho == 0){
            snprintf(nome, MAX_NOME_JOGADOR, "%s", "Calouro");
            *tamanho = (int)strlen(nome);
        }
        return NOME_CONFIRMADO;
    }
    return NOME_DIGITANDO;
}

// FUNÇÃO: desenharTelaNome
// PARÂMETROS: nome - texto digitado até agora.
// POR QUE: separa o desenho da leitura do teclado.
// PARA QUE SERVE: desenha a caixa de texto com cursor piscando e as instruções.
void desenharTelaNome(const char *nome){
    int L = GetScreenWidth(), A = GetScreenHeight();
    DrawRectangle(0, 0, L, A, DARKBLUE);

    desenharTextoCentralizado("DIGITE SEU NOME", A / 4, 40, GOLD);

    Rectangle caixa = { L / 2.0f - 250, A / 2.0f - 30, 500, 60 };
    DrawRectangleRec(caixa, LIGHTGRAY);
    DrawRectangleLinesEx(caixa, 3, WHITE);

    // Cursor "_" que pisca (metade de cada segundo visível).
    bool cursor = ((int)(GetTime() * 2.0) % 2) == 0;
    desenharTexto(TextFormat("%s%s", nome, cursor ? "_" : ""), (int)caixa.x + 15, (int)caixa.y + 14, 30, BLACK);

    desenharTextoCentralizado("ENTER para começar - BACKSPACE apaga - ESC volta", A - 60, 18, LIGHTGRAY);
}

// FUNÇÃO: desenharRanking
// PARÂMETROS: cabeca - lista do ranking; nomeDestaque e pontosDestaque - registro a destacar em dourado (use NULL e -1 para não destacar).
// POR QUE: a jogadora quer ver em que posição ficou.
// PARA QUE SERVE: desenha o top MAX_RANKING (posição, nome e pontos).
void desenharRanking(const NoRanking *cabeca, const char *nomeDestaque, int pontosDestaque){
    int L = GetScreenWidth(), A = GetScreenHeight();
    DrawRectangle(0, 0, L, A, DARKBLUE);
    desenharTextoCentralizado("RANKING", 40, 50, GOLD);

    if (cabeca == NULL){
        desenharTextoCentralizado("Ninguém no ranking ainda. Seja a primeira!", A / 2 - 15, 24, WHITE);
    }

    bool destacado = false; // só o primeiro registro igual ao da partida é destacado
    int pos = 1, y = 140;
    for (const NoRanking *no = cabeca; no != NULL && pos <= MAX_RANKING; no = no->prox, pos++, y += 48){
        bool ehDestaque = !destacado && nomeDestaque != NULL && no->pontuacao == pontosDestaque && strcmp(no->nome, nomeDestaque) == 0;
        if (ehDestaque) destacado = true;
        Color cor = ehDestaque ? YELLOW : WHITE;

        const char *pontos = TextFormat("%d", no->pontuacao);
        desenharTexto(TextFormat("%d.", pos), L / 2 - 300, y, 30, cor);
        desenharTexto(no->nome, L / 2 - 240, y, 30, cor);
        desenharTexto(pontos, L / 2 + 300 - medirTexto(pontos, 30), y, 30, cor);
    }

    desenharTextoCentralizado("ENTER ou ESC para voltar ao menu", A - 40, 18, LIGHTGRAY);
}
