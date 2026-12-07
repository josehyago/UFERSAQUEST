# UFERSAQUEST - Repositório

> Jogo educativo de RPG 2D desenvolvido em C com a biblioteca Raylib.

**AVISO**: Para conseguir rodar o projeto, é necessário ter a extensão **Code Runner** instalada no VS Code, o **Raylib** instalado via **MSYS2** e o ter configurado nas variáveis de ambiente do seu sistema.

--- 

## VISÃO GERAL
Informações gerais sobre o projeto.

**Resumo do projeto**

- Do que se trata o projeto? Tipo de jogo?

Jogo 2D top-down educativo/RPG onde uma caloura é transportada para uma dimensão sombria da UFERSA e precisa enfrentar desafios das disciplinas para conseguir escapar. 

- Qual o gênero?

RPG Top-Down 2D / Quiz Educativo por Turnos. 

- Pretende lançar para quais plataformas?
 
PC (Windows/Linux) — desenvolvido em C com a biblioteca Raylib.

---

## CONTROLES

| Teclado | Mouse | Ação |
| :---: | :---: | :---: |
| **WASD/SETAS** | - | Movimentação do personagem no mapa (4 direções: Cima, Baixo, Esquerda, Direita) |
| **1, 2, 3, 4** | - | Selecionar a resposta da pergunta durante a tela de combate |
| **SHIFT** | - | Correr (gasta stamina) |
| **TAB** | - | Abrir/fechar o inventário |
| **ENTER** | - | Pegar item do chão / confirmar nos menus |
| **ESC** | - | Pausar ou voltar |

---

## PERGUNTAS DOS INIMIGOS
Cada inimigo tem as suas próprias perguntas, no arquivo `src/perguntas.txt`. O arquivo é dividido em seções que começam com `#número` (o número do inimigo é o da fase dele: `#1` = Bug de C, `#4` = Loop Infinito, `#6` = Segfault Sombrio...). Ao encostar num inimigo, o jogo procura a seção dele e lê só as perguntas dali:

```
#1 Bug de C
Qual estrutura segue o conceito FIFO? | 1) Pilha | 2) Fila | 3) Árvore | 4) Grafo | 1
```

Formato de cada linha: `Enunciado | Opção 1 | Opção 2 | Opção 3 | Opção 4 | Resposta certa (0 a 3)`. Linhas começando com `//` são comentários. Inimigo sem seção própria usa as perguntas da seção `#0` (gerais). Para dar perguntas a um inimigo novo, é só criar a seção `#número` dele.

---

## RANKING
Antes de jogar, a jogadora digita o nome. Cada resposta certa vale de 100 a 300 pontos (100 + bônus de até 200 conforme o tempo que sobrava no cronômetro de 10 s). Ao fim da partida (derrota ou vitória) a pontuação entra no ranking, guardado em `src/ranking.txt` (uma linha `pontuacao;nome` por registro, top 10). O ranking pode ser visto no menu inicial.

---

## ESCOPO DO PROJETO
Detalhes do escopo do projeto como um todo.

**Referências**

- Jogos, filmes, séries, que compõem referências deste projeto.

...

**Gameplay**

- Um resumo de como funcionará o jogo a nível de gameplay.

Protótipo - Unidade 1:

1 mapa pequeno.

Movimentação da personagem em 4 direções travada por colisões de parede.

1 tipo de inimigo ("Bug de C").

1 tela de combate funcional acionada ao encostar no inimigo, exibindo uma pergunta e recebendo a resposta.

---

## MECÂNICAS
Informações gerais sobre as mecânicas do jogo.
		
**Mecânicas do Player**

- Movimentação

Movimentação por grade (baseada na matriz do mapa).

- Encontro/Colisão
 
Quando os colisores de área do jogador e do inimigo se cruzarem, o jogo transita para o estado TELA_COMBATE.

- Combate por turnos

O inimigo ataca se o jogador errar a pergunta; o jogador ataca o inimigo se acertar a pergunta.

---

## HISTÓRIA
Informações de toda a narrativa do projeto.

- Sinopse

Resumo da história do jogo.

- História (Detalhada)

História em detalhes.

- Personagens

História de cada personagem.

---

## PERSONAGENS
Ficha técnica de todos os personagens presentes no projeto.

**Protagonista**

| Atributo | Detalhes |
| :--- | :--- |
| **Nome** | Caloura |
| **Tipo** | Player |
| **Mecânicas** | Andar pelo mapa, responder perguntas, receber dano ao errar respostas |
| **Atributos** | Vida (HP) e Disciplinas Concluídas (Score) |

**Inimigos**

| Atributo | Detalhes |
| :--- | :--- |
| **Nome** | Bug de C |
| **Tipo** | Inimigo |
| **Mecânicas** | Fica parado ou rondando uma área do mapa. Bloqueia a passagem para a próxima fase até ser derrotado |




