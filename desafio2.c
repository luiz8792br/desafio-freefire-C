#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define NAME_LEN 64
#define SKIN_LEN 32
#define WNAME_LEN 48

typedef struct Weapon {
    char name[WNAME_LEN];
    int damage_min;
    int damage_max;
    int ammo_capacity;
    int id;
} Weapon;

typedef struct Player {
    char name[NAME_LEN];
    char skin[SKIN_LEN];
    int health;
    Weapon *equipped; // ponteiro para arma (poderá ser NULL)
    int ammo_in_hand; // munição atualmente carregada
    int alive; // 1 vivo, 0 morto
    int id;
} Player;

typedef struct Mission {
    char description[128];
    int type; // 1 = sobreviver a N jogadores (ou ser top K); 2 = eliminar skin X
    int target_number; // para type 1: sobreviver com <= target_number jogadores restantes (ex: 1 => vencer)
    char target_skin[SKIN_LEN]; // para type 2
} Mission;

/* Arrays dinâmicos globalmente gerenciados */
Weapon *weapons = NULL; size_t weapons_count = 0;
Player *players = NULL; size_t players_count = 0;
Mission *missions = NULL; size_t missions_count = 0;

/* Adicionadores dinâmicos */
Weapon* add_weapon(const char *name, int dmin, int dmax, int cap) {
    weapons = realloc(weapons, (weapons_count + 1) * sizeof(Weapon));
    if (!weapons) { perror("realloc weapons"); exit(EXIT_FAILURE); }
    Weapon *w = &weapons[weapons_count];
    strncpy(w->name, name, WNAME_LEN-1); w->name[WNAME_LEN-1] = '\0';
    w->damage_min = dmin; w->damage_max = dmax; w->ammo_capacity = cap;
    w->id = (int)weapons_count;
    weapons_count++;
    return w;
}

Player* add_player(const char *name, const char *skin, int health) {
    players = realloc(players, (players_count + 1) * sizeof(Player));
    if (!players) { perror("realloc players"); exit(EXIT_FAILURE); }
    Player *p = &players[players_count];
    strncpy(p->name, name, NAME_LEN-1); p->name[NAME_LEN-1] = '\0';
    strncpy(p->skin, skin, SKIN_LEN-1); p->skin[SKIN_LEN-1] = '\0';
    p->health = health; p->equipped = NULL; p->ammo_in_hand = 0; p->alive = 1;
    p->id = (int)players_count;
    players_count++;
    return p;
}

Mission* add_mission(const char *desc, int type, int target_number, const char *skin) {
    missions = realloc(missions, (missions_count + 1) * sizeof(Mission));
    if (!missions) { perror("realloc missions"); exit(EXIT_FAILURE); }
    Mission *m = &missions[missions_count];
    strncpy(m->description, desc, sizeof(m->description)-1); m->description[sizeof(m->description)-1] = '\0';
    m->type = type; m->target_number = target_number;
    if (skin) strncpy(m->target_skin, skin, SKIN_LEN-1); else m->target_skin[0] = '\0';
    missions_count++;
    return m;
}

/* Buscar */
Weapon* find_weapon_by_id(int id) {
    if (id < 0 || (size_t)id >= weapons_count) return NULL;
    return &weapons[id];
}

Player* find_player_by_name(const char *name) {
    for (size_t i=0;i<players_count;i++) if (strcmp(players[i].name, name)==0) return &players[i];
    return NULL;
}

/* Listagens */
void list_weapons() {
    printf("\n== Armas (%zu) ==\n", weapons_count);
    for (size_t i=0;i<weapons_count;i++) {
        printf("[%zu] %s - Dano: %d-%d - Capacidade: %d\n", i, weapons[i].name, weapons[i].damage_min, weapons[i].damage_max, weapons[i].ammo_capacity);
    }
}

void list_players() {
    printf("\n== Jogadores (%zu) ==\n", players_count);
    for (size_t i=0;i<players_count;i++) {
        printf("[%zu] %s (skin: %s) - Vida: %d - %s - Munição: %d\n", i, players[i].name, players[i].skin, players[i].health, players[i].alive?"VIVO":"MORTO", players[i].ammo_in_hand);
    }
}

void list_missions() {
    printf("\n== Missões (%zu) ==\n", missions_count);
    for (size_t i=0;i<missions_count;i++) printf("[%zu] %s\n", i, missions[i].description);
}

/* Função que simula o tiro: retorna dano causado (0 se sem munição) */
int shoot(Player *attacker, Player *target) {
    if (!attacker || !target) return 0;
    if (!attacker->alive || !target->alive) return 0;
    if (!attacker->equipped) { printf("%s não tem arma equipada!\n", attacker->name); return 0; }
    if (attacker->ammo_in_hand <= 0) { printf("%s está sem munição!\n", attacker->name); return 0; }
    Weapon *w = attacker->equipped;
    int dmg = (rand() % (w->damage_max - w->damage_min + 1)) + w->damage_min;
    attacker->ammo_in_hand--;
    target->health -= dmg;
    printf("%s atira em %s com %s e causa %d de dano (vida agora: %d).\n", attacker->name, target->name, w->name, dmg, target->health);
    if (target->health <= 0) {
        target->alive = 0; target->health = 0;
        printf("%s foi eliminado por %s!\n", target->name, attacker->name);
    }
    return dmg;
}

/* Recarregar arma do jogador */
void reload(Player *p) {
    if (!p || !p->equipped) return;
    p->ammo_in_hand = p->equipped->ammo_capacity;
    printf("%s recarregou %s (munição: %d).\n", p->name, p->equipped->name, p->ammo_in_hand);
}

/* Simular encontro 1v1 até um morrer ou ambos ficarem sem munição */
void duel(Player *a, Player *b) {
    if (!a || !b) return;
    if (!a->alive || !b->alive) { printf("Um dos jogadores já está morto.\n"); return; }
    printf("Início do duelo: %s vs %s\n", a->name, b->name);
    // garantir munição inicial
    if (a->equipped && a->ammo_in_hand==0) reload(a);
    if (b->equipped && b->ammo_in_hand==0) reload(b);
    // alternar tiros até condição
    int turn = 0; // 0 -> a atira, 1 -> b atira
    int rounds = 0;
    while (a->alive && b->alive && rounds < 100) {
        if (turn==0) {
            if (a->ammo_in_hand > 0) shoot(a,b);
            else { printf("%s sem munição; tenta recarregar...\n", a->name); reload(a); }
        } else {
            if (b->ammo_in_hand > 0) shoot(b,a);
            else { printf("%s sem munição; tenta recarregar...\n", b->name); reload(b); }
        }
        turn = 1 - turn;
        rounds++;
        if (!a->alive || !b->alive) break;
        // prevenção: se ambos não têm munição, empate
        if ((a->equipped==NULL || a->ammo_in_hand==0) && (b->equipped==NULL || b->ammo_in_hand==0)) {
            printf("Ambos sem munição — duelo inconclusivo.\n"); break;
        }
    }
}

/* Checar missões para jogador */
int check_missions_for_player(Player *p) {
    if (!p) return 0;
    for (size_t i=0;i<missions_count;i++){
        Mission *m = &missions[i];
        if (m->type == 1) {
            // contar quantos jogadores vivos
            int alive_count = 0;
            for (size_t j=0;j<players_count;j++) if (players[j].alive) alive_count++;
            if (alive_count <= m->target_number) {
                printf("Missão cumprida por %s: %s (jogadores vivos: %d)\n", p->name, m->description, alive_count);
                return 1;
            }
        } else if (m->type == 2) {
            // verificar se eliminou jogador com skin alvo (simples: verificar se não existe jogador vivo com skin alvo)
            int exists = 0;
            for (size_t j=0;j<players_count;j++) if (players[j].alive && strcmp(players[j].skin, m->target_skin)==0) exists = 1;
            if (!exists) {
                printf("Missão cumprida por %s: %s (alvo %s eliminado)\n", p->name, m->description, m->target_skin);
                return 1;
            }
        }
    }
    return 0;
}

/* Exemplo de cenário inicial */
void populate_example() {
    Weapon *ak = add_weapon("AK-47", 18, 28, 30);
    Weapon *m4 = add_weapon("M4A1", 15, 24, 30);
    Weapon *shotgun = add_weapon("Shotgun", 30, 60, 6);

    Player *p1 = add_player("Alex","Dragão", 100);
    Player *p2 = add_player("Bruna","Fênix", 100);
    Player *p3 = add_player("Carlos","Lobo", 100);

    p1->equipped = ak; p1->ammo_in_hand = ak->ammo_capacity;
    p2->equipped = m4; p2->ammo_in_hand = m4->ammo_capacity;
    p3->equipped = shotgun; p3->ammo_in_hand = shotgun->ammo_capacity;

    add_mission("Ser o último jogador (vencer) ", 1, 1, NULL); // target_number=1 -> ser o único vivo
    add_mission("Eliminar jogador com skin Fênix", 2, 0, "Fênix");
}

/* Função de limpeza */
void cleanup() {
    free(weapons); weapons = NULL; weapons_count = 0;
    free(players); players = NULL; players_count = 0;
    free(missions); missions = NULL; missions_count = 0;
}

/* Menu interativo */
void menu() {
    int opt = 0;
    while (1) {
        printf("\n===== DESAFIO FREE FIRE SIMPLIFICADO =====\n");
        printf("1. Listar armas\n");
        printf("2. Listar jogadores\n");
        printf("3. Listar missões\n");
        printf("4. Cadastrar arma\n");
        printf("5. Cadastrar jogador\n");
        printf("6. Cadastrar missão\n");
        printf("7. Equipar arma em jogador\n");
        printf("8. Recarregar jogador\n");
        printf("9. Simular duelo (índices)\n");
        printf("10. Checar missões para jogador\n");
        printf("0. Sair\n");
        printf("Opção: ");
        if (scanf("%d", &opt) != 1) { printf("Entrada inválida. Saindo.\n"); break; }
        if (opt == 0) break;
        if (opt == 1) list_weapons();
        else if (opt == 2) list_players();
        else if (opt == 3) list_missions();
        else if (opt == 4) {
            char name[WNAME_LEN]; int dmin, dmax, cap;
            printf("Nome da arma: "); scanf(" %47[^"]", name);
            printf("Dano mínimo: "); scanf("%d", &dmin);
            printf("Dano máximo: "); scanf("%d", &dmax);
            printf("Capacidade (munição): "); scanf("%d", &cap);
            add_weapon(name, dmin, dmax, cap);
            printf("Arma cadastrada.\n");
        }
        else if (opt == 5) {
            char name[NAME_LEN]; char skin[SKIN_LEN]; int hp;
            printf("Nome do jogador: "); scanf(" %63[^"]", name);
            printf("Skin: "); scanf(" %31[^"]", skin);
            printf("Vida inicial (ex: 100): "); scanf("%d", &hp);
            add_player(name, skin, hp);
            printf("Jogador cadastrado.\n");
        }
        else if (opt == 6) {
            int type; char desc[128];
            printf("Descrição da missão: "); scanf(" %127[^"]", desc);
            printf("Tipo (1=sobreviver até N jogadores,2=eliminar skin X): "); scanf("%d", &type);
            if (type == 1) {
                int n; printf("Target (ex: 1 para vencer): "); scanf("%d", &n);
                add_mission(desc, 1, n, NULL);
            } else if (type == 2) {
                char skin[SKIN_LEN]; printf("Skin alvo: "); scanf(" %31[^"]", skin);
                add_mission(desc, 2, 0, skin);
            } else printf("Tipo inválido.\n");
            printf("Missão cadastrada.\n");
        }
        else if (opt == 7) {
            list_players(); list_weapons();
            int pi, wi; printf("Índice do jogador: "); scanf("%d", &pi);
            printf("Índice da arma: "); scanf("%d", &wi);
            if (pi<0 || wi<0 || (size_t)pi>=players_count || (size_t)wi>=weapons_count) { printf("Índices inválidos.\n"); }
            else { players[pi].equipped = &weapons[wi]; players[pi].ammo_in_hand = weapons[wi].ammo_capacity; printf("Equipado.\n"); }
        }
        else if (opt == 8) {
            list_players(); int pi; printf("Índice do jogador: "); scanf("%d", &pi);
            if (pi<0 || (size_t)pi>=players_count) printf("Índice inválido.\n"); else reload(&players[pi]);
        }
        else if (opt == 9) {
            list_players(); int a,b; printf("Índice do jogador A: "); scanf("%d", &a); printf("Índice do jogador B: "); scanf("%d", &b);
            if (a<0 || b<0 || (size_t)a>=players_count || (size_t)b>=players_count) printf("Índices inválidos.\n");
            else duel(&players[a], &players[b]);
        }
        else if (opt == 10) {
            list_players(); int pi; printf("Índice do jogador: "); scanf("%d", &pi);
            if (pi<0 || (size_t)pi>=players_count) printf("Índice inválido.\n"); else check_missions_for_player(&players[pi]);
        }
        else printf("Opção inválida.\n");
    }
}

int main() {
    srand((unsigned int)time(NULL));
    printf("Bem-vindo ao Desafio Free Fire (implementação em C)\n");
    populate_example();
    menu();
    cleanup();
    printf("Encerrando...\n");
    return 0;
}
