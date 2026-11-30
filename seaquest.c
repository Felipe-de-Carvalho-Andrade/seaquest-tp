#include <stdio.h>
#include <stdlib.h>
#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_ttf.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_image.h>
#include <math.h>
#include <time.h>


typedef struct Weapon {
	int fire_cooldown; // Quadros restantes ate o proximo disparo permitido.
	int ammo;          // Quantidade atual de torpedos disponiveis.
	int ammo_recharge; // Quadros acumulados para recuperar uma unidade de municao.
} Weapon;

typedef struct Sub {
	float x, y;
	float vel;	
	int dir_x;
	int dir_y;
	int facing_dir;    // Direcao horizontal para onde o submarino esta apontando (1 ou -1).
	float oxygen;
	int invulnerability;
	ALLEGRO_COLOR color;
	Weapon weapon;
} Sub;

typedef struct Diver {
	float x,y;
	int dir_x;
	float vel;
	float base_vel;
	int foe;
	ALLEGRO_COLOR color;
} Diver;

typedef struct Shot {
	float x, y;
	float vel;
	int dir_x;
	int active;
	ALLEGRO_COLOR color;
} Shot;



/* Frequencia de atualizacao do jogo, em quadros por segundo.
 * As velocidades das estruturas sao medidas em pixels por quadro. */
const float FPS = 60;

/* Dimensoes da janela. */
const int SCREEN_W = 960;
const int SCREEN_H = 540;

/* Configuracoes do submarino */
const int SUB_HEIGHT = 20;
const int SUB_WIDTH = 80;
const float SUB_VEL_ABOVE = 5;
const float SUB_VEL_SHALLOW = 2.7;
const float SUB_VEL_SEA = 0.5;

/* Configuracoes dos mergulhadores */
#define NUM_DIVERS 12
const int DIVER_WIDTH = 8;
const int DIVER_HEIGHT = 3;

/* Dimensoes previstas para inimigos. */
const int FOE_WIDTH = 32;
const int FOE_HEIGTH = 14;

/* Configuracoes do sistema de armas */
#define MAX_SHOTS 2

const int SHOT_WIDTH = 14;
const int SHOT_HEIGHT = 5;
const float SHOT_VEL = 6.0;
const int SHOT_COOLDOWN_FRAMES = 60;
const int AMMO_RECHARGE_FRAMES = 120; // 2 segundos a 60 FPS.
const int MAX_AMMO = 4;

/* Configuracoes de oxigenio */
const int MAX_OXYGEN = 12;
const float OXYGEN_CONSUMPTION = 1.0;
const float OXYGEN_RECHARGE = 2.0;


/* Altura da faixa superior da tela e pontuacao corrente. */
int SEA_LEVEL;
int SCORE = 0;
int LIVES = 3;

/* Configuracoes Globais */
ALLEGRO_COLOR SEA_COLOR;
ALLEGRO_COLOR SKY_COLOR;
ALLEGRO_FONT *size_32;
float MAX_DIST_COLLISION_DIVER;
float MAX_DIST_COLLISION_FOE;


/* Inicializacao */
void initGlobalVars(void);
void initWeapon(Weapon *weapon);
void initSub(Sub *sub);
void initDiver(Diver *diver, int difficulty_level);
void initShots(Shot shots[]);

/* Funcoes auxiliares */
int randInt(int min, int max);
int isAboveSea(float pos_y);
int isObjectOutOfBounds(Diver *d);
int rectCollision(float a_left, float a_top, float a_right, float a_bottom,
                  float b_left, float b_top, float b_right, float b_bottom);

/* Movimentacao */
void updateSpeed(Sub *s);
void screenLimit(Sub *s);
void updateSub(Sub *s);
void updateSubCombatState(Sub *s);
void updateDiver(Diver *diver, int difficulty_level);

/* Colisoes */
int colisionDetected(Sub s, Diver d);

/* Sistema de armas e tiros */
void fireShot(Shot shots[], Sub *sub);
void updateShotMovement(Shot shots[]);
void checkShotCollisions(Shot shots[], Diver divers[], int *score, int *difficulty_level);
void updateShots(Shot shots[], Diver divers[], int *score, int *difficulty_level);

/* Gerenciamento de recursos */
void updateOxygen(Sub *s);
void updateAmmo(Sub *s);

/* Desenho */
void drawScenario(Sub sub);
void drawSub(Sub sub);
void drawDiver(Diver diver);
void drawShots(Shot shots[]);
void drawGame(Sub sub, Diver divers[], Shot shots[]);

/* Atualizacao geral da partida */
void updateGame(Sub *sub, Diver divers[], Shot shots[], int firing, int *score, 
				int *playing, int *lives, int *extra_life, int *difficulty_level,
				int *divers_rescued, int *next_oxygen_reward);

/* Entrada do teclado */
void handleKeyDown(int keycode, Sub *sub, int *space_held);
void handleKeyUp(int keycode, Sub *sub, int *space_held);

/* Recorde e tela final */
int loadRecord(void);
int updateRecord(int score, int *record);
void drawEndScreen(int score, int record, int bateu_record);

/* Progressao de dificuldade */
void updateDifficulty(int score, int *difficulty_level);
float getEnemySpeedMultiplier(int difficulty_level);
int getEnemySpawnChance(int difficulty_level);

/* Sistema de Recompensas */
void checkExtraLifeReward(int score, int *lives, int *extra_life);
void checkOxygenReward(int divers_rescued, Sub *sub, int *next_oxygen_reward);



/**
 * @brief Gera um numero inteiro aleatorio entre um valor maximo e um valor minimo
 */
int randInt(int min, int max) {
    return min + rand() % (max - min + 1);
}

/**
 * @brief Retorna 1 se a posição y estiver na superfície ou acima, e 0 caso contrário.
 */
int isAboveSea(float pos_y) {
    return pos_y <= SEA_LEVEL;
}

/**
 * @brief Verifica se o objeto ultrapassou completamente os limites laterais da tela.
 */
int isObjectOutOfBounds(Diver *d) {
    if (d->dir_x > 0 && d->x > SCREEN_W + 50) {
        return 1;
    } else if (d->dir_x < 0 && d->x < -50) {
        return 1; 
    }
    return 0;
}

/**
 * @brief Verifica se ocorreu colisao entre dois retangulos alinhados aos eixos.
 */
int rectCollision(float a_left, float a_top, float a_right, float a_bottom,
                  float b_left, float b_top, float b_right, float b_bottom) {
	if (a_right < b_left || a_left > b_right || a_bottom < b_top || a_top > b_bottom) {
		return 0;
	}
	return 1;
}



/**
 * @brief Inicializa o nivel da superficie, as cores e a fonte global.
 *
 * Define SEA_LEVEL como um sexto da altura da tela, define as cores
 * SEA_COLOR e SKY_COLOR e carrega a fonte "arial.ttf" no tamanho 32.
 */
void initGlobalVars() {
	SEA_LEVEL = SCREEN_H/6;
	SEA_COLOR = al_map_rgb(0,0,155);
	SKY_COLOR = al_map_rgb(10,10,10);
	size_32 = al_load_font("arial.ttf", 32, 1);   
}

/**
 * @brief Inicializa os atributos do sistema de armas.
 */
void initWeapon(Weapon *weapon) {
	weapon->fire_cooldown = 0;
	weapon->ammo = MAX_AMMO;
	weapon->ammo_recharge = 0;
}

/**
 * @brief Inicializa posicao, velocidade, direcoes, oxigenio e cor do submarino.
 */
void initSub(Sub *sub) {
	sub->x = 0;
	sub->y = SEA_LEVEL - SUB_HEIGHT/2;
	sub->vel = SUB_VEL_ABOVE;
	sub->dir_x = 0;
	sub->dir_y = 0;
	sub->facing_dir = 1;
	initWeapon(&sub->weapon);
	sub->oxygen = MAX_OXYGEN;
	sub->invulnerability = 0;
	sub->color = al_map_rgb(230, 230, 0);
}

/**
 * @brief Inicializa um unico objeto do oceano.
 */
void initDiver(Diver *diver, int difficulty_level) {
	diver->dir_x = randInt(0, 1) ? 1 : -1;

	if(diver->dir_x == 1) {
		diver->x = -30;
	} else {
		diver->x = SCREEN_W + 30;
	}
	
	// Surgimento dos objetos no mar com margem de seguranca superior e inferior
	int min_y = SEA_LEVEL + 20;
	int max_y = SCREEN_H - 15;

	diver->y = randInt(min_y, max_y);
	diver->base_vel = (float) randInt(1, 5);
	diver->vel = diver->base_vel * getEnemySpeedMultiplier(difficulty_level);

	diver->foe = randInt(1, 100) <= getEnemySpawnChance(difficulty_level);
	diver->color = diver->foe ? al_map_rgb(255,0,0) : al_map_rgb(255,255,255);
}

/**
 * @brief Inicializa todos os tiros do vetor como inativos.
 */
void initShots(Shot shots[]) {
	for (int i = 0; i < MAX_SHOTS; i++) {
		shots[i].active = 0;
		shots[i].x = 0;
		shots[i].y = 0;
		shots[i].vel = SHOT_VEL;
		shots[i].dir_x = 1;
		shots[i].color = al_map_rgb(255, 255, 100);
	}
}


/**
 * @brief Atualiza a velocidade do submarino dependendo da sua profundidade.
 */
void updateSpeed(Sub *s) {
	// Calcula centro do submarino em y
    float center_y = s->y + SUB_HEIGHT / 2.0;

    if (isAboveSea(center_y)) {
        s->vel = SUB_VEL_ABOVE;
        return;
    }

    float p = (center_y - SEA_LEVEL) / ((SCREEN_H - SUB_HEIGHT / 2.0) - SEA_LEVEL);

    s->vel = SUB_VEL_SHALLOW - p * (SUB_VEL_SHALLOW - SUB_VEL_SEA);
}

/**
 * @brief Restringe a posição do submarino aos limites da tela.
 */
void screenLimit(Sub *s) {
    if (s->x < 0) {
        s->x = 0;
    } else if (s->x > SCREEN_W - SUB_WIDTH) {
        s->x = SCREEN_W - SUB_WIDTH;
    }

	if (s->y < SEA_LEVEL - SUB_HEIGHT) {
        s->y = SEA_LEVEL - SUB_HEIGHT; // Impede o submarino de voar
    } else if (s->y > SCREEN_H - SUB_HEIGHT) {
        s->y = SCREEN_H - SUB_HEIGHT;
    }
}

/**
 * @brief Atualiza a posicao do submarino de acordo com o teclado.
 */
void updateSub(Sub *s) {
	updateSpeed(s);

	s->x += s->dir_x * s->vel;
	s->y += s->dir_y * s->vel;

	screenLimit(s);
}

/**
 * @brief Atualiza a direcao de apontamento e o temporizador de disparo do submarino.
 */
void updateSubCombatState(Sub *s) {
	if (s->dir_x != 0) {
		s->facing_dir = s->dir_x;
	}

	if (s->weapon.fire_cooldown > 0) {
		s->weapon.fire_cooldown--;
	}
}

/**
 * @brief Desloca um unico objeto horizontalmente.
 */
void updateDiver(Diver *diver, int difficulty_level) {
	diver->vel = diver->base_vel * getEnemySpeedMultiplier(difficulty_level);
	diver->x += diver->dir_x * diver->vel;

	if(isObjectOutOfBounds(diver)) {
		initDiver(diver, difficulty_level);
	}
}


/**
 * @brief Verifica se ocorreu colisao entre um submarino e um objeto
 */
int colisionDetected(Sub s, Diver d) {
    // Limites do Submarino
    float sub_left = s.x;
    float sub_right = s.x + SUB_WIDTH;
    float sub_top = s.y;
    float sub_bottom = s.y + SUB_HEIGHT;

    // Diferencia o objeto
    if (d.foe) {
        // Inimigo (Retângulo)
        float obj_left = d.x;
        float obj_right = d.x + FOE_WIDTH;
        float obj_top = d.y - FOE_HEIGTH / 2;
        float obj_bottom = d.y + FOE_HEIGTH / 2;

        return rectCollision(sub_left, sub_top, sub_right, sub_bottom, obj_left, obj_top, obj_right, obj_bottom);
    } else {
        // Mergulhador (Círculo)
        float radius = 10.0;
        float closest_x = d.x;

        if (closest_x < sub_left) 
			closest_x = sub_left;
        else if (closest_x > sub_right) 
			closest_x = sub_right;

        float closest_y = d.y;
		
        if (closest_y < sub_top) 
			closest_y = sub_top;
        else if (closest_y > sub_bottom) 
			closest_y = sub_bottom;

        float dx = d.x - closest_x;
        float dy = d.y - closest_y;

        return (dx * dx + dy * dy) <= (radius * radius);
    }
}


/**
 * @brief Dispara um torpedo se o submarino estiver submerso, tiver municao,
 * nao estiver em cooldown e houver slot livre na tela.
 */
void fireShot(Shot shots[], Sub *sub) {
	// Nao permite disparar na superficie, sem municao ou durante o cooldown
	if (isAboveSea(sub->y + (SUB_HEIGHT / 2.0)) || sub->weapon.ammo <= 0 || sub->weapon.fire_cooldown > 0) {
		return;
	}

	for (int i = 0; i < MAX_SHOTS; i++) {
		if (!shots[i].active) {
			shots[i].active = 1;
			shots[i].dir_x = sub->facing_dir;
			shots[i].vel = SHOT_VEL;
			shots[i].y = sub->y + (SUB_HEIGHT / 2.0) - (SHOT_HEIGHT / 2.0);
			shots[i].color = al_map_rgb(255, 255, 100);

			if (shots[i].dir_x > 0) {
				shots[i].x = sub->x + SUB_WIDTH;
			} else {
				shots[i].x = sub->x - SHOT_WIDTH;
			}

			sub->weapon.ammo--;
			sub->weapon.fire_cooldown = SHOT_COOLDOWN_FRAMES;
			break;
		}
	}
}

/**
 * @brief Move os tiros ativos e desativa aqueles que saem da tela.
 */
void updateShotMovement(Shot shots[]) {
	for (int i = 0; i < MAX_SHOTS; i++) {
		if (!shots[i].active) {
			continue;
		}

		shots[i].x += shots[i].dir_x * shots[i].vel;

		if (shots[i].x + SHOT_WIDTH < 0 || shots[i].x > SCREEN_W) {
			shots[i].active = 0;
		}
	}
}

/**
 * @brief Verifica colisoes entre tiros ativos e inimigos visiveis na tela.
 */
void checkShotCollisions(Shot shots[], Diver divers[], int *score, int *difficulty_level) {
	for (int i = 0; i < MAX_SHOTS; i++) {
		if (!shots[i].active) {
			continue;
		}

		float s_left = shots[i].x;
		float s_right = shots[i].x + SHOT_WIDTH;
		float s_top = shots[i].y;
		float s_bottom = shots[i].y + SHOT_HEIGHT;

		for (int j = 0; j < NUM_DIVERS; j++) {
			if (divers[j].foe == 1) {
				float f_left = divers[j].x;
				float f_right = divers[j].x + FOE_WIDTH;
				float f_top = divers[j].y - FOE_HEIGTH / 2;
				float f_bottom = divers[j].y + FOE_HEIGTH / 2;

				// So permite atingir inimigos que ja entraram na area visivel
				if (f_right < 0 || f_left > SCREEN_W) {
					continue;
				}

				if (rectCollision(s_left, s_top, s_right, s_bottom,f_left, f_top, f_right, f_bottom)) {
					shots[i].active = 0;
					(*score)++;
					updateDifficulty(*score, difficulty_level);
					initDiver(&divers[j], *difficulty_level);
					break;
				}
			}
		}
	}
}

/**
 * @brief Atualiza movimento, limites laterais e colisoes de todos os tiros.
 */
void updateShots(Shot shots[], Diver divers[], int *score, int *difficulty_level) {
	updateShotMovement(shots);
	checkShotCollisions(shots, divers, score, difficulty_level);
}


/**
 * @brief Atualiza o oxigenio do submarino conforme sua posicao.
 */
void updateOxygen(Sub *s) {
    if (isAboveSea(s->y + (SUB_HEIGHT / 2))) {
        // Reabastece oxigenio gradualmente enquanto estiver na superficie.
        s->oxygen += OXYGEN_RECHARGE / FPS;

        if (s->oxygen > MAX_OXYGEN) {
            s->oxygen = MAX_OXYGEN;
        }
    } else {
        // Consome oxigenio gradualmente enquanto estiver submerso.
        s->oxygen -= OXYGEN_CONSUMPTION / FPS;
        if (s->oxygen < 0.0) {
            s->oxygen = 0.0;
        }
    }
}

/**
 * @brief Recarrega uma unidade de municao a cada dois segundos na superficie.
 *        Se o submarino mergulhar, o progresso parcial da recarga e descartado.
 */
void updateAmmo(Sub *s) {
    if (!isAboveSea(s->y + (SUB_HEIGHT / 2.0))) {
        s->weapon.ammo_recharge = 0;
        return;
    }

    if (s->weapon.ammo >= MAX_AMMO) {
        s->weapon.ammo = MAX_AMMO;
        s->weapon.ammo_recharge = 0;
        return;
    }

    s->weapon.ammo_recharge++;

    if (s->weapon.ammo_recharge >= AMMO_RECHARGE_FRAMES) {
        s->weapon.ammo++;
        s->weapon.ammo_recharge = 0;
    }
}

void updateDifficulty(int score, int *difficulty_level) {
	if(score >= 45) {
		*difficulty_level = 4;
	} else if(score >= 30) {
		*difficulty_level = 3;
	} else if(score >= 15) {
		*difficulty_level = 2;
	} else {
		*difficulty_level = 1;
	}
}

float getEnemySpeedMultiplier(int difficulty_level) {
	switch(difficulty_level) {
		case 2: 
			return 1.1;
		case 3: 
			return 1.2;
		case 4: 
			return 1.3;
		default: 
			return 1.0;
	}
}

int getEnemySpawnChance(int difficulty_level) {
	switch(difficulty_level) {
		case 2: return 55;
		case 3: return 60;
		case 4: return 65;
		default: return 50;
	}
}

void checkExtraLifeReward(int score, int *lives, int *extra_life) {
	if(score >= (*extra_life)) {
		if((*lives) < 5) {
			(*lives)++;
		}

		(*extra_life) += 15;
	}
}

/**
 * @brief Concede +25% do oxigenio maximo a cada 5 mergulhadores resgatados,
 *        sem ultrapassar o limite maximo de oxigenio.
 */
void checkOxygenReward(int divers_rescued, Sub *sub, int *next_oxygen_reward) {
	while (divers_rescued >= (*next_oxygen_reward)) {
		sub->oxygen += 0.25 * MAX_OXYGEN;
		if (sub->oxygen > MAX_OXYGEN) {
			sub->oxygen = (float)MAX_OXYGEN;
		}
		(*next_oxygen_reward) += 5;
	}
}


/**
 * @brief Desenha o fundo azul, a faixa superior cinza e os indicadores da partida.
 * @param sub Estado atual do submarino para exibir oxigenio e municao.
 */
void drawScenario(Sub sub) {
    al_clear_to_color(SEA_COLOR);   
    al_draw_filled_rectangle(0, 0, SCREEN_W, SEA_LEVEL, al_map_rgb(70, 70, 70)); 

    char text_score[14];
    sprintf(text_score, "%d", SCORE);
    al_draw_text(size_32, al_map_rgb(0, 200, 0), 10, 10, 0, text_score);

	char text_lives[14];
	ALLEGRO_COLOR cor_vidas = (LIVES <= 1) ? al_map_rgb(255, 90, 90) : al_map_rgb(255, 255, 255);
	snprintf(text_lives, sizeof(text_lives), "LIVES: %d", LIVES);
	al_draw_text(size_32, cor_vidas, 240, 10, 0, text_lives);

	char text_ammo[16];
	ALLEGRO_COLOR cor_municao = (sub.weapon.ammo == 0) ? al_map_rgb(255, 90, 90) : al_map_rgb(255, 230, 100);
	snprintf(text_ammo, sizeof(text_ammo), "AMMO: %d/%d", sub.weapon.ammo, MAX_AMMO);
	al_draw_text(size_32, cor_municao, 450, 10, 0, text_ammo);

    // Dimensoes da barra de oxigenio
    float bar_x = 700.0;
    float bar_y = 18.0;
    float bar_w = 220.0;
    float bar_h = 22.0;

    float ratio = sub.oxygen / MAX_OXYGEN;

    al_draw_filled_rectangle(bar_x, bar_y, bar_x + bar_w, bar_y + bar_h, al_map_rgb(30, 30, 30));
    al_draw_filled_rectangle(bar_x, bar_y, bar_x + bar_w * ratio, bar_y + bar_h, al_map_rgb(0, 180, 255));
    al_draw_rectangle(bar_x, bar_y, bar_x + bar_w, bar_y + bar_h, al_map_rgb(255, 255, 255), 1.25);
}

/**
 * @brief Desenha o submarino como um retangulo preenchido arredondado.
 */
void drawSub(Sub sub) {
	if (sub.invulnerability > 0 && (sub.invulnerability / 8) % 2 == 0) {
		return;
	}

	al_draw_filled_rounded_rectangle(sub.x, sub.y, sub.x+SUB_WIDTH, sub.y+SUB_HEIGHT, SUB_WIDTH/3, SUB_HEIGHT/3, sub.color);

}

/**
 * @brief Desenha o objeto como um circulo ou retangulo preenchido.
 */
void drawDiver(Diver diver) {
	if (!diver.foe) {
		al_draw_filled_circle(diver.x, diver.y, 10, diver.color);
	} else {
		al_draw_filled_rectangle(diver.x, 
			diver.y - FOE_HEIGTH / 2, 
            diver.x + FOE_WIDTH, 
            diver.y + FOE_HEIGTH / 2, diver.color
		);
	}

}

/**
 * @brief Desenha todos os tiros ativos na tela.
 */
void drawShots(Shot shots[]) {
	for (int i = 0; i < MAX_SHOTS; i++) {
		if (shots[i].active) {
			al_draw_filled_rectangle(
				shots[i].x,
				shots[i].y,
				shots[i].x + SHOT_WIDTH,
				shots[i].y + SHOT_HEIGHT,
				shots[i].color
			);
		}
	}
}

void drawGame(Sub sub, Diver divers[], Shot shots[]) {
	drawScenario(sub);
	drawSub(sub);
	drawShots(shots);
			
	for(int i = 0; i < NUM_DIVERS; i++) {
		drawDiver(divers[i]);
	}
}


void updateGame(Sub *sub, Diver divers[], Shot shots[], int firing, int *score, 
				int *playing, int *lives, int *extra_life, int *difficulty_level,
				int *divers_rescued, int *next_oxygen_reward) {
	updateSub(sub);
	updateSubCombatState(sub);
	updateOxygen(sub);

	// Encerra imediatamente a atualizacao quando o oxigenio acaba.
	// O quadro final ainda sera desenhado pela main() apos esta funcao retornar.
	if (sub->oxygen <= 0.0) {
		*playing = 0;
		return;
	}

	updateAmmo(sub);

	if (firing) {
		fireShot(shots, sub);
	}

	updateShots(shots, divers, score, difficulty_level);

	if(sub->invulnerability > 0) {
		sub->invulnerability--;
	}
	
	for(int i = 0; i < NUM_DIVERS; i++) {
		// Atualiza o objeto
		updateDiver(&divers[i], *difficulty_level);
		
		// Verifica se houve colisão com o submarino
		if(colisionDetected(*sub, divers[i])) {
			if(divers[i].foe == 1 && sub->invulnerability <= 0) {
				(*lives)--;
				sub->invulnerability = 120;
				initDiver(&divers[i], *difficulty_level);
			} 
			else if (divers[i].foe == 0) {
				(*score)++;
				(*divers_rescued)++;
				updateDifficulty(*score, difficulty_level);
				checkExtraLifeReward(*score, lives, extra_life);
				checkOxygenReward(*divers_rescued, sub, next_oxygen_reward);
				initDiver(&divers[i], *difficulty_level); // Reposiciona o mergulhador resgatado
			}
		}

		if((*lives) == 0) {
			*playing = 0;
			break;
		}
	}
}


/**
 * @brief Trata o pressionamento das teclas de movimento e disparo.
 * @param keycode Codigo da tecla pressionada.
 * @param sub Ponteiro para o submarino controlado pelo jogador.
 * @param space_held Indica se a tecla ESPACO permanece pressionada.
 */
void handleKeyDown(int keycode, Sub *sub, int *space_held) {
	switch(keycode) {
		// Tecla W: movimento para cima (no evento de pressionamento).
		case ALLEGRO_KEY_W:
			sub->dir_y--;
			break;

		case ALLEGRO_KEY_S:
			sub->dir_y++;
			break;

		case ALLEGRO_KEY_A:
			sub->dir_x--;
			break;

		case ALLEGRO_KEY_D:
			sub->dir_x++;
			break;

		case ALLEGRO_KEY_SPACE:
			*space_held = 1;
			break;
	}
}

/**
 * @brief Trata a liberacao das teclas de movimento e disparo.
 * @param keycode Codigo da tecla liberada.
 * @param sub Ponteiro para o submarino controlado pelo jogador.
 * @param space_held Indica se a tecla ESPACO permanece pressionada.
 */
void handleKeyUp(int keycode, Sub *sub, int *space_held) {
	switch(keycode) {
		// Tecla W: interrompe a contribuicao da tecla para o movimento.
		case ALLEGRO_KEY_W:
			sub->dir_y++;
			break;

		case ALLEGRO_KEY_S:
			sub->dir_y--;
			break;

		case ALLEGRO_KEY_A:
			sub->dir_x++;
			break;

		case ALLEGRO_KEY_D:
			sub->dir_x--;
			break;

		case ALLEGRO_KEY_SPACE:
			*space_held = 0;
			break;
	}
}


/**
 * @brief Le o recorde armazenado no arquivo de texto.
 */
int loadRecord(void) {
	int record = 0;
	FILE *arq = fopen("record.txt", "r");

	if (arq != NULL) {
		if (fscanf(arq, "%d", &record) != 1) {
			record = 0;
		}
		fclose(arq);
	}

	return record;
}

/**
 * @brief Compara a pontuacao atual com o recorde e atualiza o arquivo quando necessario.
 */
int updateRecord(int score, int *record) {
	int bateu_record = 0;

	if (score > *record) {
		bateu_record = 1;
		*record = score;

		FILE *arq = fopen("record.txt", "w");
		if (arq == NULL) {
			perror("ERRO! Falha ao escrever no arquivo");
		} else {
			fprintf(arq, "%d", *record);
			fclose(arq);
		}
	}

	return bateu_record;
}

/**
 * @brief Desenha e apresenta a tela final da partida.
 */
void drawEndScreen(int score, int record, int bateu_record) {
	char linha_principal[50];
	char linha_secundaria[50];

	al_clear_to_color(al_map_rgb(230, 240, 250));

	if (bateu_record) {
		snprintf(linha_principal, sizeof(linha_principal), "NEW RECORD!");
		snprintf(linha_secundaria, sizeof(linha_secundaria), "Score: %d", score);
	} else {
		snprintf(linha_principal, sizeof(linha_principal), "Score: %d", score);
		snprintf(linha_secundaria, sizeof(linha_secundaria), "Record: %d", record);
	}

	al_draw_text(size_32, al_map_rgb(200, 0, 30), SCREEN_W / 3, SCREEN_H / 2 - 25, 0, linha_principal);
	al_draw_text(size_32, al_map_rgb(40, 40, 40), SCREEN_W / 3, SCREEN_H / 2 + 20, 0, linha_secundaria);

	// Apresenta a tela final na janela.
	al_flip_display();
	al_rest(3);
}



/**
 * @brief Inicializa a Allegro e executa o laco principal do jogo.
 *
 * Inicializa os modulos graficos, o temporizador, a janela, o teclado
 * e a fila de eventos. Cria um Sub e os objetos do oceano. A cada evento
 * do timer, desenha o cenario, atualiza as posicoes e apresenta o quadro.
 * As teclas W, A, S e D controlam a direcao; SPACE dispara torpedos;
 * fechar a janela encerra o laco. Ao terminar, apresenta a tela final.
 *
 * @param argc Quantidade de argumentos de linha de comando (nao usada).
 * @param argv Vetor de argumentos de linha de comando (nao usada).
 * @return 0 em caso de encerramento normal, ou -1 em determinadas
 *         falhas de inicializacao.
 */
int main(int argc, char **argv) {
	srand(time(NULL));

	int i;

	ALLEGRO_DISPLAY *display = NULL;
	ALLEGRO_EVENT_QUEUE *event_queue = NULL;
	ALLEGRO_TIMER *timer = NULL;

	// ----------------------- Rotinas de inicializacao -----------------------

	// Inicializa a biblioteca Allegro.
	if(!al_init()) {
		fprintf(stderr, "failed to initialize allegro!\n");
		return -1;
	}

	// Inicializa o modulo de primitivas graficas da Allegro.
	if(!al_init_primitives_addon()) {
		fprintf(stderr, "failed to initialize primitives!\n");
		return -1;
	}

	// Inicializa o modulo de carregamento de imagens (ainda nao utilizado).
	if(!al_init_image_addon()) {
		fprintf(stderr, "failed to initialize image module!\n");
		return -1;
	}

	// Cria um temporizador que gera eventos a cada 1.0/FPS segundos.
	timer = al_create_timer(1.0 / FPS);
	if(!timer) {
		fprintf(stderr, "failed to create timer!\n");
		return -1;
	}

	// Cria uma janela de SCREEN_W por SCREEN_H pixels.
	display = al_create_display(SCREEN_W, SCREEN_H);
	if(!display) {
		fprintf(stderr, "failed to create display!\n");
		al_destroy_timer(timer);
		return -1;
	}

	// Habilita a entrada por teclado.
	if(!al_install_keyboard()) {
		fprintf(stderr, "failed to install keyboard!\n");
		return -1;
	}

	// Inicializa o modulo de fontes da Allegro.
	al_init_font_addon();

	// Inicializa o modulo que permite carregar fontes TrueType (TTF).
	if(!al_init_ttf_addon()) {
		fprintf(stderr, "failed to load tff font module!\n");
		return -1;
	}

	// Carrega uma fonte local de tamanho 32 para uso na interface e na tela final.
	initGlobalVars();
	if(size_32 == NULL) {
		fprintf(stderr, "font file does not exist or cannot be accessed!\n");
	}

	// Cria a fila de eventos utilizada pelo laco principal.
	event_queue = al_create_event_queue();
	if(!event_queue) {
		fprintf(stderr, "failed to create event_queue!\n");
		al_destroy_display(display);
		return -1;
	}

	// Registra eventos da janela (por exemplo, o clique no botao de fechar).
	al_register_event_source(event_queue, al_get_display_event_source(display));
	// Registra os eventos produzidos pelo temporizador.
	al_register_event_source(event_queue, al_get_timer_event_source(timer));
	// Registra eventos de pressionamento e liberacao de teclas.
	al_register_event_source(event_queue, al_get_keyboard_event_source());

	// Inicializa as estruturas utilizadas durante a partida.
	Sub sub;
	initSub(&sub);

	int difficulty_level = 1;

	Diver diver[NUM_DIVERS];
	for(i = 0; i < NUM_DIVERS; i++) {
		initDiver(&diver[i], difficulty_level);
	}

	Shot shots[MAX_SHOTS];
	initShots(shots);

	int space_held = 0;

	// Inicia a emissao de eventos periodicos pelo temporizador.
	al_start_timer(timer);

	int playing = 1;
	
	int extra_life = 15;
	int divers_rescued = 0;
	int next_oxygen_reward = 5;

	while(playing) {
		ALLEGRO_EVENT ev;
		// Aguarda o proximo evento e armazena seus dados em ev.
		al_wait_for_event(event_queue, &ev);

		// A cada evento do temporizador, atualiza e desenha um quadro.
		if(ev.type == ALLEGRO_EVENT_TIMER) {
			updateGame(&sub, diver, shots, space_held, &SCORE, &playing, &LIVES,
			           &extra_life, &difficulty_level, &divers_rescued, &next_oxygen_reward);
			drawGame(sub, diver, shots);

			// Apresenta na janela o quadro que acabou de ser desenhado.
			al_flip_display();

			// Se o jogo terminou por colisao ou oxigenio, mostra a situacao final por 2 segundos.
			if (!playing) {
				al_rest(2);
			}
		}
		// Fecha a partida caso a janela seja encerrada.
		else if(ev.type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
			playing = 0;
		}
		// Trata o pressionamento de teclas.
		else if(ev.type == ALLEGRO_EVENT_KEY_DOWN) {
			handleKeyDown(ev.keyboard.keycode, &sub, &space_held);
		}
		// Trata a liberacao de teclas.
		else if(ev.type == ALLEGRO_EVENT_KEY_UP) {
			handleKeyUp(ev.keyboard.keycode, &sub, &space_held);
		}
	} // Fim do laco principal.

	// Atualiza o recorde e apresenta a tela final.
	int record = loadRecord();
	int bateu_record = updateRecord(SCORE, &record);
	drawEndScreen(SCORE, record, bateu_record);

	// Libera os recursos utilizados pelo jogo.
	if (size_32) {
		al_destroy_font(size_32);
	}
	al_destroy_timer(timer);
	al_destroy_event_queue(event_queue);
	al_destroy_display(display);

	return 0;
}