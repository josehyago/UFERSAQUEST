// som.c
#include "som.h"

// FUNÇÃO: carregarSom
// PARÂMETROS: s - struct de som a preencher; arquivo - caminho da música (.ogg, .mp3, .wav).
// POR QUE: o dispositivo de áudio precisa ser aberto e a música carregada uma única vez, antes do loop principal.
// PARA QUE SERVE: abre o áudio, carrega a música e já começa a tocá-la em loop. Deve ser chamada DEPOIS de InitWindow. RETORNA false se o áudio ou o arquivo falharem (o jogo continua normalmente, só sem música).
bool carregarSom(Som *s, const char *arquivo){
    *s = (Som){ 0 };

    InitAudioDevice();
    if (!IsAudioDeviceReady()) return false;
    s->audioOk = true;

    if (!FileExists(arquivo)) return false; // arquivo opcional: sem ele, fica sem música

    s->musica = LoadMusicStream(arquivo);
    if (!IsMusicValid(s->musica)) return false;

    s->musica.looping = true;
    SetMusicVolume(s->musica, VOLUME_MUSICA);
    PlayMusicStream(s->musica);
    return true;
}

// FUNÇÃO: atualizarSom
// PARÂMETROS: s - som do jogo.
// POR QUE: a Raylib toca a música em pedaços e precisa ser "alimentada" todo quadro.
// PARA QUE SERVE: deve ser chamada UMA vez por frame, no início do loop da main.
void atualizarSom(Som *s){
    if (s->audioOk && IsMusicValid(s->musica)) UpdateMusicStream(s->musica);
}

// FUNÇÃO: descarregarSom
// PARÂMETROS: s - som carregado por carregarSom.
// POR QUE: a música e o dispositivo de áudio ocupam memória e recursos do sistema.
// PARA QUE SERVE: para a música, libera tudo e fecha o áudio. Chamar uma vez, no fim da main (antes de CloseWindow).
void descarregarSom(Som *s){
    if (!s->audioOk) return;

    if (IsMusicValid(s->musica)){
        StopMusicStream(s->musica);
        UnloadMusicStream(s->musica);
    }
    CloseAudioDevice();
    s->audioOk = false;
}
