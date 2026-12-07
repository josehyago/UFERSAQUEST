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
#include "ranking.h"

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
    
    // Prepara o combate (temporizador, mensagem). As perguntas são carregadas a cada batalha, só as do inimigo enfrentado.
    // Todos os caminhos de saída seguem até a limpeza no fim da main, que descarrega tudo uma única vez.
    EstadoCombate combate;
    inicializarCombate(&combate);
    int codigoSaida = 0;
    bool sair = false;

    // Ranking: lista encadeada carregada do arquivo (ranking.txt guarda só dados "pontuacao;nome").
    NoRanking *ranking = carregarRanking(ARQUIVO_RANKING);
    char nomeJogador[MAX_NOME_JOGADOR] = "";  // nome digitado na tela de nome (fica guardado para a próxima partida)
    int tamNomeJogador = 0;
    char nomeDestaque[MAX_NOME_JOGADOR] = ""; // registro da última partida, destacado na tela do ranking
    int pontosDestaque = -1;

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
                    // Antes de jogar, pede o nome da jogadora (vai para o ranking).
                    while (GetCharPressed() > 0) {} // esvazia as letras digitadas antes (ex: o W/S usado para navegar no menu)
                    estadoAtual = ESTADO_NOME;
                } else if (acao == ACAO_RANKING){
                    nomeDestaque[0] = '\0'; // veio do menu: não há partida para destacar
                    pontosDestaque = -1;
                    estadoAtual = ESTADO_RANKING;
                } else if (acao == ACAO_SAIR){
                    sair = true;
                }
                break;
            }

            case ESTADO_NOME: {
                ResultadoNome resultadoNome = atualizarTelaNome(nomeJogador, &tamNomeJogador);
                if (resultadoNome == NOME_CANCELADO){
                    estadoAtual = ESTADO_MENU;
                } else if (resultadoNome == NOME_CONFIRMADO){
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
                    
                    // A jogadora passa a se chamar como o nome digitado.
                    snprintf(jogador.nome, sizeof(jogador.nome), "%s", nomeJogador);

                    liberarCombate(&combate); // Limpa o banco de perguntas do combate anterior (se houver)
                    inicializarCombate(&combate);

                    // Menu do inventário
                    menuInventario.itemSelecionado = 0;

                    atualizarCamera(&camera, jogador.pos, jogador.tamanho, larguraTela, alturaTela, linhas, colunas);

                    estadoAtual = ESTADO_EXPLORACAO;
                }
                break;
            }

            case ESTADO_EXPLORACAO: {
                // Anda pelo mapa (teclado + colisão + animação).
                moverJogador(&jogador, mapa, linhas, colunas);

                // Os inimigos da fase perseguem a jogadora se a enxergarem; se a perderem de vista, voltam ao ponto onde nasceram.
                atualizarInimigos(inimigos, qtdInimigos, faseAtual, &jogador, mapa, linhas, colunas);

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

                    // Batalha nova: carrega as perguntas DESTE inimigo (seção "#fase" do perguntas.txt), com cronômetro cheio e sem mensagem.
                    if (!iniciarCombate(&combate, inimigos[tocado].fase)){
                        printf("Nao foi possivel carregar as perguntas do inimigo %d.\n", inimigos[tocado].fase);
                        codigoSaida = 1;
                        sair = true;
                        break;
                    }

                    // Na tela de combate o inimigo aparece de frente, sem estar perseguindo.
                    inimigos[tocado].perseguindo = false;
                    inimigos[tocado].voltando = false;
                    inimigos[tocado].linhaAnimacao = 0;
                    inimigos[tocado].espelharSprite = false;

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
                animarInimigo(inimigo, INIMIGO_TEMPO_QUADRO_PARADO); // o sprite sheet continua animando durante a batalha
                ResultadoCombate resultado = atualizarCombate(&combate, &jogador, inimigo);

                if (resultado == COMBATE_DERROTA){
                    registrarPontuacao(&ranking, jogador.nome, jogador.score, nomeDestaque, &pontosDestaque);
                    estadoAtual = ESTADO_GAMEOVER;
                } else if (resultado == COMBATE_VITORIA){
                    // Inimigo derrotado: some do mapa, o jogo volta a explorar e a chave cai onde ele estava.
                    inimigo->ativo = false;
                    inimigoEmCombate = -1;

                    if (inimigo->boss){
                        registrarPontuacao(&ranking, jogador.nome, jogador.score, nomeDestaque, &pontosDestaque);
                        estadoAtual = ESTADO_VITORIA;
                    } else {
                        atualizarPortasDaFase(mapa, linhas, colunas, inimigos, qtdInimigos, faseAtual);
                        estadoAtual = ESTADO_EXPLORACAO;
                    }
                }
                break;
            }

            case ESTADO_GAMEOVER:
            case ESTADO_VITORIA: {
                // ESC no fim da partida mostra o ranking (com a pontuação desta partida destacada)
                if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_ENTER)) estadoAtual = ESTADO_RANKING;
                break;
            }

            case ESTADO_RANKING: {
                // ESC ou ENTER voltam ao menu inicial
                if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_ENTER)){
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
                // Aqui só se DESENHA. O movimento da jogadora e dos inimigos é feito no bloco de atualização acima
                // (antes ele rodava de novo aqui: a jogadora andava o dobro e tudo continuava se mexendo na pausa).
                // Desenha o mapa, os itens no chão, a jogadora e os inimigos vivos da fase. Tudo é movido pela câmera.
                // A câmera é atualizada antes de desenhar, então o jogador sempre fica no centro da tela (exceto nas bordas do mapa).
                // Tudo entre BeginMode2D e EndMode2D usa coordenadas do mapa e é movido pela câmera.
                BeginMode2D(camera);
                    desenharMapa(mapa, linhas, colunas, &texturasMapa);
                    desenharItensNoChao(itensChao, qtdItensChao, faseAtual);
                    desenharJogador(&jogador);
                    desenharInimigos(inimigos, qtdInimigos, faseAtual);
                EndMode2D();
                desenharBarraStamina(&jogador);   // HUD fixo na tela
                {
                    // Nome, vida e pontos no canto superior esquerdo.
                    const char *textoHud = TextFormat("%s   HP: %d   Pontos: %d", jogador.nome, jogador.hp, jogador.score);
                    DrawRectangle(10, 10, medirTexto(textoHud, 20) + 20, 34, Fade(BLACK, 0.6f));
                    desenharTexto(textoHud, 20, 15, 20, WHITE);
                }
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
                desenharTextoCentralizado(TextFormat("Pontuação final: %d", jogador.score), 340, 24, GOLD);
                desenharTextoCentralizado("Pressione ESC para ver o ranking.", 390, 20, DARKGRAY);
                break;
            }

            case ESTADO_VITORIA: {
                desenharTextoCentralizado("VOCÊ VENCEU!", 250, 40, DARKGREEN);
                desenharTextoCentralizado("Você derrotou o Chefe e escapou da dimensão sombria.", 300, 20, DARKGRAY);
                desenharTextoCentralizado(TextFormat("Pontuação final: %d", jogador.score), 340, 24, GOLD);
                desenharTextoCentralizado("Pressione ESC para ver o ranking.", 390, 20, DARKGRAY);
                break;
            }

            case ESTADO_NOME: {
                desenharTelaNome(nomeJogador);
                break;
            }

            case ESTADO_RANKING: {
                desenharRanking(ranking, nomeDestaque[0] != '\0' ? nomeDestaque : NULL, pontosDestaque);
                break;
            }

            case ESTADO_INVENTARIO:
                desenharMenuInventario(&jogador, &menuInventario, larguraTela, alturaTela);
                break;
        }

        EndDrawing();
    }

    if (mapa != NULL) liberarMapa(mapa, linhas);
    liberarRanking(ranking);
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