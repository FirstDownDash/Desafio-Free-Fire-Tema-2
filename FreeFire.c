#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <conio.h> // Para getch() no Windows. Use <termios.h> e <unistd.h> para Linux/macOS.

// --- Constantes ---
#define MAP_HEIGHT 15
#define MAP_WIDTH 30
#define NUM_ENEMIES 5
#define NUM_HEALS 5
#define NUM_WEAPONS 3

// --- Estruturas de Dados ---

typedef struct {
    int x;
    int y;
    int health;
    int attack_power;
    int is_active; // 1 para vivo, 0 para morto
} Entity;

// --- Protótipos das Funções ---

// Funções de inicialização
void initialize_map(char map[MAP_HEIGHT][MAP_WIDTH]);
void place_entity_on_map(char map[MAP_HEIGHT][MAP_WIDTH], Entity* entity, char symbol);
void setup_game(char map[MAP_HEIGHT][MAP_WIDTH], Entity* player, Entity enemies[]);

// Funções de renderização
void draw_map(char map[MAP_HEIGHT][MAP_WIDTH]);
void draw_ui(Entity* player, int enemies_left);

// Funções de lógica de jogo
void handle_input(char map[MAP_HEIGHT][MAP_WIDTH], Entity* player, Entity enemies[]);
void move_enemies(char map[MAP_HEIGHT][MAP_WIDTH], Entity* player, Entity enemies[]);
void check_combat(Entity* player, Entity enemies[]);
int count_active_enemies(Entity enemies[]);

// --- Função Principal ---

int main() {
    srand(time(NULL));

    char map[MAP_HEIGHT][MAP_WIDTH];
    Entity player;
    Entity enemies[NUM_ENEMIES];

    setup_game(map, &player, enemies);

    int enemies_left = NUM_ENEMIES;
    while (player.is_active && enemies_left > 0) {
        system("cls"); // "clear" para Linux/macOS

        draw_map(map);
        draw_ui(&player, enemies_left);

        handle_input(map, &player, enemies);
        
        // Só move os inimigos e checa combate se o jogador ainda estiver vivo
        if (player.is_active) {
            move_enemies(map, &player, enemies);
            check_combat(&player, enemies);
        }

        enemies_left = count_active_enemies(enemies);
    }

    // Mensagem de fim de jogo
    system("cls");
    draw_map(map);
    printf("\n\n========== FIM DE JOGO ==========\n");
    if (player.is_active) {
        printf("       VOCE VENCEU! PARABENS!\n");
    } else {
        printf("           VOCE PERDEU!\n");
    }
    printf("=================================\n");

    return 0;
}


// --- Implementação das Funções ---

void initialize_map(char map[MAP_HEIGHT][MAP_WIDTH]) {
    for (int i = 0; i < MAP_HEIGHT; i++) {
        for (int j = 0; j < MAP_WIDTH; j++) {
            if (i == 0 || i == MAP_HEIGHT - 1 || j == 0 || j == MAP_WIDTH - 1) {
                map[i][j] = '#'; // Paredes
            } else {
                map[i][j] = '.'; // Chão
            }
        }
    }
}

void place_entity_on_map(char map[MAP_HEIGHT][MAP_WIDTH], Entity* entity, char symbol) {
    int x, y;
    do {
        x = rand() % (MAP_WIDTH - 2) + 1;
        y = rand() % (MAP_HEIGHT - 2) + 1;
    } while (map[y][x] != '.');
    
    entity->x = x;
    entity->y = y;
    map[y][x] = symbol;
}

void setup_game(char map[MAP_HEIGHT][MAP_WIDTH], Entity* player, Entity enemies[]) {
    initialize_map(map);

    // Configurar jogador
    player->health = 100;
    player->attack_power = 10;
    player->is_active = 1;
    place_entity_on_map(map, player, '@');

    // Configurar inimigos
    for (int i = 0; i < NUM_ENEMIES; i++) {
        enemies[i].health = 30 + (rand() % 21); // Saúde entre 30-50
        enemies[i].attack_power = 5 + (rand() % 5); // Ataque entre 5-9
        enemies[i].is_active = 1;
        place_entity_on_map(map, &enemies[i], 'E');
    }
    
    // Colocar itens
    for(int i = 0; i < NUM_HEALS; i++) {
        int x, y;
        do {
            x = rand() % (MAP_WIDTH - 2) + 1;
            y = rand() % (MAP_HEIGHT - 2) + 1;
        } while (map[y][x] != '.');
        map[y][x] = '+';
    }
    for(int i = 0; i < NUM_WEAPONS; i++) {
        int x, y;
        do {
            x = rand() % (MAP_WIDTH - 2) + 1;
            y = rand() % (MAP_HEIGHT - 2) + 1;
        } while (map[y][x] != '.');
        map[y][x] = '*';
    }
}

void draw_map(char map[MAP_HEIGHT][MAP_WIDTH]) {
    for (int i = 0; i < MAP_HEIGHT; i++) {
        for (int j = 0; j < MAP_WIDTH; j++) {
            printf("%c", map[i][j]);
        }
        printf("\n");
    }
}

void draw_ui(Entity* player, int enemies_left) {
    printf("================================\n");
    printf("Vida: %d | Ataque: %d\n", player->health, player->attack_power);
    printf("Inimigos restantes: %d\n", enemies_left);
    printf("Use W, A, S, D para mover. Q para sair.\n");
    printf("================================\n");
}

void handle_input(char map[MAP_HEIGHT][MAP_WIDTH], Entity* player, Entity enemies[]) {
    char input = getch(); // Lê um caractere sem precisar de Enter

    int next_x = player->x;
    int next_y = player->y;

    switch (input) {
        case 'w': next_y--; break;
        case 's': next_y++; break;
        case 'a': next_x--; break;
        case 'd': next_x++; break;
        case 'q': player->is_active = 0; return;
        default: return; // Não faz nada se for outra tecla
    }
    
    // Verifica a posição futura
    if (map[next_y][next_x] != '#') {
        // Interagir com itens
        if (map[next_y][next_x] == '+') {
            player->health += 25;
            if (player->health > 100) player->health = 100;
        } else if (map[next_y][next_x] == '*') {
            player->attack_power += 5;
        } else if (map[next_y][next_x] == 'E') {
            // Lógica de ataque
            for (int i = 0; i < NUM_ENEMIES; i++) {
                if (enemies[i].is_active && enemies[i].x == next_x && enemies[i].y == next_y) {
                    enemies[i].health -= player->attack_power;
                    printf("Voce atacou um inimigo! Vida dele: %d\n", enemies[i].health);
                    if (enemies[i].health <= 0) {
                        enemies[i].is_active = 0;
                        map[next_y][next_x] = '.';
                        printf("Inimigo derrotado!\n");
                    }
                    getch(); // Pausa para ler a mensagem
                    return; // Fica no lugar após atacar
                }
            }
        }

        // Mover jogador
        map[player->y][player->x] = '.';
        player->x = next_x;
        player->y = next_y;
        map[player->y][player->x] = '@';
    }
}

void move_enemies(char map[MAP_HEIGHT][MAP_WIDTH], Entity* player, Entity enemies[]) {
    for (int i = 0; i < NUM_ENEMIES; i++) {
        if (!enemies[i].is_active) continue;

        int dx = player->x - enemies[i].x;
        int dy = player->y - enemies[i].y;

        int next_x = enemies[i].x;
        int next_y = enemies[i].y;
        
        // IA simples: move-se na direção do jogador
        if (abs(dx) > abs(dy)) {
            next_x += (dx > 0) ? 1 : -1;
        } else {
            next_y += (dy > 0) ? 1 : -1;
        }
        
        // Se a próxima posição for vazia, move
        if(map[next_y][next_x] == '.'){
            map[enemies[i].y][enemies[i].x] = '.';
            enemies[i].x = next_x;
            enemies[i].y = next_y;
            map[enemies[i].y][enemies[i].x] = 'E';
        }
    }
}

void check_combat(Entity* player, Entity enemies[]) {
    for (int i = 0; i < NUM_ENEMIES; i++) {
        if (enemies[i].is_active) {
            // Verifica se o inimigo está adjacente ao jogador
            if (abs(player->x - enemies[i].x) <= 1 && abs(player->y - enemies[i].y) <= 1) {
                player->health -= enemies[i].attack_power;
                if (player->health <= 0) {
                    player->health = 0;
                    player->is_active = 0;
                }
            }
        }
    }
}

int count_active_enemies(Entity enemies[]) {
    int count = 0;
    for (int i = 0; i < NUM_ENEMIES; i++) {
        if (enemies[i].is_active) {
            count++;
        }
    }
    return count;
}