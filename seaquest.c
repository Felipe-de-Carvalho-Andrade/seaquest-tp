#include <stdio.h>
#include <stdlib.h>
#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_ttf.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_image.h>
#include <allegro5/allegro_audio.h>
#include <allegro5/allegro_acodec.h>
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
	Weapon weapon;
} Sub;

typedef struct Diver {
	float x,y;
	int dir_x;
	float base_vel;
	int foe;
} Diver;

typedef struct Shot {
	float x, y;
	float vel;
	int dir_x;
	int active;
} Shot;

typedef struct Explosion {
	float x, y;        
	float size;        
	int timer;        
	int active;
} Explosion;

typedef struct Boss {
	int active;
	float x, y;        // Centro do chefe na tela.
	float base_y;      // Altura em torno da qual o chefe oscila.
	float phase;       // Fase do movimento senoidal vertical.
	int dir_x;
	int hp;            // Vida restante do chefe.
	int hit_flash;     // Quadros restantes do efeito visual de dano.
	int next_score;    // Pontuacao necessaria para o proximo chefe aparecer.
} Boss;



/* Frequencia de atualizacao do jogo, em quadros por segundo.
 * As velocidades das estruturas sao medidas em pixels por quadro. */
const float FPS = 60;

/* Dimensoes da janela. */
const int SCREEN_W = 960;
const int SCREEN_H = 540;

/* Configuracoes do submarino */
/* Dimensoes de desenho e colisao dos sprites (pixels na tela). */
const int SUB_HEIGHT = 60;
const int SUB_WIDTH = 100;
const float SUB_VEL_ABOVE = 5;
const float SUB_VEL_SHALLOW = 2.7;
const float SUB_VEL_SEA = 0.5;

/* Configuracoes dos mergulhadores */
#define NUM_DIVERS 12
const int DIVER_WIDTH = 56;
const int DIVER_HEIGHT = 30;

/* Dimensoes do sprite do torpedo inimigo. */
const int FOE_WIDTH = 54;
const int FOE_HEIGTH = 24;

/* Configuracoes do sistema de armas */
#define MAX_SHOTS 2

const int SHOT_WIDTH = 40;
const int SHOT_HEIGHT = 16;
const int HEART_WIDTH = 30;
const int HEART_HEIGHT = 27;
const int HEART_GAP = 6;
const int HUD_HEIGHT = 64;
const float SHOT_VEL = 6.0;
const int SHOT_COOLDOWN_FRAMES = 60;
const int AMMO_RECHARGE_FRAMES = 120; // 2 segundos a 60 FPS.
const int MAX_AMMO = 4;

/* Configuracoes de oxigenio */
const int MAX_OXYGEN = 12;
const float OXYGEN_CONSUMPTION = 1.0;
const float OXYGEN_RECHARGE = 2.0;

/* Configuracoes das explosoes */
#define MAX_EXPLOSIONS 8
const int EXPLOSION_FRAMES = 30;

/* Configuracoes do chefe */
const int BOSS_WIDTH = 150;
const int BOSS_HEIGHT = 80;
const int BOSS_MAX_HP = 3;
const int BOSS_SCORE_INTERVAL = 20; 
const int BOSS_REWARD = 5;
const int BOSS_AMPLITUDE = 50;      // Oscilacao vertical
const int BOSS_HIT_FLASH_FRAMES = 6;
const float BOSS_VEL = 2.0;
const float BOSS_PHASE_STEP = 0.04;


/* Altura da faixa superior da tela e pontuacao corrente. */
int SEA_LEVEL;
int SCORE = 0;
int LIVES = 3;

/* Configuracoes Globais */
ALLEGRO_FONT *size_32;

/* Imagens */
ALLEGRO_BITMAP *background_bitmap = NULL;
ALLEGRO_BITMAP *sub_bitmap = NULL;
ALLEGRO_BITMAP *diver_bitmap = NULL;
ALLEGRO_BITMAP *foe_bitmap = NULL;
ALLEGRO_BITMAP *boss_bitmap = NULL;
ALLEGRO_BITMAP *fire_bitmap = NULL;
ALLEGRO_BITMAP *heart_bitmap = NULL;

/* Sons */
int AUDIO_ENABLED = 0;
ALLEGRO_SAMPLE *snd_shot = NULL;
ALLEGRO_SAMPLE *snd_rescue = NULL;
ALLEGRO_SAMPLE *snd_explosion = NULL;
ALLEGRO_SAMPLE *snd_gameover = NULL;
ALLEGRO_SAMPLE *snd_boss = NULL;
ALLEGRO_SAMPLE *snd_music = NULL;


/* Inicializacao */
void initGlobalVars(void);
int initAssets(void);
void destroyAssets(void);
void initWeapon(Weapon *weapon);
void initSub(Sub *sub);
void initDiver(Diver *diver, int difficulty_level);
void initShots(Shot shots[]);
void initExplosions(Explosion explosions[]);
void initBoss(Boss *boss);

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
void checkShotCollisions(Shot shots[], Diver divers[], Boss *boss, Explosion explosions[],
						 int *score, int *difficulty_level);
void updateShots(Shot shots[], Diver divers[], Boss *boss, Explosion explosions[],
				 int *score, int *difficulty_level);

/* Gerenciamento de recursos */
void updateOxygen(Sub *s);
void updateAmmo(Sub *s);

/* Desenho */
void drawScenario(Sub sub);
void drawSub(Sub sub);
void drawDiver(Diver diver);
void drawShots(Shot shots[]);
void drawGame(Sub sub, Diver divers[], Shot shots[], Boss boss, Explosion explosions[]);

/* Atualizacao geral da partida */
void updateGame(Sub *sub, Diver divers[], Shot shots[], Boss *boss, Explosion explosions[],
				int firing, int *score, int *playing, int *lives, int *extra_life,
				int *difficulty_level, int *divers_rescued, int *oxygen_reward);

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
void checkOxygenReward(int divers_rescued, Sub *sub, int *oxygen_reward);
/* Sons */
void playSound(ALLEGRO_SAMPLE *sample);
void playMusic(ALLEGRO_SAMPLE *sample);

/* Explosoes */
void startExplosion(Explosion explosions[], float x, float y, float size);
void updateExplosions(Explosion explosions[]);
void drawExplosions(Explosion explosions[]);

/* Chefe */
void spawnBoss(Boss *boss);
void updateBoss(Boss *boss, int score);
int bossCollision(Sub s, Boss b);
void drawBoss(Boss boss);

/* Animacao final */
void playEndAnimation(Sub sub, Diver divers[], Shot shots[], Boss boss, Explosion explosions[]);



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
	int width = (d->foe ? FOE_WIDTH : DIVER_WIDTH) / 2.0;

	if (d->dir_x > 0 && d->x - width > SCREEN_W) {
		return 1;
	}
	if (d->dir_x < 0 && d->x + width < 0) {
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
 */
void initGlobalVars() {
	/* Linha d'agua aproximada do background fornecido. */
	SEA_LEVEL = (int)(SCREEN_H * 0.24f);
	size_32 = al_load_font("assets/fonts/arial.ttf", 32, 1);
}

/**
 * @brief Carrega todos os recursos visuais da pasta assets.
 */
int initAssets(void) {
	background_bitmap = al_load_bitmap("assets/images/background.jpg");
	sub_bitmap = al_load_bitmap("assets/images/sub.png");
	diver_bitmap = al_load_bitmap("assets/images/diver.png");
	foe_bitmap = al_load_bitmap("assets/images/foe.png");
	boss_bitmap = al_load_bitmap("assets/images/boss.png");
	fire_bitmap = al_load_bitmap("assets/images/fire.png");
	heart_bitmap = al_load_bitmap("assets/images/heart.png");

	if (!background_bitmap || !sub_bitmap || !diver_bitmap ||
		!foe_bitmap || !boss_bitmap || !fire_bitmap || !heart_bitmap) {
		fprintf(stderr, "Erro ao carregar uma ou mais imagens da pasta assets.\n");
		destroyAssets();
		return 0;
	}

	if (AUDIO_ENABLED) {
		snd_shot = al_load_sample("assets/sounds/shot.wav");
		snd_rescue = al_load_sample("assets/sounds/rescue.wav");
		snd_explosion = al_load_sample("assets/sounds/explosion.wav");
		snd_gameover = al_load_sample("assets/sounds/gameover.wav");
		snd_boss = al_load_sample("assets/sounds/boss.wav");
		snd_music = al_load_sample("assets/sounds/music.wav");
	}
	return 1;
}

/**
 * @brief Libera todos os bitmaps carregados por initAssets().
 */
void destroyAssets(void) {
	if (background_bitmap) al_destroy_bitmap(background_bitmap);
	if (sub_bitmap) al_destroy_bitmap(sub_bitmap);
	if (diver_bitmap) al_destroy_bitmap(diver_bitmap);
	if (foe_bitmap) al_destroy_bitmap(foe_bitmap);
	if (boss_bitmap) al_destroy_bitmap(boss_bitmap);
	if (fire_bitmap) al_destroy_bitmap(fire_bitmap);
	if (heart_bitmap) al_destroy_bitmap(heart_bitmap);
	if (snd_shot) al_destroy_sample(snd_shot);
	if (snd_rescue) al_destroy_sample(snd_rescue);
	if (snd_explosion) al_destroy_sample(snd_explosion);
	if (snd_gameover) al_destroy_sample(snd_gameover);
	if (snd_boss) al_destroy_sample(snd_boss);
	if (snd_music) al_destroy_sample(snd_music);

	background_bitmap = NULL;
	sub_bitmap = NULL;
	diver_bitmap = NULL;
	foe_bitmap = NULL;
	boss_bitmap = NULL;
	fire_bitmap = NULL;
	heart_bitmap = NULL;
	snd_shot = NULL;
	snd_rescue = NULL;
	snd_explosion = NULL;
	snd_gameover = NULL;
	snd_boss = NULL;
	snd_music = NULL;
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
	sub->x = 20;
	sub->y = SEA_LEVEL - SUB_HEIGHT/2;
	sub->vel = SUB_VEL_ABOVE;
	sub->dir_x = 0;
	sub->dir_y = 0;
	sub->facing_dir = 1;
	initWeapon(&sub->weapon);
	sub->oxygen = MAX_OXYGEN;
	sub->invulnerability = 0;
}

/**
 * @brief Inicializa um unico objeto do oceano.
 */
void initDiver(Diver *diver, int difficulty_level) {
	diver->foe = randInt(1, 100) <= getEnemySpawnChance(difficulty_level);
	diver->dir_x = randInt(0, 1) ? 1 : -1;

	int width = diver->foe ? FOE_WIDTH : DIVER_WIDTH;
	int height = diver->foe ? FOE_HEIGTH : DIVER_HEIGHT;

	if (diver->dir_x > 0) {
		diver->x = -width / 2.0;
	} else {
		diver->x = SCREEN_W + width / 2.0;
	}

	int min_y = SEA_LEVEL + height / 2 + 12;
	int max_y = SCREEN_H - height / 2 - 8;

	diver->y = (float)randInt(min_y, max_y);

	diver->base_vel = (float)randInt(1, 5);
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
 * @brief Atualiza a posicao do submarino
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
	float vel = diver->base_vel * getEnemySpeedMultiplier(difficulty_level);
	diver->x += diver->dir_x * vel;

	if(isObjectOutOfBounds(diver)) {
		initDiver(diver, difficulty_level);
	}
}


/**
 * @brief Verifica se ocorreu colisao entre um submarino e um objeto
 */
int colisionDetected(Sub s, Diver d) {
	float sub_left = s.x;
	float sub_right = s.x + SUB_WIDTH;
	float sub_top = s.y;
	float sub_bottom = s.y + SUB_HEIGHT;

	int object_width = d.foe ? FOE_WIDTH : DIVER_WIDTH;
	int object_height = d.foe ? FOE_HEIGTH : DIVER_HEIGHT;

	float object_left = d.x - object_width / 2.0;
	float object_right = d.x + object_width / 2.0;
	float object_top = d.y - object_height / 2.0;
	float object_bottom = d.y + object_height / 2.0;

	return rectCollision(sub_left, sub_top, sub_right, sub_bottom,
	                    object_left, object_top, object_right, object_bottom);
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

			if (shots[i].dir_x > 0) {
				shots[i].x = sub->x + SUB_WIDTH;
			} else {
				shots[i].x = sub->x - SHOT_WIDTH;
			}

			sub->weapon.ammo--;
			sub->weapon.fire_cooldown = SHOT_COOLDOWN_FRAMES;
			playSound(snd_shot);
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
void checkShotCollisions(Shot shots[], Diver divers[], Boss *boss, Explosion explosions[],
						 int *score, int *difficulty_level) {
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
				float f_left = divers[j].x - FOE_WIDTH / 2.0;
				float f_right = divers[j].x + FOE_WIDTH / 2.0;
				float f_top = divers[j].y - FOE_HEIGTH / 2.0;
				float f_bottom = divers[j].y + FOE_HEIGTH / 2.0;

				// So permite atingir inimigos que ja entraram na area visivel
				if (f_right < 0 || f_left > SCREEN_W) {
					continue;
				}

				if (rectCollision(s_left, s_top, s_right, s_bottom, f_left, f_top, f_right, f_bottom)) {
					shots[i].active = 0;
					(*score)++;
					updateDifficulty(*score, difficulty_level);
					startExplosion(explosions, divers[j].x, divers[j].y, 40);
					initDiver(&divers[j], *difficulty_level);
					break;
				}
			}
		}

		if (shots[i].active && boss->active) {
			float b_left = boss->x - BOSS_WIDTH / 2.0;
			float b_right = boss->x + BOSS_WIDTH / 2.0;
			float b_top = boss->y - BOSS_HEIGHT / 2.0;
			float b_bottom = boss->y + BOSS_HEIGHT / 2.0;

			if (b_right < 0 || b_left > SCREEN_W) {
				continue;
			}

			if (rectCollision(s_left, s_top, s_right, s_bottom, b_left, b_top, b_right, b_bottom)) {
				shots[i].active = 0;
				boss->hp--;
				boss->hit_flash = BOSS_HIT_FLASH_FRAMES;

				if (boss->hp <= 0) {
					boss->active = 0;
					*score += BOSS_REWARD;
					boss->next_score = *score + BOSS_SCORE_INTERVAL;
					updateDifficulty(*score, difficulty_level);
					startExplosion(explosions, boss->x, boss->y, 110);
				} else {
					float hit_x = (shots[i].dir_x > 0) ? s_right : s_left;
					startExplosion(explosions, hit_x, s_top + SHOT_HEIGHT / 2.0, 25);
				}
			}
		}
	}
}

/**
 * @brief Atualiza movimento, limites laterais e colisoes de todos os tiros.
 */
void updateShots(Shot shots[], Diver divers[], Boss *boss, Explosion explosions[],
				 int *score, int *difficulty_level) {
	updateShotMovement(shots);
	checkShotCollisions(shots, divers, boss, explosions, score, difficulty_level);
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
		case 2:
			return 55;
		case 3:
			return 60;
		case 4:
			return 65;
		default:
			return 50;
	}
}

void checkExtraLifeReward(int score, int *lives, int *extra_life) {
	while (score >= (*extra_life)) {
		if ((*lives) < 5) {
			(*lives)++;
		}

		(*extra_life) += 15;
	}
}

/**
 * @brief Concede +25% do oxigenio maximo a cada 5 mergulhadores resgatados,
 *        sem ultrapassar o limite maximo de oxigenio.
 */
void checkOxygenReward(int divers_rescued, Sub *sub, int *oxygen_reward) {
    if (divers_rescued >= *oxygen_reward) {
        sub->oxygen += 0.25 * MAX_OXYGEN;

        if (sub->oxygen > MAX_OXYGEN) {
            sub->oxygen = MAX_OXYGEN;
        }

        *oxygen_reward += 5;
    }
}

/**
 * @brief Toca o som relacionado a ação.
 */
void playSound(ALLEGRO_SAMPLE *sample) {
	if (AUDIO_ENABLED && sample != NULL) {
		al_play_sample(sample, 1.0, 0.0, 1.0, ALLEGRO_PLAYMODE_ONCE, NULL);
	}
}

/**
 * @brief Toca a musica de fundo.
 */
void playMusic(ALLEGRO_SAMPLE *sample) {
	if (AUDIO_ENABLED && sample != NULL) {
		al_play_sample(sample, 0.4, 0.0, 1.0, ALLEGRO_PLAYMODE_LOOP, NULL);
	}
}

/**
 * @brief Inicializa todas as explosoes.
 */
void initExplosions(Explosion explosions[]) {
	for (int i = 0; i < MAX_EXPLOSIONS; i++) {
		explosions[i].active = 0;
		explosions[i].x = 0;
		explosions[i].y = 0;
		explosions[i].size = 0;
		explosions[i].timer = 0;
	}
}

/**
 * @brief Dispara uma explosao.
 */
void startExplosion(Explosion explosions[], float x, float y, float size) {
	for (int i = 0; i < MAX_EXPLOSIONS; i++) {
		if (!explosions[i].active) {
			explosions[i].active = 1;
			explosions[i].x = x;
			explosions[i].y = y;
			explosions[i].size = size;
			explosions[i].timer = EXPLOSION_FRAMES;
			playSound(snd_explosion);
			return;
		}
	}
}

/**
 * @brief Atualiza a animacao das explosoes.
 */
void updateExplosions(Explosion explosions[]) {
	for (int i = 0; i < MAX_EXPLOSIONS; i++) {
		if (explosions[i].active) {
			explosions[i].timer--;

			if (explosions[i].timer <= 0) {
				explosions[i].active = 0;
			}
		}
	}
}

/**
 * @brief Inicializa o chefe.
 */
void initBoss(Boss *boss) {
	boss->active = 0;
	boss->x = 0;
	boss->y = 0;
	boss->base_y = 0;
	boss->phase = 0;
	boss->dir_x = 1;
	boss->hp = 0;
	boss->hit_flash = 0;
	boss->next_score = BOSS_SCORE_INTERVAL;
}

/**
 * @brief Faz o chefe entrar na tela por um dos lados, em uma profundidade aleatoria.
 */
void spawnBoss(Boss *boss) {
	int min_y = SEA_LEVEL + BOSS_HEIGHT / 2 + BOSS_AMPLITUDE + 12;
	int max_y = SCREEN_H - BOSS_HEIGHT / 2 - BOSS_AMPLITUDE - 8;

	boss->active = 1;
	boss->hp = BOSS_MAX_HP;
	boss->hit_flash = 0;
	boss->phase = 0;
	boss->base_y = (float)randInt(min_y, max_y);
	boss->y = boss->base_y;
	boss->dir_x = randInt(0, 1) ? 1 : -1;

	if (boss->dir_x > 0) {
		boss->x = -BOSS_WIDTH / 2.0;
	} else {
		boss->x = SCREEN_W + BOSS_WIDTH / 2.0;
	}

	playSound(snd_boss);
}

/**
 * @brief Faz o chefe aparecer quando a pontuacao for atingida e atualiza seu movimento:
 */
void updateBoss(Boss *boss, int score) {
	if (!boss->active) {
		if (score >= boss->next_score) {
			spawnBoss(boss);
		}
		return;
	}

	boss->x += boss->dir_x * BOSS_VEL;

	if (boss->dir_x > 0 && boss->x >= SCREEN_W - BOSS_WIDTH / 2.0) {
		boss->dir_x = -1;
	} else if (boss->dir_x < 0 && boss->x <= BOSS_WIDTH / 2.0) {
		boss->dir_x = 1;
	}

	// Movimento senoidal vertical
	boss->phase += BOSS_PHASE_STEP;
	boss->y = boss->base_y + BOSS_AMPLITUDE * sinf(boss->phase);

	if (boss->hit_flash > 0) {
		boss->hit_flash--;
	}
}

/**
 * @brief Verifica se ocorreu colisao entre o submarino e o chefe.
 */
int bossCollision(Sub s, Boss b) {
	return rectCollision(s.x, s.y, s.x + SUB_WIDTH, s.y + SUB_HEIGHT,
			b.x - BOSS_WIDTH / 2.0, b.y - BOSS_HEIGHT / 2.0,
			b.x + BOSS_WIDTH / 2.0, b.y + BOSS_HEIGHT / 2.0);
}
/**
 * @brief Desenha o fundo azul, a faixa superior cinza e os indicadores da partida.
 * @param sub Estado atual do submarino para exibir oxigenio e municao.
 */
void drawScenario(Sub sub) {
	al_draw_scaled_bitmap(background_bitmap,
		0, 0,
		al_get_bitmap_width(background_bitmap),
		al_get_bitmap_height(background_bitmap),
		0, 0, SCREEN_W, SCREEN_H, 0);

	al_draw_filled_rectangle(0, 0, SCREEN_W, HUD_HEIGHT, al_map_rgba(24, 32, 46, 225));

	char text_score[16];
	snprintf(text_score, sizeof(text_score), "%d", SCORE);
	al_draw_text(size_32, al_map_rgb(0, 230, 35), 10, 13, 0, text_score);

	for (int i = 0; i < LIVES && i < 5; i++) {
		al_draw_scaled_bitmap(heart_bitmap,
			0, 0,
			al_get_bitmap_width(heart_bitmap),
			al_get_bitmap_height(heart_bitmap),
			205 + i * (HEART_WIDTH + HEART_GAP), 17,
			HEART_WIDTH, HEART_HEIGHT, 0);
	}

	char text_ammo[20];
	ALLEGRO_COLOR ammo_color = (sub.weapon.ammo == 0) ? al_map_rgb(255, 90, 90) : al_map_rgb(255, 230, 100);
	snprintf(text_ammo, sizeof(text_ammo), "AMMO: %d/%d", sub.weapon.ammo, MAX_AMMO);
	al_draw_text(size_32, ammo_color, 430, 13, 0, text_ammo);

	/* Barra de oxigenio. */
	float bar_x = 700.0;
	float bar_y = 19.0;
	float bar_w = 220.0;
	float bar_h = 24.0;
	float ratio = sub.oxygen / (float)MAX_OXYGEN;
	if (ratio < 0.0) ratio = 0.0;
	if (ratio > 1.0) ratio = 1.0;

	al_draw_filled_rectangle(bar_x, bar_y, bar_x + bar_w, bar_y + bar_h, al_map_rgb(30, 30, 30));
	al_draw_filled_rectangle(bar_x, bar_y, bar_x + bar_w * ratio, bar_y + bar_h, al_map_rgb(0, 180, 255));
	al_draw_rectangle(bar_x, bar_y, bar_x + bar_w, bar_y + bar_h, al_map_rgb(255, 255, 255), 1.25f);
}

/**
 * @brief Desenha o submarino como um retangulo preenchido arredondado.
 */
void drawSub(Sub sub) {
	if (sub.invulnerability > 0 && (sub.invulnerability / 8) % 2 == 0) {
		return;
	}

	int flags = (sub.facing_dir < 0) ? ALLEGRO_FLIP_HORIZONTAL : 0;
	al_draw_scaled_bitmap(sub_bitmap,
		0, 0,
		al_get_bitmap_width(sub_bitmap),
		al_get_bitmap_height(sub_bitmap),
		sub.x, sub.y, SUB_WIDTH, SUB_HEIGHT, flags);
}

/**
 * @brief Desenha o objeto como um circulo ou retangulo preenchido.
 */
void drawDiver(Diver diver) {
	ALLEGRO_BITMAP *sprite = diver.foe ? foe_bitmap : diver_bitmap;
	int sprite_width = diver.foe ? FOE_WIDTH : DIVER_WIDTH;
	int sprite_height = diver.foe ? FOE_HEIGTH : DIVER_HEIGHT;

	/* Os sprites de mergulhador e torpedo de origem apontam para a esquerda. */
	int flags = (diver.dir_x > 0) ? ALLEGRO_FLIP_HORIZONTAL : 0;

	al_draw_scaled_bitmap(sprite,
		0, 0,
		al_get_bitmap_width(sprite),
		al_get_bitmap_height(sprite),
		diver.x - sprite_width / 2.0,
		diver.y - sprite_height / 2.0,
		sprite_width, sprite_height, flags);
}

/**
 * @brief Desenha todos os tiros ativos na tela.
 */
void drawShots(Shot shots[]) {
	for (int i = 0; i < MAX_SHOTS; i++) {
		if (!shots[i].active) {
			continue;
		}

		int flags = (shots[i].dir_x < 0) ? ALLEGRO_FLIP_HORIZONTAL : 0;
		al_draw_scaled_bitmap(fire_bitmap,
			0, 0,
			al_get_bitmap_width(fire_bitmap),
			al_get_bitmap_height(fire_bitmap),
			shots[i].x, shots[i].y,
			SHOT_WIDTH, SHOT_HEIGHT, flags);
	}
}

/**
 * @brief Desenha o chefe.
 */
void drawBoss(Boss boss) {
	if (!boss.active) {
		return;
	}

	int flags = (boss.dir_x > 0) ? ALLEGRO_FLIP_HORIZONTAL : 0;
	ALLEGRO_COLOR tint = (boss.hit_flash > 0) ? al_map_rgb(255, 90, 90) : al_map_rgb(255, 255, 255);

	al_draw_tinted_scaled_bitmap(boss_bitmap, tint,
		0, 0,
		al_get_bitmap_width(boss_bitmap),
		al_get_bitmap_height(boss_bitmap),
		boss.x - BOSS_WIDTH / 2.0,
		boss.y - BOSS_HEIGHT / 2.0,
		BOSS_WIDTH, BOSS_HEIGHT, flags);

	/* Barra de vida acima do chefe. */
	float bar_x = boss.x - BOSS_WIDTH / 2.0;
	float bar_y = boss.y - BOSS_HEIGHT / 2.0 - 14;
	float ratio = (float)boss.hp / BOSS_MAX_HP;
	if (ratio < 0.0) ratio = 0.0;

	al_draw_filled_rectangle(bar_x, bar_y, bar_x + BOSS_WIDTH, bar_y + 8, al_map_rgb(30, 30, 30));
	al_draw_filled_rectangle(bar_x, bar_y, bar_x + BOSS_WIDTH * ratio, bar_y + 8, al_map_rgb(220, 30, 30));
	al_draw_rectangle(bar_x, bar_y, bar_x + BOSS_WIDTH, bar_y + 8, al_map_rgb(255, 255, 255), 1.0f);
}

/**
 * @brief Desenha as explosoes ativas como circulos que crescem e desaparecem.
 */
void drawExplosions(Explosion explosions[]) {
	for (int i = 0; i < MAX_EXPLOSIONS; i++) {
		if (!explosions[i].active) {
			continue;
		}

		float progress = 1.0f - (float)explosions[i].timer / EXPLOSION_FRAMES;
		int alpha = (int)(255 * (1.0f - progress));
		float radius = explosions[i].size * (0.3f + 0.7f * progress);

		al_draw_filled_circle(explosions[i].x, explosions[i].y, radius,
							  al_map_rgba(255, 120, 0, alpha));
		al_draw_filled_circle(explosions[i].x, explosions[i].y, radius * 0.6f,
							  al_map_rgba(255, 230, 100, alpha));
		al_draw_circle(explosions[i].x, explosions[i].y, radius * 1.25f,
					   al_map_rgba(255, 255, 255, alpha), 2.0f);
	}
}

void drawGame(Sub sub, Diver divers[], Shot shots[], Boss boss, Explosion explosions[]) {
	drawScenario(sub);

	for (int i = 0; i < NUM_DIVERS; i++) {
		drawDiver(divers[i]);
	}

	drawBoss(boss);
	drawShots(shots);
	drawSub(sub);
	drawExplosions(explosions);
}

/**
 * @brief Mostra a situacao final do submarino por 2 segundos, animando as explosoes.
 */
void playEndAnimation(Sub sub, Diver divers[], Shot shots[], Boss boss, Explosion explosions[]) {
	sub.invulnerability = 0; // Mantem o submarino visivel durante a animacao.

	for (int frame = 0; frame < 2 * FPS; frame++) {
		updateExplosions(explosions);
		drawGame(sub, divers, shots, boss, explosions);
		al_flip_display();
		al_rest(1.0 / FPS);
	}
}


void updateGame(Sub *sub, Diver divers[], Shot shots[], Boss *boss, Explosion explosions[],
				int firing, int *score, int *playing, int *lives, int *extra_life,
				int *difficulty_level, int *divers_rescued, int *oxygen_reward) {
	updateSub(sub);
	updateSubCombatState(sub);
	updateOxygen(sub);
	updateExplosions(explosions);

	if (sub->oxygen <= 0.0) {
		startExplosion(explosions, sub->x + SUB_WIDTH / 2.0, sub->y + SUB_HEIGHT / 2.0, 70);
		*playing = 0;
		return;
	}

	updateAmmo(sub);

	if (firing) {
		fireShot(shots, sub);
	}

	updateShots(shots, divers, boss, explosions, score, difficulty_level);
	checkExtraLifeReward(*score, lives, extra_life);

	if(sub->invulnerability > 0) {
		sub->invulnerability--;
	}

	updateBoss(boss, *score);

	for(int i = 0; i < NUM_DIVERS; i++) {
		// Atualiza o objeto
		updateDiver(&divers[i], *difficulty_level);

		// Verifica se houve colisão com o submarino
		if(colisionDetected(*sub, divers[i])) {
			if(divers[i].foe == 1 && sub->invulnerability <= 0) {
				(*lives)--;
				sub->invulnerability = 120;
				startExplosion(explosions, divers[i].x, divers[i].y, 50);
				initDiver(&divers[i], *difficulty_level);
			}
			else if (divers[i].foe == 0) {
				(*score)++;
				(*divers_rescued)++;
				playSound(snd_rescue);
				updateDifficulty(*score, difficulty_level);
				checkExtraLifeReward(*score, lives, extra_life);
				checkOxygenReward(*divers_rescued, sub, oxygen_reward);
				initDiver(&divers[i], *difficulty_level); // Reposiciona o mergulhador resgatado
			}
		}

		if((*lives) == 0) {
			*playing = 0;
			break;
		}
	}

	// Colisao com o chefe: custa uma vida e concede invulnerabilidade temporaria.
	if (*playing && boss->active && sub->invulnerability <= 0 && bossCollision(*sub, *boss)) {
		(*lives)--;
		sub->invulnerability = 120;
		startExplosion(explosions, sub->x + SUB_WIDTH / 2.0, sub->y + SUB_HEIGHT / 2.0, 60);

		if ((*lives) <= 0) {
			*playing = 0;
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
 * As teclas W, A, S e D controlam a direcao por eventos de pressionamento
 * e liberacao; SPACE dispara torpedos. Ao terminar, apresenta a tela final.
 *
 * @param argc Quantidade de argumentos de linha de comando (nao usada).
 * @param argv Vetor de argumentos de linha de comando (nao usada).
 * @return 0 em caso de encerramento normal, ou -1 em determinadas
 *         falhas de inicializacao.
 */
int main(int argc, char **argv) {
	(void)argc;
	(void)argv;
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

	// Inicializa o modulo de carregamento de imagens PNG/JPEG.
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

	// Inicializa o audio. Se falhar, o jogo continua sem sons.
	if(al_install_audio() && al_init_acodec_addon() && al_reserve_samples(8)) {
		AUDIO_ENABLED = 1;
	} else {
		fprintf(stderr, "audio indisponivel; o jogo continuara sem sons.\n");
	}
	// Carrega a fonte e inicializa as configuracoes globais.
	initGlobalVars();
	if(size_32 == NULL) {
		fprintf(stderr, "font file does not exist or cannot be accessed!\n");
		return -1;
	}

	// Carrega imagens uma unica vez; os caminhos sao relativos a pasta do projeto.
	if (!initAssets()) {
		al_destroy_font(size_32);
		al_destroy_display(display);
		al_destroy_timer(timer);
		return -1;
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
	
	Boss boss;
	initBoss(&boss);

	Explosion explosions[MAX_EXPLOSIONS];
	initExplosions(explosions);

	int space_held = 0;

	// Inicia a emissao de eventos periodicos pelo temporizador.
	al_start_timer(timer);

	// Inicia a musica de fundo (em loop ate o fim da partida).
	playMusic(snd_music);

	int playing = 1;
	
	int extra_life = 15;
	int divers_rescued = 0;
	int oxygen_reward = 5;

	while(playing) {
		ALLEGRO_EVENT ev;
		// Aguarda o proximo evento e armazena seus dados em ev.
		al_wait_for_event(event_queue, &ev);

		// A cada evento do temporizador, atualiza e desenha um quadro.
		if(ev.type == ALLEGRO_EVENT_TIMER) {
			updateGame(&sub, diver, shots, &boss, explosions, space_held, &SCORE, &playing, &LIVES,
			           &extra_life, &difficulty_level, &divers_rescued, &oxygen_reward);
			drawGame(sub, diver, shots, boss, explosions);

			// Apresenta na janela o quadro que acabou de ser desenhado.
			al_flip_display();

			// Se o jogo terminou por colisao ou oxigenio, mostra a situacao final por 2 segundos.
			if (!playing) {
				al_stop_samples(); // Interrompe a musica antes do som de game over.
				playSound(snd_gameover);
				playEndAnimation(sub, diver, shots, boss, explosions);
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
	destroyAssets();
	if (size_32) {
		al_destroy_font(size_32);
	}
	al_destroy_timer(timer);
	al_destroy_event_queue(event_queue);
	al_destroy_display(display);

	return 0;
}
