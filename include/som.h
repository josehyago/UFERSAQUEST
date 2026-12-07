// som.h
#ifndef SOM_H
#define SOM_H

#include "raylib.h"

#define VOLUME_MUSICA 0.5f // 0.0 (mudo) a 1.0 (máximo)

// Guarda a música de fundo do jogo.
typedef struct{
    bool audioOk;  // true se o dispositivo de áudio abriu
    Music musica;  // música de fundo (em loop)
} Som;

// Funções de som
bool carregarSom(Som *s, const char *arquivo);
void atualizarSom(Som *s);
void descarregarSom(Som *s);

#endif
