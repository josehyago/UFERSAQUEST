// Mapa.h
#include <stdio.h>
#include <stdlib.h>
#include "mapa.h"
#include "entidades.h"
#include "ui.h"

// Arquivo de imagem de cada tipo de bloco. Para trocar um sprite, troque o nome aqui (ou substitua o arquivo).
// Se o arquivo não existir, desenharMapa usa uma cor no lugar e o jogo continua funcionando.
#define ARQ_GRAMA          "../assets/images/ground_05.png"
#define ARQ_TERRA          "../assets/images/ground_06.png"
#define ARQ_PAREDE         "../assets/images/Parede.png"
#define ARQ_PORTA          "../assets/images/porta.png"    // ainda não existe: usa verde
#define ARQ_PORTA_TRANCADA "../assets/images/block_05.png" // provisório: trocar por porta_trancada.png quando tiver o sprite

// FUNÇÃO: inicializarMapa
// PARÂMETROS: MapaTxt - caminho do arquivo (ex: "./mapa1.txt"); linhas e colunas - ponteiros que recebem o tamanho lido do arquivo (parâmetros de saída).
// POR QUE: facilita criar mapas. Dá para desenhar a fase no Bloco de Notas usando os números do enum TipoTile.
// PARA QUE SERVE: aloca a matriz dinamicamente (malloc) e a preenche com o conteúdo do arquivo. RETORNA a matriz pronta, ou NULL se algo falhar (arquivo ausente, formato inválido ou falta de memória), sem deixar memória vazando.
// COMPLEXIDADE: O(n2), pois lê cada célula uma vez.
int **inicializarMapa(const char *MapaTxt, int *linhas, int *colunas){
    // Abre o arquivo em modo leitura ("r"). Se não abrir, avisa no console e devolve NULL.
    FILE *file_mapa = fopen(MapaTxt, "r");
    if (file_mapa == NULL){
        perror("Erro ao abrir o arquivo do mapa");
        return NULL;
    }

    // A primeira linha do arquivo traz o tamanho: "linhas colunas".
    if (fscanf(file_mapa, "%d %d", linhas, colunas) != 2 || *linhas <= 0 || *colunas <= 0){
        printf("Cabecalho invalido em %s\n", MapaTxt);
        fclose(file_mapa);
        return NULL;
    }

    // Aloca o vetor de ponteiros (uma posição para cada linha da matriz).
    int **vetor_mapa = (int **) malloc(*linhas * sizeof(int *));
    if (vetor_mapa == NULL){
        printf("Erro ao alocar memoria.\n");
        fclose(file_mapa);
        return NULL;
    }

    // Aloca cada linha com o número de colunas. Se alguma falhar, libera as anteriores e desiste.
    for (int i = 0; i < *linhas; i++){
        vetor_mapa[i] = (int *) malloc(*colunas * sizeof(int));
        if (vetor_mapa[i] == NULL){
            printf("Erro ao alocar memoria.\n");
            for (int x = 0; x < i; x++) free(vetor_mapa[x]);
            free(vetor_mapa);
            fclose(file_mapa);
            return NULL;
        }
    }

    // Lê os números restantes do arquivo e preenche a matriz célula por célula.
    for (int i = 0; i < *linhas; i++){
        for (int j = 0; j < *colunas; j++){
            if (fscanf(file_mapa, "%d", &vetor_mapa[i][j]) != 1){
                printf("Mapa %s incompleto (linha %d, coluna %d)\n", MapaTxt, i, j);
                liberarMapa(vetor_mapa, *linhas);
                fclose(file_mapa);
                return NULL;
            }
        }
    }

    fclose(file_mapa);
    return vetor_mapa;
}

// FUNÇÃO: extrairMarcas (uso interno deste arquivo)
// PARÂMETROS: vetor_mapa, linhas, colunas - a matriz recém-lida; marcas - recebe o que foi marcado (parâmetro de saída).
// POR QUE: spawn, inimigos e itens são desenhados no próprio .txt (valores 5, 6 e 7), mas para colisão e desenho eles precisam ser chão comum.
// PARA QUE SERVE: percorre a matriz, anota a posição de cada marcação em marcas e troca a marcação por TILE_GRAMA.
// COMPLEXIDADE: O(linhas * colunas).
static void extrairMarcas(int **vetor_mapa, int linhas, int colunas, MarcasMapa *marcas){
    for (int i = 0; i < linhas; i++){
        for (int j = 0; j < colunas; j++){
            PosTile pos = { i, j };

            switch (vetor_mapa[i][j]){
                case MARCA_SPAWN:
                    if (!marcas->temSpawn){ // vale só a primeira marcação de spawn
                        marcas->temSpawn = true;
                        marcas->spawn = pos;
                    }
                    vetor_mapa[i][j] = TILE_GRAMA;
                    break;
                case MARCA_INIMIGO:
                    if (marcas->qtdInimigos < MAX_MARCAS) marcas->inimigos[marcas->qtdInimigos++] = pos;
                    vetor_mapa[i][j] = TILE_GRAMA;
                    break;
                case MARCA_ITEM:
                    if (marcas->qtdItens < MAX_MARCAS) marcas->Itens[marcas->qtdItens++] = pos;
                    vetor_mapa[i][j] = TILE_GRAMA;
                    break;
                default:
                    break; // não é marcação: continua como está
            }
        }
    }
}

// FUNÇÃO: carregarFase
// PARÂMETROS: fase - número da fase (1 a MAX_FASES); linhas e colunas - recebem o tamanho do mapa; marcas - recebe spawn, inimigos e itens marcados no arquivo.
// POR QUE: o nome do arquivo e a leitura das marcações ficam num lugar só (antes o nome era montado na main e em checarTransicaoDeFase).
// PARA QUE SERVE: lê "./mapa<fase>.txt" e RETORNA a matriz já pronta para jogar (marcações viram grama), ou NULL se a fase não existir ou o arquivo falhar.
int **carregarFase(int fase, int *linhas, int *colunas, MarcasMapa *marcas){
    *marcas = (MarcasMapa){ 0 }; // começa sem nenhuma marcação

    if (fase < 1 || fase > MAX_FASES) return NULL;

    char nomeArq[40];
    snprintf(nomeArq, sizeof(nomeArq), "./mapa%d.txt", fase);

    int **vetor_mapa = inicializarMapa(nomeArq, linhas, colunas);
    if (vetor_mapa == NULL) return NULL;

    extrairMarcas(vetor_mapa, *linhas, *colunas, marcas);
    return vetor_mapa;
}

// FUNÇÃO: liberarMapa
// PARÂMETROS: vetor_mapa - a matriz a ser apagada; linhas - quantas linhas ela tem.
// POR QUE: toda memória pedida com malloc precisa ser devolvida com free, senão há vazamento.
// PARA QUE SERVE: limpa da memória o mapa antigo antes de carregar o próximo (ou ao fechar o jogo).
// COMPLEXIDADE: O(n).
void liberarMapa(int **vetor_mapa, int linhas){
    // Libera cada linha (vetor_mapa[i]) primeiro
    for (int i = 0; i < linhas; i++) free(vetor_mapa[i]);
    // e só depois o vetor de ponteiros principal.
    free(vetor_mapa);
}

// FUNÇÃO: carregarTexturasMapa
// PARÂMETROS: t - struct que recebe as texturas dos blocos.
// POR QUE: antes só existiam grama e parede e as portas eram desenhadas lendo fora da imagem. Agora cada tipo de bloco tem o seu arquivo.
// PARA QUE SERVE: carrega a imagem de cada bloco. O que não existir fica inválido e é desenhado com cor provisória.
void carregarTexturasMapa(TexturasMapa *t){
    t->grama = carregarTexturaOpcional(ARQ_GRAMA);
    t->terra = carregarTexturaOpcional(ARQ_TERRA);
    t->parede = carregarTexturaOpcional(ARQ_PAREDE);
    t->porta = carregarTexturaOpcional(ARQ_PORTA);
    t->portaTrancada = carregarTexturaOpcional(ARQ_PORTA_TRANCADA);
}

// FUNÇÃO: descarregarTexturasMapa
// PARÂMETROS: t - texturas criadas por carregarTexturasMapa.
// POR QUE: texturas ocupam memória da placa de vídeo e precisam ser devolvidas.
// PARA QUE SERVE: descarrega todas as texturas válidas do mapa.
void descarregarTexturasMapa(TexturasMapa *t){
    Texture2D *todas[] = { &t->grama, &t->terra, &t->parede, &t->porta, &t->portaTrancada };

    for (int k = 0; k < 5; k++){
        if (IsTextureValid(*todas[k])) UnloadTexture(*todas[k]);
        *todas[k] = (Texture2D){ 0 };
    }
}

// FUNÇÃO: desenharBloco (uso interno deste arquivo)
// PARÂMETROS: textura - imagem do bloco; destino - onde desenhar; corReserva - cor usada se a imagem não existir.
// POR QUE: evita repetir o "tem imagem? senão usa cor" para cada tipo de bloco.
// PARA QUE SERVE: desenha a imagem inteira esticada no tile, ou um quadrado da cor reserva.
static void desenharBloco(Texture2D textura, Rectangle destino, Color corReserva){
    if (IsTextureValid(textura)){
        Rectangle origem = { 0, 0, (float)textura.width, (float)textura.height };
        DrawTexturePro(textura, origem, destino, (Vector2){ 0, 0 }, 0.0f, WHITE);
    } else {
        DrawRectangleRec(destino, corReserva);
    }
}

// FUNÇÃO: desenharMapa
// PARÂMETROS: vetor_mapa, linhas, colunas - a matriz; t - imagens de cada tipo de bloco.
// POR QUE: a matriz só guarda números; alguém precisa transformá-los em imagens na tela.
// PARA QUE SERVE: percorre a matriz e desenha cada bloco com a imagem do seu tipo (ou cor provisória, se a imagem não existir).
// COMPLEXIDADE: O(linhas * colunas) por quadro.
void desenharMapa(int **vetor_mapa, int linhas, int colunas, const TexturasMapa *t){
    for (int i = 0; i < linhas; i++){
        for (int j = 0; j < colunas; j++){
            // Converte a posição da matriz (índices) para pixels. Ex: coluna 2 * 100px = posição 200px no eixo X.
            Rectangle destino = { (float)(j * MAPA_TILE_SIZE), (float)(i * MAPA_TILE_SIZE), MAPA_TILE_SIZE, MAPA_TILE_SIZE };

            switch (vetor_mapa[i][j]){
                case TILE_PAREDE:         desenharBloco(t->parede, destino, DARKGRAY); break;
                case TILE_TERRA:          desenharBloco(t->terra, destino, BROWN); break;
                case TILE_PORTA:
                case TILE_VOLTA:          desenharBloco(t->porta, destino, GREEN); break;
                case TILE_PORTA_TRANCADA: desenharBloco(t->portaTrancada, destino, MAROON); break;
                default:                  desenharBloco(t->grama, destino, DARKGREEN); break;
            }
        }
    }
}

// FUNÇÃO: checarColisaoComMapa
// PARÂMETROS: vetor_mapa, linhas, colunas - o mapa; playerRec - retângulo de colisão (hitbox) a testar.
// POR QUE: impede o jogador de atravessar paredes e portas trancadas.
// PARA QUE SERVE: RETORNA true se o retângulo bate em parede/porta trancada, false se o caminho está livre.
// COMPLEXIDADE: O(1). Só olha os poucos blocos sob o retângulo, nunca o mapa inteiro.
bool checarColisaoComMapa(int **vetor_mapa, int linhas, int colunas, Rectangle playerRec){

    // Converte os cantos do retângulo (pixels) em índices da matriz: só esses blocos precisam ser testados.
    int minX = (int)(playerRec.x / MAPA_TILE_SIZE);
    int minY = (int)(playerRec.y / MAPA_TILE_SIZE);
    int maxX = (int)((playerRec.x + playerRec.width)  / MAPA_TILE_SIZE);
    int maxY = (int)((playerRec.y + playerRec.height) / MAPA_TILE_SIZE);

    // Trava os índices dentro da matriz para nunca ler fora dela.
    if (minX < 0) minX = 0;
    if (minY < 0) minY = 0;
    if (maxX >= colunas) maxX = colunas - 1;
    if (maxY >= linhas)  maxY = linhas - 1;

    // Vasculha apenas a área próxima ao jogador.
    for (int i = minY; i <= maxY; i++){
        for (int j = minX; j <= maxX; j++){
            // Só parede e porta trancada bloqueiam a passagem.
            if (vetor_mapa[i][j] == TILE_PAREDE || vetor_mapa[i][j] == TILE_PORTA_TRANCADA){

                // Cria um Rectangle para esse bloco.
                Rectangle bloco = { j * MAPA_TILE_SIZE, i * MAPA_TILE_SIZE, MAPA_TILE_SIZE, MAPA_TILE_SIZE };

                // CheckCollisionRecs (Raylib) retorna true se os dois retângulos se sobrepõem.
                if (CheckCollisionRecs(playerRec, bloco)) return true;
            }
        }
    }
    return false; // Nenhum bloco sólido encontrado: caminho livre.
}

// FUNÇÃO: abrirPortasDaFase
// PARÂMETROS: vetor_mapa, linhas, colunas - o mapa da fase atual.
// POR QUE: as portas trancadas abrem quando o inimigo da fase é derrotado (não existe mais chave).
// PARA QUE SERVE: troca todas as portas trancadas (3) do mapa por portas abertas (2). Não precisa guardar nada: ao recarregar a fase, a main chama de novo se o inimigo já estiver morto.
// COMPLEXIDADE: O(linhas * colunas).
void abrirPortasDaFase(int **vetor_mapa, int linhas, int colunas){
    for (int i = 0; i < linhas; i++){
        for (int j = 0; j < colunas; j++){
            if (vetor_mapa[i][j] == TILE_PORTA_TRANCADA) vetor_mapa[i][j] = TILE_PORTA;
        }
    }
}

// FUNÇÃO: colocarJogadorNoTile
// PARÂMETROS: j - jogador; lin e col - tile de destino.
// POR QUE: pos é o canto do sprite (80px), mas a colisão é a hitbox (56px) colada nos pés; para "estar no tile" é a hitbox que deve ficar no centro dele.
// PARA QUE SERVE: move a jogadora para que o centro da hitbox fique no centro do tile (lin, col).
void colocarJogadorNoTile(Jogador *j, int lin, int col){
    float centroX = col * MAPA_TILE_SIZE + MAPA_TILE_SIZE / 2.0f;
    float centroY = lin * MAPA_TILE_SIZE + MAPA_TILE_SIZE / 2.0f;

    // Distância entre o canto do sprite e o centro da hitbox (não depende da posição atual).
    Rectangle h = obterHitbox(j);
    float deslocX = (h.x + h.width / 2.0f) - j->pos.x;
    float deslocY = (h.y + h.height / 2.0f) - j->pos.y;

    j->pos.x = centroX - deslocX;
    j->pos.y = centroY - deslocY;
}

// FUNÇÃO: acharVizinhoLivre (uso interno deste arquivo)
// PARÂMETROS: vetor_mapa, linhas, colunas - o mapa; lin e col - tile de partida; saidaLin e saidaCol - recebem o tile encontrado.
// POR QUE: a jogadora que chega por uma porta precisa nascer no chão ao lado dela, nunca dentro da porta ou da parede.
// PARA QUE SERVE: procura acima, abaixo, à esquerda e à direita um tile de grama ou terra. RETORNA true se achou.
static bool acharVizinhoLivre(int **vetor_mapa, int linhas, int colunas, int lin, int col, int *saidaLin, int *saidaCol){
    const int dLin[4] = { 0, 0, -1, 1 };
    const int dCol[4] = { 1, -1, 0, 0 };

    for (int k = 0; k < 4; k++){
        int l = lin + dLin[k];
        int c = col + dCol[k];
        if (l < 0 || l >= linhas || c < 0 || c >= colunas) continue;

        if (vetor_mapa[l][c] == TILE_GRAMA || vetor_mapa[l][c] == TILE_TERRA){
            *saidaLin = l;
            *saidaCol = c;
            return true;
        }
    }
    return false;
}

// FUNÇÃO: posicionarJogadorNaChegada (uso interno deste arquivo)
// PARÂMETROS: j - jogador; vetor_mapa, linhas, colunas - o mapa novo; marcas - marcações lidas dele; avancou - true se veio da fase anterior, false se voltou da seguinte.
// POR QUE: antes a posição era calculada supondo portas nas laterais e mapas do mesmo tamanho; agora cada mapa pode ter portas em qualquer lugar.
// PARA QUE SERVE: coloca a jogadora (1) na marcação de spawn, se avançou e o mapa tem uma; (2) senão, no chão ao lado da porta por onde ela entrou (entrada se avançou, saída se voltou); (3) senão, no primeiro tile livre do mapa.
static void posicionarJogadorNaChegada(Jogador *j, int **vetor_mapa, int linhas, int colunas, const MarcasMapa *marcas, bool avancou){
    int lin = -1, col = -1;

    // 1) Marcação de spawn do arquivo.
    if (avancou && marcas->temSpawn){
        lin = marcas->spawn.lin;
        col = marcas->spawn.col;
    }

    // 2) Chão ao lado da porta de chegada.
    for (int i = 0; i < linhas && lin == -1; i++){
        for (int k = 0; k < colunas && lin == -1; k++){
            int tipo = vetor_mapa[i][k];
            bool ehPortaDeChegada = avancou ? (tipo == TILE_VOLTA) : (tipo == TILE_PORTA || tipo == TILE_PORTA_TRANCADA);
            if (ehPortaDeChegada) acharVizinhoLivre(vetor_mapa, linhas, colunas, i, k, &lin, &col);
        }
    }

    // 3) Último recurso: primeiro tile livre.
    for (int i = 0; i < linhas && lin == -1; i++){
        for (int k = 0; k < colunas && lin == -1; k++){
            if (vetor_mapa[i][k] == TILE_GRAMA || vetor_mapa[i][k] == TILE_TERRA){ lin = i; col = k; }
        }
    }

    if (lin == -1){ lin = 1; col = 1; } // mapa sem nenhum chão livre (não deveria acontecer)
    colocarJogadorNoTile(j, lin, col);
}

// FUNÇÃO: checarTransicaoDeFase
// PARÂMETROS: vetor_mapa - mapa atual; linhas, colunas - ponteiros com o tamanho do mapa atual (são atualizados se a fase mudar); j - jogador (sua posição é ajustada); faseAtual - ponteiro para o número da fase (é atualizado se a fase mudar).
// POR QUE: o jogo tem várias salas; pisar numa porta precisa levar o jogador para outra.
// PARA QUE SERVE: se o centro da hitbox do jogador está sobre uma porta (2 = avançar, -1 = voltar), carrega o mapa da outra fase e reposiciona o jogador. RETORNA o ponteiro do mapa que deve ser usado daqui para frente (o novo, ou o mesmo se nada mudou).
// COMPLEXIDADE: O(1) quando não há porta; O(linhas x colunas) no quadro em que a fase é carregada.
int **checarTransicaoDeFase(int **vetor_mapa, int *linhas, int *colunas, Jogador *j, int *faseAtual){
    // Tile onde está o centro da hitbox.
    Rectangle h = obterHitbox(j);
    int col = (int)((h.x + h.width / 2.0f) / MAPA_TILE_SIZE);
    int lin = (int)((h.y + h.height / 2.0f) / MAPA_TILE_SIZE);

    // Verificação de segurança para não tentar ler fora da matriz.
    if (lin < 0 || lin >= *linhas || col < 0 || col >= *colunas) return vetor_mapa;

    int tipoPorta = vetor_mapa[lin][col];
    if (tipoPorta != TILE_PORTA && tipoPorta != TILE_VOLTA) return vetor_mapa;

    bool avancou = (tipoPorta == TILE_PORTA);
    int novaFase = *faseAtual + (avancou ? 1 : -1);

    // Carrega o mapa novo ANTES de apagar o antigo: se falhar, a jogadora continua no mapa atual.
    int novasLinhas = 0, novasColunas = 0;
    MarcasMapa marcas;
    int **novoMapa = carregarFase(novaFase, &novasLinhas, &novasColunas, &marcas);

    if (novoMapa == NULL){
        printf("Fase %d nao existe ou nao pode ser carregada. Porta desativada.\n", novaFase);
        vetor_mapa[lin][col] = TILE_GRAMA; // vira grama, evitando tentar de novo a cada quadro
        return vetor_mapa;
    }

    liberarMapa(vetor_mapa, *linhas);
    *linhas = novasLinhas;
    *colunas = novasColunas;
    *faseAtual = novaFase;

    posicionarJogadorNaChegada(j, novoMapa, novasLinhas, novasColunas, &marcas, avancou);
    return novoMapa;
}