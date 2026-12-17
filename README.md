# Trabalho prático de Seaquest

Trabalho prático da disciplina de Programação e Desenvolvimento de Software (PDS-1), UFMG: um jogo gráfico completo em C, usando a biblioteca Allegro 5. É uma versão simplificada e modificada de **Seaquest**, jogo da Atari de 1983.

![Partida em andamento](docs/partida.png) <br>
![Chefe](docs/chefe.png)

## Stack

C, usando a biblioteca gráfica [Allegro 5](https://liballeg.org/) (vídeo, fontes, primitivas e áudio). Arquivo único (`seaquest.c`), sem outras dependências.

## Sobre o jogo

O jogador controla um submarino que precisa resgatar mergulhadores e desviar (ou atirar em) torpedos inimigos, administrando oxigênio e munição limitados — o submarino precisa voltar à superfície para reabastecer os dois. A cada intervalo de pontos aparece um chefe, a dificuldade sobe progressivamente (inimigos mais rápidos e mais torpedos), e o jogador ganha vida extra e bônus de oxigênio por desempenho. A maior pontuação é salva em `record.txt` e comparada a cada partida.

Além do que o enunciado do trabalho pedia, o jogo tem sistema de tiros, chefe, dificuldade progressiva, animações de explosão e efeitos sonoros com música de fundo.

## Controles

| Ação | Tecla |
|---|:---:|
| Mover | `W` `A` `S` `D` |
| Atirar (só submerso) | `Espaço` |

Fechar a janela encerra a partida e atualiza o recorde normalmente.

## Como compilar e executar

O jogo precisa da Allegro 5 instalada (módulos `font`, `ttf`, `image`, `primitives`, `audio`, `acodec`). Ajuste os caminhos no `Makefile` para a sua instalação e rode:

```bash
make
```

> O jogo utiliza a Allegro 5.0.10 por meio de sua biblioteca monolítica (liballegro-5.0.10-monolith-mt.a).
> 
> O Makefile está configurado especificamente para Windows com MinGW 4.7.0. Caso utilize outra instalação, ajuste os caminhos e a versão da Allegro no próprio arquivo.

Execute a partir da pasta raiz do projeto — os caminhos de `assets/` e `record.txt` são relativos.

## Estrutura

```
seaquest-tp/
├── seaquest.c
├── Makefile
├── record.txt              (gerado pelo jogo na primeira partida)
└── assets/
    ├── fonts/arial.ttf
    ├── images/              (submarino, mergulhador, torpedo, chefe, tiro, HUD)
    └── sounds/              (tiro, resgate, explosão, chefe, fim de jogo, música)
```

Imagens e sons são obrigatórios para o jogo iniciar; áudio ausente não impede a execução, só desativa o som correspondente.

## Autoria

Felipe de Carvalho Andrade. O código em `seaquest.c` é autoral; os assets de imagem e áudio em `assets/images/` e `assets/sounds/` foram gerados especificamente para este projeto com auxílio de IA (Claude).
