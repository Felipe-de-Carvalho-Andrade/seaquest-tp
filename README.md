# Trabalho prático de Seaquest

Trabalho prático desenvolvido para a disciplina **Programação e Desenvolvimento de Software** (**02/2026**), que consistiu em implementar um jogo gráfico completo em linguagem C usando a biblioteca Allegro 5. Foi desenvolvida uma versão simplificada e modificada de **Seaquest**, jogo lançado pela Atari em 1983.

**Autor:** Felipe de Carvalho Andrade

![Partida em andamento](docs/partida.png)
![Chefe](docs/chefe.png)

## Jogo

### Do objetivo

O jogador controla um submarino amarelo que deve **resgatar mergulhadores** (brancos) espalhados pelo oceano, desviando ou destruindo **torpedos** inimigos (vermelhos). O submarino tem oxigênio limitado e precisa voltar à superfície periodicamente para reabastecer. O objetivo é acumular o maior número de pontos possível sem perder todas as vidas e sem ficar sem oxigênio.

### Das mecânicas

- **Cenário:** a tela (960×540) é dividida em duas regiões: a superfície, na parte superior, e o oceano, que ocupa o restante. Sobre a parte superior fica o painel (HUD) com pontuação, vidas, munição e barra de oxigênio.
- **Velocidade do submarino:** é maior perto da superfície e diminui gradualmente com a profundidade (5 px/quadro na superfície, cerca de 2,7 logo abaixo dela e 0,5 no fundo). O movimento respeita os limites da tela.
- **Objetos do oceano:** existem sempre 12 objetos em movimento, cada um sendo um mergulhador ou um torpedo. Cada objeto nasce fora da tela, com profundidade, direção (esquerda ou direita), velocidade (1 a 5 px/quadro) e tipo sorteados aleatoriamente. Ao sair completamente da tela, ele é reposicionado com novos valores sorteados.
- **Resgate:** encostar em um mergulhador remove-o da tela, reposiciona-o e dá **1 ponto**.
- **Torpedos:** encostar em um torpedo custa **1 vida** e concede 2 segundos de invulnerabilidade (o submarino pisca). A partida termina quando as vidas acabam. O jogador começa com 3 vidas e pode ter no máximo 5.
- **Oxigênio:** a barra diminui 1 unidade por segundo enquanto o submarino está submerso (12 unidades no total) e recarrega 2 unidades por segundo na superfície. Se o oxigênio chegar a zero, a partida termina imediatamente.
- **Fim de jogo:** a situação final do submarino é exibida por 2 segundos (com a animação da explosão) e, em seguida, aparece a tela de encerramento com a pontuação.

### Das mecânicas adicionais

- **Tiros:** o submarino dispara torpedos na direção para a qual está apontando. Cada acerto em um torpedo inimigo o destrói e vale 1 ponto. Há no máximo 2 tiros na tela, intervalo de 1 segundo entre disparos e um estoque de 4 munições, que só é recarregado na superfície (1 unidade a cada 2 segundos). Só é possível atirar submerso.
- **Chefe:** a cada 20 pontos aparece um chefe (um peixe-pescador gigante) que entra pelas laterais, vai e volta na horizontal e oscila na vertical em forma de onda. Ele tem 3 pontos de vida (exibidos em uma barra acima dele), pisca ao ser atingido e, ao ser derrotado, concede 5 pontos e uma grande explosão. Encostar nele custa 1 vida. Depois de derrotado, o próximo chefe surge 20 pontos adiante.
- **Dificuldade progressiva:** a cada 15 pontos o nível aumenta (até o nível 4). Os objetos ficam mais rápidos (×1,1, ×1,2 e ×1,3) e a chance de um novo objeto ser torpedo sobe de 50% para 55%, 60% e 65%.
- **Recompensas:** a cada 15 pontos o jogador ganha uma vida extra (limite de 5) e, a cada 5 mergulhadores resgatados, recupera 25% do oxigênio máximo.
- **Explosões animadas:** círculos que crescem e desaparecem quando um torpedo é destruído, quando o jogador é atingido, quando o chefe leva dano ou é derrotado e quando o oxigênio acaba.
- **Sons e música:** efeitos para tiro, resgate, explosão, aparecimento do chefe e fim de jogo, além de uma música de fundo em loop durante a partida.

### Dos controles

| Ação do jogador            | Tecla   |
|----------------------------|:-------:|
| Mover para cima            |   `W`   |
| Mover para baixo           |   `S`   |
| Mover para a esquerda      |   `A`   |
| Mover para a direita       |   `D`   |
| Atirar (somente submerso)  | `Espaço`|

Para sair, basta fechar a janela. Se isso for feito durante uma partida, a tela final é exibida e o recorde é atualizado normalmente.

### Do recorde

A maior pontuação histórica é armazenada no arquivo de texto `record.txt`, criado na pasta do jogo. Ao final de cada partida, a pontuação é comparada ao recorde anterior:

- se for superada, o arquivo é atualizado e a tela final exibe **NEW RECORD!** junto com a pontuação;
- caso contrário, a tela final exibe a pontuação obtida e o recorde armazenado.

## Compilação

O projeto é composto por um único arquivo-fonte, `seaquest.c`, e utiliza a biblioteca Allegro 5 com os módulos de fontes (`font` e `ttf`), imagens, primitivas e áudio (`audio` e `acodec`).

Copie `seaquest.c` e a pasta `assets/` para uma pasta ao lado das DLLs e do `Makefile`, e execute:

```
make
```

Se o seu `Makefile` linka a versão *monolith* da Allegro, o áudio já está incluído. Caso contrário, é necessário adicionar `allegro_audio` e `allegro_acodec` às bibliotecas ligadas.

O jogo deve ser executado **a partir da pasta raiz do projeto**, pois todos os caminhos de arquivos (`assets/...` e `record.txt`) são relativos.

## Arquivos

```
seaquest-tp/
├── seaquest.c
├── README.md
├── record.txt              (gerado pelo jogo na primeira partida)
└── assets/
    ├── fonts/
    │   └── arial.ttf
    ├── images/
    │   ├── background.jpg  (cenário: superfície e oceano)
    │   ├── sub.png         (submarino)
    │   ├── diver.png       (mergulhador)
    │   ├── foe.png         (torpedo inimigo)
    │   ├── boss.png        (chefe)
    │   ├── fire.png        (tiro do submarino)
    │   └── heart.png       (ícone de vida)
    └── sounds/
        ├── music.wav       (música de fundo, em loop)
        ├── shot.wav        (tiro)
        ├── rescue.wav      (resgate de mergulhador)
        ├── explosion.wav   (explosões)
        ├── boss.wav        (aparecimento do chefe)
        └── gameover.wav    (fim de jogo)
```

Para o funcionamento do jogo é fundamental a existência da fonte e de **todas as imagens** em `assets/`: se algum desses arquivos estiver ausente, o jogo exibe uma mensagem de erro e não inicia. Os **sons são opcionais**: se o áudio não estiver disponível ou algum `.wav` faltar, o jogo continua normalmente, apenas sem aquele som.

**Créditos dos assets:** os arquivos `.png` e todos os `.wav` foram gerados por script especificamente para este trabalho por meio do Claude AI.

## Organização do código

O código está em um único arquivo, dividido em seções na seguinte ordem: estruturas (`Weapon`, `Sub`, `Diver`, `Shot`, `Explosion`, `Boss`), constantes de configuração, variáveis globais (imagens, sons e estado), protótipos agrupados por assunto, funções e `main`. As funções possuem comentários no estilo Doxygen (`@brief`) explicando seu comportamento.

| Assunto                | Principais funções                                                                 |
|------------------------|------------------------------------------------------------------------------------|
| Inicialização          | `initGlobalVars`, `initAssets`, `destroyAssets`, `initSub`, `initDiver`, `initShots`, `initExplosions`, `initBoss` |
| Submarino              | `updateSub`, `updateOxygen`, `drawSub`, `handleKeyDown`, `handleKeyUp`             |
| Mergulhadores e torpedos | `initDiver`, `updateDiver`, `isObjectOutOfBounds`, `drawDiver`                   |
| Colisões               | `rectCollision`, `colisionDetected`, `bossCollision`, `checkShotCollisions`        |
| Armas                  | `initWeapon`, `updateSubCombatState`, `updateAmmo`, `fireShot`, `updateShots`, `drawShots` |
| Chefe                  | `spawnBoss`, `updateBoss`, `drawBoss`                                              |
| Explosões              | `startExplosion`, `updateExplosions`, `drawExplosions`                             |
| Dificuldade e recompensas | `updateDifficulty`, `getEnemySpeedMultiplier`, `getEnemySpawnChance`, `checkExtraLifeReward`, `checkOxygenReward` |
| Áudio                  | `playSound`, `playMusic`                                                           |
| Recorde e tela final   | `loadRecord`, `updateRecord`, `drawEndScreen`, `playEndAnimation`                  |
| Laço principal         | `updateGame`, `drawGame`, `main`                                                   |

Os objetos do oceano são gerenciados por um vetor (`Diver diver[NUM_DIVERS]`, com 12 posições) e a estrutura `Diver` guarda posição, direção, velocidade base e tipo (`foe` igual a 1 para torpedo e 0 para mergulhador).

### Ajuste de parâmetros

Todos os valores de balanceamento ficam em constantes no início de `seaquest.c`, o que permite ajustar o jogo sem alterar a lógica:

| Constante                 | Efeito                                              |
|---------------------------|-----------------------------------------------------|
| `NUM_DIVERS`              | Quantidade de objetos no oceano (padrão 12)         |
| `SUB_VEL_ABOVE`, `SUB_VEL_SHALLOW`, `SUB_VEL_SEA` | Velocidades do submarino        |
| `MAX_OXYGEN`, `OXYGEN_CONSUMPTION`, `OXYGEN_RECHARGE` | Sistema de oxigênio         |
| `MAX_AMMO`, `SHOT_COOLDOWN_FRAMES`, `AMMO_RECHARGE_FRAMES` | Sistema de tiros       |
| `BOSS_MAX_HP`, `BOSS_SCORE_INTERVAL`, `BOSS_REWARD`, `BOSS_VEL` | Comportamento do chefe |
| `LIVES`                   | Vidas iniciais do jogador                           |

## Requisitos do enunciado

| Requisito                                              | Situação                                                                                   |
|--------------------------------------------------------|--------------------------------------------------------------------------------------------|
| Movimentação em 4 direções (WASD), velocidades diferentes | Implementado                                                                            |
| 12 objetos em movimento, em profundidades diferentes   | Implementado (vetor `diver[12]`)                                                           |
| Tipo, direção e velocidade aleatórios e reposicionamento | Implementado                                                                             |
| Resgate de mergulhadores (+1 ponto e reposicionamento) | Implementado                                                                               |
| Colisão com torpedo encerra a partida                  | Implementado com **sistema de vidas** (extra): a partida termina quando as vidas acabam     |
| Sistema de oxigênio                                    | Implementado; o reabastecimento na superfície é **gradual** (2 unidades por segundo)        |
| Pontuação e barra de oxigênio sempre visíveis          | Implementado (HUD superior)                                                                |
| Tela final com situação do submarino por ~2 s          | Implementado                                                                               |
| Recorde em arquivo de texto e mensagem "NEW RECORD!"   | Implementado (`record.txt`)                                                                |

## Funcionalidades extras

- **Imagens (sprites):** submarino, mergulhador, torpedo, chefe, tiro, ícone de vida e cenário.
- **Sons e músicas:** cinco efeitos sonoros e música de fundo em loop.
- **Animações:** explosões em colisões, tiros e fim de jogo; submarino piscando durante a invulnerabilidade; chefe piscando ao ser atingido.
- **Tiros disparados pelo submarino** com sistema de munição limitada e recarga na superfície.
- **Chefe** com movimento senoidal, barra de vida e recompensa.
- **Sistema de vidas** com invulnerabilidade temporária.
- **Aumento progressivo da dificuldade** conforme a pontuação.
- **Recompensas:** vida extra e bônus de oxigênio.
- **Movimentos mais sofisticados dos inimigos:** o chefe oscila e inverte a direção ao tocar as bordas.
