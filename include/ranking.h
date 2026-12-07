// ranking.h
#ifndef RANKING_H
#define RANKING_H

#include "raylib.h"

#define MAX_NOME_JOGADOR 20            // igual ao vetor "nome" da Jogador (19 letras + '\0')
#define MAX_RANKING 10                 // quantas posições o ranking guarda e mostra
#define ARQUIVO_RANKING "ranking.txt"  // arquivo de DADOS (formato "pontuacao;nome"), nunca código

#define PONTOS_BASE_ACERTO 100         // pontos por qualquer resposta certa
#define PONTOS_BONUS_TEMPO 200         // bônus máximo por responder instantaneamente

// Nó da lista encadeada do ranking (já mantida em ordem decrescente de pontuação).
typedef struct NoRanking{
    char nome[MAX_NOME_JOGADOR];
    int pontuacao;
    struct NoRanking *prox;
} NoRanking;

// Resultado da tela de digitar o nome.
typedef enum { NOME_DIGITANDO, NOME_CONFIRMADO, NOME_CANCELADO } ResultadoNome;

// Lista encadeada
NoRanking *inserirOrdenado(NoRanking *cabeca, const char *nome, int pontuacao);
NoRanking *limitarRanking(NoRanking *cabeca, int maximo);
bool salvarRanking(const NoRanking *cabeca, const char *caminho);
NoRanking *carregarRanking(const char *caminho);
void liberarRanking(NoRanking *cabeca);
void registrarPontuacao(NoRanking **ranking, const char *nome, int pontos, char *nomeDestaque, int *pontosDestaque);

// Pontuação
int calcularPontosPorTempo(float tempoRestante, float tempoLimite);

// Telas
ResultadoNome atualizarTelaNome(char *nome, int *tamanho);
void desenharTelaNome(const char *nome);
void desenharRanking(const NoRanking *cabeca, const char *nomeDestaque, int pontosDestaque);

#endif
