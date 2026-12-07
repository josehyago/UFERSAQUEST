// combate.h
#ifndef COMBATE_H
#define COMBATE_H

#include "raylib.h"
#include "entidades.h"

#define DANO_POR_TURNO 20    // HP perdido por quem perde a rodada (jogador ao errar, inimigo ao ser acertado)
#define TEMPO_MENSAGEM 2.0f  // segundos que o resultado da resposta fica na tela
#define ARQUIVO_PERGUNTAS "perguntas.txt" // perguntas separadas por inimigo (seções "#1", "#2"...)
#define ID_PERGUNTAS_GERAIS 0 // seção "#0": perguntas usadas por inimigos que ainda não têm seção própria
#define TEMPO_LIMITE_PERGUNTA 10.0f // segundos que o jogador tem para responder cada pergunta

// Struct Pergunta com texto, 4 opcoes, resposta correta e controle de opções ocultas
typedef struct{
    char texto[200];
    char opcoes[4][100];
    int respostaCorreta; // Índice (0 a 3)
    bool opcaoOculta[4]; // Controla quais opções sumiram após errar
} Pergunta;

// Struct Estado Combate, agrupa tudo que o combate precisa guardar entre um quadro e outro
typedef struct{
    Pergunta *banco;      // vetor de perguntas alocado dinamicamente (malloc)
    int qtdPerguntas;     // quantas perguntas existem no banco
    int perguntaAtual;    // índice da pergunta que está na tela
    float tempoMensagem;  // segundos restantes mostrando o resultado (0 = esperando resposta)
    float tempoRestante;  // cronômetro regressivo para responder a pergunta (10 segundos)
    char mensagem[100];   // texto do resultado ("RESPOSTA CORRETA!...")
    Color corMensagem;    // cor do texto do resultado
    bool mudarPergunta;   // true = ao fim da mensagem, passa para a próxima pergunta
    int idInimigo;        // número do inimigo (= fase dele) cujas perguntas estão no banco
} EstadoCombate;

// O que aconteceu no quadro atual do combate
typedef enum { COMBATE_EM_ANDAMENTO, COMBATE_VITORIA, COMBATE_DERROTA } ResultadoCombate;

// Funções de combate
Pergunta* criarBancoPerguntas(int idInimigo, int *qtdPerguntas);
void liberarBancoPerguntas(Pergunta *banco);
void inicializarCombate(EstadoCombate *c);
bool iniciarCombate(EstadoCombate *c, int idInimigo);
void liberarCombate(EstadoCombate *c);
bool resolverTurno(Jogador *j, Inimigo *i, EstadoCombate *c, int escolha);
ResultadoCombate atualizarCombate(EstadoCombate *c, Jogador *j, Inimigo *i);
void desenharCombate(const EstadoCombate *c, const Jogador *j, const Inimigo *i);

#endif