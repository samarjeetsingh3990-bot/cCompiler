/*
 * ===============================================================
 *   SPACE SHOOTER  v2.0   -   Turn-Based Edition
 * ===============================================================
 *  A complete console game written in standard C.
 *  Runs in ANY C compiler, including online ones like Programiz.
 *
 *  GAMEPLAY
 *    - You are the ship (A) at the bottom of the screen.
 *    - Enemies fall one row every turn. Don't let them land!
 *    - Basic enemy  W : 1 hit,  10 points
 *    - Armored enemy M : 2 hits, 25 points (appears from level 2)
 *    - Hit enemies in a row to build a COMBO and multiply points.
 *    - Destroyed enemies sometimes drop bonuses (extra life / bomb).
 *
 *  COMMANDS (up to 2 per turn, then press Enter)
 *    a = move left     d = move right     s = shoot
 *    b = bomb          q = quit
 *    Example:  "ds"  =  move right, then shoot.
 *
 *  FEATURES (for the project report)
 *    structs, arrays, functions, switch, loops, string handling,
 *    file handling (leaderboard), random numbers, input validation,
 *    variable-argument function (message builder), ANSI colours.
 * ===============================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <time.h>

/* ---------------------------------------------------------------
 *  SECTION 1 : CONSTANTS
 * --------------------------------------------------------------- */
#define WIDTH          13           /* playing field columns            */
#define HEIGHT         12           /* playing field rows (last = ship) */
#define MAX_ENEMIES    40
#define START_LIVES    3
#define MAX_LIVES      5
#define START_BOMBS    1
#define MAX_BOMBS      3
#define POINTS_PER_LEVEL 150
#define MSG_SIZE       400

#define NAME_LEN       20
#define MAX_SCORES     5
#define SCORE_FILE     "leaderboard.txt"

/* ANSI colour codes (only printed when colours are switched on) */
#define C_RESET   "\033[0m"
#define C_BOLD    "\033[1m"
#define C_RED     "\033[31m"
#define C_GREEN   "\033[32m"
#define C_YELLOW  "\033[33m"
#define C_MAGENTA "\033[35m"
#define C_CYAN    "\033[36m"

/* ---------------------------------------------------------------
 *  SECTION 2 : DATA TYPES AND GLOBALS
 * --------------------------------------------------------------- */
struct Enemy {
    int x, y;
    int hp;                 /* hits needed to destroy it */
    int points;             /* base score when destroyed */
    int active;             /* 1 = alive, 0 = empty slot */
};

struct HighScore {
    char name[NAME_LEN];
    int  score;
};

struct GameStats {
    int score, level, lives, bombs;
    int combo, maxCombo;
    int shots, hits, kills, turns;
};

struct Enemy      enemies[MAX_ENEMIES];
struct HighScore  scores[MAX_SCORES];
int scoreCount = 0;
int useColor   = 0;         /* 0 = plain text, 1 = coloured output */

/* ---------------------------------------------------------------
 *  SECTION 3 : SMALL UTILITIES
 * --------------------------------------------------------------- */

/* Switch to a colour, but only if colours are enabled */
void setColor(const char *code) {
    if (useColor) printf("%s", code);
}

/* Read one line safely. Returns 1 on success, 0 when input has ended. */
int readLine(char *buffer, int size) {
    if (fgets(buffer, size, stdin) == NULL) return 0;
    buffer[strcspn(buffer, "\n")] = '\0';
    return 1;
}

/* Append formatted text to a message buffer (like printf, but into a string) */
void addMsg(char *msg, const char *fmt, ...) {
    va_list args;
    size_t used = strlen(msg);
    if (used >= MSG_SIZE - 1) return;
    va_start(args, fmt);
    vsnprintf(msg + used, MSG_SIZE - used, fmt, args);
    va_end(args);
}

void printLine(char ch, int n) {
    int i;
    for (i = 0; i < n; i++) putchar(ch);
}

/* ---------------------------------------------------------------
 *  SECTION 4 : LEADERBOARD (FILE HANDLING)
 * --------------------------------------------------------------- */
void loadScores(void) {
    FILE *fp = fopen(SCORE_FILE, "r");
    scoreCount = 0;
    if (fp == NULL) return;                       /* first run: no file yet */
    while (scoreCount < MAX_SCORES &&
           fscanf(fp, "%19s %d", scores[scoreCount].name,
                                 &scores[scoreCount].score) == 2) {
        scoreCount++;
    }
    fclose(fp);
}

void saveScores(void) {
    int i;
    FILE *fp = fopen(SCORE_FILE, "w");
    if (fp == NULL) return;                       /* some online compilers block files */
    for (i = 0; i < scoreCount; i++)
        fprintf(fp, "%s %d\n", scores[i].name, scores[i].score);
    fclose(fp);
}

int isHighScore(int score) {
    if (score <= 0) return 0;
    if (scoreCount < MAX_SCORES) return 1;
    return score > scores[scoreCount - 1].score;
}

/* Insert into the sorted list. Returns the rank (1 = best). */
int addScore(const char *name, int score) {
    int pos;
    if (scoreCount < MAX_SCORES) scoreCount++;
    pos = scoreCount - 1;
    while (pos > 0 && scores[pos - 1].score < score) {
        scores[pos] = scores[pos - 1];
        pos--;
    }
    strncpy(scores[pos].name, name, NAME_LEN - 1);
    scores[pos].name[NAME_LEN - 1] = '\0';
    scores[pos].score = score;
    saveScores();
    return pos + 1;
}

void showLeaderboard(void) {
    int i;
    printf("\n");
    setColor(C_YELLOW);
    printf("  +------------------------------------+\n");
    printf("  |          T O P   P I L O T S       |\n");
    printf("  +------------------------------------+\n");
    setColor(C_RESET);
    if (scoreCount == 0) {
        printf("  |   No scores yet. Be the first!     |\n");
    }
    for (i = 0; i < scoreCount; i++) {
        printf("  |  %d.  %-20s %8d   |\n", i + 1, scores[i].name, scores[i].score);
    }
    printf("  +------------------------------------+\n");
}

/* ---------------------------------------------------------------
 *  SECTION 5 : ENEMY LOGIC
 * --------------------------------------------------------------- */
void clearEnemies(void) {
    int i;
    for (i = 0; i < MAX_ENEMIES; i++) enemies[i].active = 0;
}

int enemyAt(int x, int y) {
    int i;
    for (i = 0; i < MAX_ENEMIES; i++)
        if (enemies[i].active && enemies[i].x == x && enemies[i].y == y) return 1;
    return 0;
}

/* Create an enemy at the top. Armored ones become more common as levels rise. */
void spawnEnemy(int level) {
    int i, x = rand() % WIDTH;
    int armoredChance = (level < 2) ? 0 : 20 + 5 * level;   /* percent */
    if (armoredChance > 50) armoredChance = 50;
    if (enemyAt(x, 0)) return;

    for (i = 0; i < MAX_ENEMIES; i++) {
        if (!enemies[i].active) {
            enemies[i].x = x;
            enemies[i].y = 0;
            enemies[i].active = 1;
            if (rand() % 100 < armoredChance) {
                enemies[i].hp = 2;
                enemies[i].points = 25;
            } else {
                enemies[i].hp = 1;
                enemies[i].points = 10;
            }
            return;
        }
    }
}

/* Shoot up a column, damaging the LOWEST enemy there.
   Returns 0 = miss, 1 = armor cracked, 2 = destroyed (base points in *pts). */
int shootColumn(int column, int *pts) {
    int i, target = -1;
    for (i = 0; i < MAX_ENEMIES; i++) {
        if (enemies[i].active && enemies[i].x == column) {
            if (target == -1 || enemies[i].y > enemies[target].y) target = i;
        }
    }
    if (target == -1) return 0;

    enemies[target].hp--;
    if (enemies[target].hp > 0) return 1;

    *pts = enemies[target].points;
    enemies[target].active = 0;
    return 2;
}

/* Destroy every enemy on screen. Returns the score earned. */
int bombAll(int *count) {
    int i, total = 0;
    *count = 0;
    for (i = 0; i < MAX_ENEMIES; i++) {
        if (enemies[i].active) {
            total += enemies[i].points;
            enemies[i].active = 0;
            (*count)++;
        }
    }
    return total;
}

/* ---------------------------------------------------------------
 *  SECTION 6 : DRAWING
 * --------------------------------------------------------------- */
void printCell(char c) {
    switch (c) {
        case 'W': setColor(C_RED);     break;
        case 'M': setColor(C_MAGENTA); break;
        case 'm': setColor(C_YELLOW);  break;   /* damaged armored enemy */
        case 'A': setColor(C_CYAN);    break;
        default:  break;
    }
    putchar(c);
    if (c != ' ') setColor(C_RESET);
}

void drawScreen(const struct GameStats *st, int playerX) {
    char grid[HEIGHT][WIDTH];
    int i, x, y, mult;

    for (y = 0; y < HEIGHT; y++)
        for (x = 0; x < WIDTH; x++) grid[y][x] = ' ';

    for (i = 0; i < MAX_ENEMIES; i++) {
        if (!enemies[i].active) continue;
        if (enemies[i].points == 10)       grid[enemies[i].y][enemies[i].x] = 'W';
        else if (enemies[i].hp == 2)       grid[enemies[i].y][enemies[i].x] = 'M';
        else                               grid[enemies[i].y][enemies[i].x] = 'm';
    }
    grid[HEIGHT - 1][playerX] = 'A';

    mult = (st->combo > 0) ? 1 + (st->combo - 1) / 3 : 1;

    printf("\n");
    setColor(C_BOLD);
    printf(" SCORE %-6d LEVEL %-2d  LIVES ", st->score, st->level);
    setColor(C_RESET);
    setColor(C_RED);
    for (i = 0; i < st->lives; i++) printf("<3 ");
    for (; i < MAX_LIVES; i++)      printf(".  ");
    setColor(C_RESET);
    printf("\n BOMBS ");
    setColor(C_YELLOW);
    for (i = 0; i < st->bombs; i++) printf("(*) ");
    setColor(C_RESET);
    if (st->bombs == 0) printf("none");
    printf("   COMBO %d (x%d)\n", st->combo, mult);

    printf(" +"); printLine('-', WIDTH * 2 + 1); printf("+\n");
    for (y = 0; y < HEIGHT; y++) {
        printf(" | ");
        for (x = 0; x < WIDTH; x++) {
            printCell(grid[y][x]);
            putchar(' ');
        }
        printf("|\n");
    }
    printf(" +"); printLine('-', WIDTH * 2 + 1); printf("+\n");
}

void showTitle(int best) {
    printf("\n");
    setColor(C_CYAN);
    printf("            /\\\n");
    printf("           /  \\\n");
    printf("          /_/\\_\\\n");
    setColor(C_RESET);
    setColor(C_YELLOW);
    printf("  ====================================\n");
    printf("   S P A C E    S H O O T E R   v2.0\n");
    printf("        - Turn-Based Edition -\n");
    printf("  ====================================\n");
    setColor(C_RESET);
    printf("        Best score: %d\n\n", best);
}

void showInstructions(void) {
    printf("\n  ============= HOW TO PLAY =============\n\n");
    printf("   A = your ship       W = basic enemy (1 hit)\n");
    printf("                       M = armored enemy (2 hits)\n\n");
    printf("   Type a command and press Enter. You may type\n");
    printf("   up to 2 commands per turn, e.g.  ds\n\n");
    printf("     a = move left        d = move right\n");
    printf("     s = shoot            b = bomb\n");
    printf("     q = quit\n\n");
    printf("   * Shots hit the lowest enemy in your column.\n");
    printf("   * W = 10 pts, M = 25 pts.\n");
    printf("   * Hit enemies in a row for a COMBO: every 3\n");
    printf("     hits in a row raises your score multiplier.\n");
    printf("     A miss or a leaked enemy resets the combo.\n");
    printf("   * An enemy reaching the bottom costs a life.\n");
    printf("   * Kills may drop a bonus: extra life or bomb.\n");
    printf("   * Every %d points = next level (faster, harder).\n", POINTS_PER_LEVEL);
    printf("   * You have %d lives and %d bomb. Good luck, pilot!\n", START_LIVES, START_BOMBS);
}

/* ---------------------------------------------------------------
 *  SECTION 7 : THE GAME
 * --------------------------------------------------------------- */

/* A kill has a 12% chance to drop a bonus */
void maybeDropBonus(struct GameStats *st, char *msg) {
    if (rand() % 100 >= 12) return;
    if (rand() % 2 == 0) {
        if (st->lives < MAX_LIVES) { st->lives++; addMsg(msg, "BONUS: +1 life!  "); }
        else                       { st->score += 20; addMsg(msg, "BONUS: +20 points!  "); }
    } else {
        if (st->bombs < MAX_BOMBS) { st->bombs++; addMsg(msg, "BONUS: +1 bomb!  "); }
        else                       { st->score += 20; addMsg(msg, "BONUS: +20 points!  "); }
    }
}

void playGame(struct GameStats *st) {
    int playerX = WIDTH / 2;
    int running = 1;
    int i, k, r, pts, mult, actions, spawnCount, newLevel, count;
    char line[100];
    char msg[MSG_SIZE];

    memset(st, 0, sizeof(*st));
    st->level = 1;
    st->lives = START_LIVES;
    st->bombs = START_BOMBS;
    clearEnemies();

    while (running && st->lives > 0) {
        drawScreen(st, playerX);
        printf(" Command (a/d/s/b/q): ");
        fflush(stdout);
        if (!readLine(line, sizeof(line))) break;     /* input ended */

        msg[0] = '\0';
        actions = 0;

        /* ---- 1. PLAYER ACTIONS (max 2 per turn) ---- */
        for (k = 0; line[k] != '\0' && actions < 2; k++) {
            switch (line[k]) {
                case 'a': case 'A':
                    if (playerX > 0) playerX--;
                    actions++;
                    break;
                case 'd': case 'D':
                    if (playerX < WIDTH - 1) playerX++;
                    actions++;
                    break;
                case 's': case 'S':
                    st->shots++;
                    r = shootColumn(playerX, &pts);
                    if (r == 0) {
                        st->combo = 0;
                        addMsg(msg, "Missed.  ");
                    } else {
                        st->hits++;
                        st->combo++;
                        if (st->combo > st->maxCombo) st->maxCombo = st->combo;
                        if (r == 1) {
                            addMsg(msg, "Armor cracked!  ");
                        } else {
                            mult = 1 + (st->combo - 1) / 3;
                            st->score += pts * mult;
                            st->kills++;
                            addMsg(msg, "Destroyed! +%d", pts * mult);
                            if (mult > 1) addMsg(msg, " (x%d combo)", mult);
                            addMsg(msg, "  ");
                            maybeDropBonus(st, msg);
                        }
                    }
                    actions++;
                    break;
                case 'b': case 'B':
                    if (st->bombs > 0) {
                        st->bombs--;
                        st->score += bombAll(&count);
                        st->kills += count;
                        addMsg(msg, "BOOM! Bomb cleared %d enemies.  ", count);
                    } else {
                        addMsg(msg, "No bombs left!  ");
                    }
                    actions++;
                    break;
                case 'q': case 'Q':
                    running = 0;
                    actions = 2;
                    break;
                default:
                    break;
            }
        }
        if (!running) break;
        if (actions == 0) addMsg(msg, "No valid command - enemies advance!  ");

        /* ---- 2. LEVEL UP CHECK ---- */
        newLevel = st->score / POINTS_PER_LEVEL + 1;
        if (newLevel > st->level) {
            st->level = newLevel;
            addMsg(msg, "*** LEVEL UP! Now level %d ***  ", st->level);
        }

        /* ---- 3. ENEMIES ADVANCE ---- */
        for (i = 0; i < MAX_ENEMIES; i++) {
            if (!enemies[i].active) continue;
            enemies[i].y++;
            if (enemies[i].y >= HEIGHT - 1) {
                enemies[i].active = 0;
                st->lives--;
                st->combo = 0;
                addMsg(msg, "!! An enemy got through: -1 life !!  ");
            }
        }

        /* ---- 4. NEW ENEMIES ---- */
        st->turns++;
        if (st->level < 3)      spawnCount = (st->turns % 2 == 0) ? 1 : 0;
        else if (st->level < 6) spawnCount = 1;
        else                    spawnCount = (st->turns % 2 == 0) ? 2 : 1;
        for (i = 0; i < spawnCount; i++) spawnEnemy(st->level);

        /* ---- 5. REPORT WHAT HAPPENED ---- */
        if (msg[0] != '\0') {
            setColor(C_YELLOW);
            printf(" >> %s\n", msg);
            setColor(C_RESET);
        }
    }
}

void showGameOver(const struct GameStats *st) {
    int accuracy = (st->shots > 0) ? (st->hits * 100) / st->shots : 0;
    char accText[16];

    sprintf(accText, "%d%%", accuracy);
    printf("\n");
    setColor(C_RED);
    printf("  +====================================+\n");
    printf("  |            G A M E   O V E R       |\n");
    printf("  +====================================+\n");
    setColor(C_RESET);
    printf("  |  Final score      : %-14d |\n", st->score);
    printf("  |  Level reached    : %-14d |\n", st->level);
    printf("  |  Enemies destroyed: %-14d |\n", st->kills);
    printf("  |  Accuracy         : %-14s |\n", accText);
    printf("  |  Best combo       : %-14d |\n", st->maxCombo);
    printf("  |  Turns survived   : %-14d |\n", st->turns);
    printf("  +====================================+\n");
}

/* Ask for a name and record the score on the leaderboard */
void recordHighScore(int score) {
    char name[NAME_LEN];
    int i, rank;

    printf("\n  NEW HIGH SCORE!  Enter your name: ");
    fflush(stdout);
    if (!readLine(name, sizeof(name))) name[0] = '\0';
    for (i = 0; name[i] != '\0'; i++)
        if (name[i] == ' ') name[i] = '_';
    if (name[0] == '\0') strcpy(name, "Pilot");

    rank = addScore(name, score);
    printf("  You are ranked #%d on the leaderboard!\n", rank);
}

/* ---------------------------------------------------------------
 *  SECTION 8 : MAIN MENU
 * --------------------------------------------------------------- */
int main(void) {
    char line[100];
    int running = 1;
    struct GameStats stats;

    srand((unsigned)time(NULL));
    loadScores();

    while (running) {
        showTitle(scoreCount > 0 ? scores[0].score : 0);
        printf("   1. Play\n");
        printf("   2. How to play\n");
        printf("   3. Leaderboard\n");
        printf("   4. Colours: %s  (toggle)\n", useColor ? "ON " : "OFF");
        printf("   5. Exit\n\n");
        printf("  Choose an option (1-5): ");
        fflush(stdout);

        if (!readLine(line, sizeof(line))) break;     /* input ended */

        switch (line[0]) {
            case '1':
                playGame(&stats);
                showGameOver(&stats);
                if (isHighScore(stats.score)) recordHighScore(stats.score);
                break;
            case '2': showInstructions(); break;
            case '3': showLeaderboard();  break;
            case '4':
                useColor = !useColor;
                printf("  Colours are now %s.\n", useColor ? "ON" : "OFF");
                break;
            case '5': running = 0; break;
            default:  printf("  Invalid choice. Please enter 1-5.\n");
        }
    }

    printf("\n  Thanks for playing Space Shooter!\n");
    return 0;
}
