// main.c
#include <stdio.h>
#include "mapa.h"
#include "camera.h"
#include "entidades.h"
#include "inventario.h"
#include "combate.h"
#include "ui.h"
#include "menu.h"
#include "mundo.h"
#include "som.h"

int main(){
    
    Som som; 
    carregarSom(&som, "../assets/sounds/Musicadefundo.mp3");

    const int larguraTela = 1280;
    const int alturaTela = 720;
    
    InitWindow(larguraTela, alturaTela, "UFERSAQUEST");
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);

    // Cria a matriz e chama a função para preencher ela com paredes e chão
    int linhas = 0, colunas = 0;
    int faseAtual = 1;
    int **mapa = NULL;

   

    // Inicializa a câmera usando o tamanho da janela
    Camera2D camera = criarCamera(larguraTela, alturaTela);

    Jogador jogador = {0};
    // Carrega a textura do jogador
    jogador.textura = LoadTexture("../assets/images/caloura.png");

    // Cada inimigo tem a sua própria textura (índice = fase - 1). Sprite que ainda não existe fica inválido
    // (id 0) e o inimigo é desenhado como um quadrado provisório com o nome dele.
    Texture2D texInimigos[MAX_FASES];
    for (int fase = 1; fase <= MAX_FASES; fase++) texInimigos[fase - 1] = carregarTexturaInimigo(fase);

    Inimigo inimigos[MAX_INIMIGOS] = {0};
    int qtdInimigos = 0;
    int inimigoEmCombate = -1;

    // Prepara o menu do inventário e carrega o texto do manual a partir do arquivo.
    EstadoMenuInventario menuInventario = { 0 };
    
    // Vetor com os itens que estão no chão (começa zerado, sem lixo de memória).
    ItemNoChao itensChao[MAX_ITENS_CHAO] = {0};
    int qtdItensChao = 0;
    
    // Carrega a fonte com acentos.
    carregarFonteUI("../assets/fonts/open-sans.bold.ttf");
    
    // Carrega a imagem de cada tipo de bloco do cenário (o que não existir vira cor provisória).
    TexturasMapa texturasMapa;
    carregarTexturasMapa(&texturasMapa);
    
    // Prepara o combate (banco de perguntas, temporizador, mensagem). Falhar aqui encerra o jogo.
    // Todos os caminhos de saída seguem até a limpeza no fim da main, que descarrega tudo uma única vez.
    EstadoCombate combate;
    int codigoSaida = 0;
    bool sair = false;
    if (!inicializarCombate(&combate)){
        printf("Nao foi possivel carregar as perguntas.\n");
        codigoSaida = 1;
        sair = true;
    }

    // Controle dos menus
    EstadoJogo estadoAtual = ESTADO_MENU; // O jogo agora COMEÇA no menu inicial
    int opcaoMenu = 0;
    int opcaoPausa = 0;

    while (!sair && !WindowShouldClose()){

        atualizarSom(&som);  
        
        switch (estadoAtual){

            case ESTADO_MENU: {
                // Menu inicial: Novo Jogo / Sair do Jogo
                AcaoMenu acao = atualizarMenuInicial(&opcaoMenu);
                if (acao == ACAO_NOVO_JOGO){
                    // Mapa: libera o antigo (se existir) e carrega o da fase 1
                    if (mapa != NULL) liberarMapa(mapa, linhas);
                    inimigoEmCombate = -1;
                    faseAtual = 1;

                    PosTile spawnInicial;
                    if (!criarMundo(inimigos, &qtdInimigos, texInimigos, itensChao, &qtdItensChao, &spawnInicial)){
                        printf("Nao foi possivel carregar o mapa inicial.\n");
                        codigoSaida = 1;
                        sair = true;
                        break;
                    }

                    MarcasMapa marcasFase1;
                    mapa = carregarFase(1, &linhas, &colunas, &marcasFase1);
                    if (mapa == NULL){
                        printf("Nao foi possivel carregar o mapa inicial.\n");
                        codigoSaida = 1;
                        sair = true;
                        break;
                    }

                    atualizarPortasDaFase(mapa, linhas, colunas, inimigos, qtdInimigos, faseAtual);

                    // Inicializar Entidades (a jogadora nasce no tile marcado como spawn do mapa 1)
                    inicializarJogador(&jogador, (Vector2){ 0, 0 });
                    colocarJogadorNoTile(&jogador, spawnInicial.lin, spawnInicial.col);
                    
                    liberarCombate(&combate); // Limpa o banco de perguntas do combate anterior (se houver)
                    if (!inicializarCombate(&combate)){
                        printf("Nao foi possivel carregar as perguntas.\n");
                        codigoSaida = 1;
                        sair = true;
                        break;
                    }
 
                    // Menu do inventário
                    menuInventario.itemSelecionado = 0;
 
                    atualizarCamera(&camera, jogador.pos, jogador.tamanho, larguraTela, alturaTela, linhas, colunas);

                    estadoAtual = ESTADO_EXPLORACAO;
                } else if (acao == ACAO_SAIR){
                    sair = true;
                }
                break;
            }

            case ESTADO_EXPLORACAO: {
                // Anda pelo mapa (teclado + colisão + animação).
                moverJogador(&jogador, mapa, linhas, colunas);

                // TAB abre o inventário.
                if (IsKeyPressed(KEY_TAB)) estadoAtual = ESTADO_INVENTARIO;

                
                if (IsKeyPressed(KEY_ENTER)) pegarItemDoChao(&jogador, itensChao, qtdItensChao, faseAtual);

                // Se o jogador pisou numa porta, troca de fase e recebe o novo mapa.
                // O mapa novo chega com as portas trancadas: se o inimigo daquela fase já morreu, elas são abertas.
                int faseAnterior = faseAtual;
                mapa = checarTransicaoDeFase(mapa, &linhas, &colunas, &jogador, &faseAtual);
                if (faseAtual != faseAnterior){
                    atualizarPortasDaFase(mapa, linhas, colunas, inimigos, qtdInimigos, faseAtual);
                }

                // A câmera segue o jogador, sem sair das bordas do mapa.
                atualizarCamera(&camera, jogador.pos, jogador.tamanho, larguraTela, alturaTela, linhas, colunas);

                // Se o jogador tocou em algum inimigo vivo da fase atual, começa o combate contra ele.
                int tocado = inimigoTocado(&jogador, inimigos, qtdInimigos, faseAtual);
                if (tocado != -1){
                    inimigoEmCombate = tocado;
                    iniciarCombate(&combate); // batalha nova: cronômetro cheio, sem mensagem e sem alternativas escondidas
                    estadoAtual = ESTADO_COMBATE;
                }

                // ESC no mapa abre a pausa
                if (IsKeyPressed(KEY_ESCAPE)){
                    estadoAtual = ESTADO_PAUSA;
                    opcaoPausa = 0; // Sempre abre com "Retomar" selecionado
                }
                break;
            }
            case ESTADO_PAUSA: {
                // Menu de pausa: Retomar / Voltar ao Menu Inicial
                AcaoMenu acaoPausa = atualizarMenuPausa(&opcaoPausa);
                if (acaoPausa == ACAO_RETOMAR){
                    estadoAtual = ESTADO_EXPLORACAO;
                } else if (acaoPausa == ACAO_VOLTAR_MENU){
                    estadoAtual = ESTADO_MENU;
                    opcaoMenu = 0; // Sempre abre com "Novo Jogo" selecionado
                }
                break;
            }

            case ESTADO_INVENTARIO: {
                // Navegação do menu (setas, ENTER, ESC, TAB).
                atualizarMenuInventario(&jogador, &menuInventario, &estadoAtual);
                break;
            }

            case ESTADO_COMBATE: {
                // Roda um quadro do combate (contra o inimigo que a jogadora tocou) e reage ao resultado.
                Inimigo *inimigo = &inimigos[inimigoEmCombate];
                ResultadoCombate resultado = atualizarCombate(&combate, &jogador, inimigo);

                if (resultado == COMBATE_DERROTA){
                    estadoAtual = ESTADO_GAMEOVER;
                } else if (resultado == COMBATE_VITORIA){
                    // Inimigo derrotado: some do mapa, o jogo volta a explorar e a chave cai onde ele estava.
                    inimigo->ativo = false;
                    inimigoEmCombate = -1;

                    if (inimigo->boss){
                        estadoAtual = ESTADO_VITORIA;
                    } else {
                        atualizarPortasDaFase(mapa, linhas, colunas, inimigos, qtdInimigos, faseAtual);
                        estadoAtual = ESTADO_EXPLORACAO;
                    }
                }
                break;
            }

            case ESTADO_GAMEOVER: {
                 // ESC no game over volta ao menu inicial
                if (IsKeyPressed(KEY_ESCAPE)){
                    estadoAtual = ESTADO_MENU;
                    opcaoMenu = 0;
                }
                break;
            }
        }

        BeginDrawing();
        ClearBackground(RAYWHITE);

        switch (estadoAtual){

            case ESTADO_MENU: {
                desenharMenuInicial(opcaoMenu, larguraTela, alturaTela);
                break;
            }

            case ESTADO_EXPLORACAO:
            case ESTADO_PAUSA: {
                 moverJogador(&jogador, mapa, linhas, colunas);

                // NOVO: inimigos da fase atual perseguem a jogadora se a enxergarem
                atualizarInimigos(inimigos, qtdInimigos, faseAtual, &jogador, mapa, linhas, colunas);
                // Desenha o mapa, o jogador, os itens no chão e o inimigo (se estiver vivo e na fase 1). Tudo é movido pela câmera.
                // A câmera é atualizada antes de desenhar, então o jogador sempre fica no centro da tela (exceto nas bordas do mapa).
                // Tudo entre BeginMode2D e EndMode2D usa coordenadas do mapa e é movido pela câmera.
                BeginMode2D(camera);
                    desenharMapa(mapa, linhas, colunas, &texturasMapa);
                    desenharItensNoChao(itensChao, qtdItensChao, faseAtual);
                    desenharJogador(&jogador);
                    desenharInimigos(inimigos, qtdInimigos, faseAtual);
                EndMode2D();
                    desenharBarraStamina(&jogador);   // NOVO: HUD fixo na tela
                if (estadoAtual == ESTADO_PAUSA) desenharMenuPausa(opcaoPausa, larguraTela, alturaTela);
                break;
            }

            case ESTADO_COMBATE: {
                desenharCombate(&combate, &jogador, &inimigos[inimigoEmCombate]);
                break;
            }

            case ESTADO_GAMEOVER: {
                desenharTextoCentralizado("GAME OVER!", 250, 40, RED);
                desenharTextoCentralizado("Você foi reprovado...", 300, 20, DARKGRAY);
                desenharTextoCentralizado("Pressione ESC para voltar ao menu.", 350, 20, DARKGRAY);
                break;
            }

            case ESTADO_VITORIA: {
                desenharTextoCentralizado("VOCÊ VENCEU!", 250, 40, DARKGREEN);
                desenharTextoCentralizado("Você derrotou o Kernel Panic e escapou da dimensão sombria.", 300, 20, DARKGRAY);
                desenharTextoCentralizado("Pressione ESC para voltar ao menu.", 350, 20, DARKGRAY);
                break;
            }

            case ESTADO_INVENTARIO:
                desenharMenuInventario(&jogador, &menuInventario, larguraTela, alturaTela);
                break;
        }

        EndDrawing();
    }

    if (mapa != NULL) liberarMapa(mapa, linhas);
    liberarCombate(&combate);
    UnloadTexture(jogador.textura);
    for (int f = 0; f < MAX_FASES; f++){
        if (IsTextureValid(texInimigos[f])) UnloadTexture(texInimigos[f]);
    }
    descarregarTexturasMapa(&texturasMapa);
    descarregarFonteUI();
    CloseWindow();
    descarregarSom(&som); 
    return codigoSaida;
}
