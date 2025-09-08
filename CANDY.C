#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#ifdef _WIN32
#include <conio.h>
#include <windows.h>
#else
#include <unistd.h>
#include <termios.h>
#include <sys/ioctl.h>
#include <fcntl.h> // For fcntl
#endif

#define WIDTH 60  // Increased width for better display
#define HEIGHT 25 // Increased height
#define CANDY_CHAR "O"
#define BOX_CHAR_SEGMENT "=" // Use a single segment for box char array access
#define BOX_WIDTH 10 // Width of the catcher box
#define CANDY_COLORS 6 // Red, Green, Yellow, Blue, Magenta, Cyan

// ANSI color codes for foreground text
const char* fg_colors[] = {
    "\033[0;31m", // Red
    "\033[0;32m", // Green
    "\033[0;33m", // Yellow
    "\033[0;34m", // Blue
    "\033[0;35m", // Magenta
    "\033[0;36m"  // Cyan
};
const char* reset = "\033[0m";
const char* bold = "\033[1m";
const char* cyan_bg = "\033[46m";
const char* yellow_fg_bold = "\033[1;33m";
const char* white_fg_bold = "\033[1;37m";
const char* green_fg_bold = "\033[1;32m";
const char* red_fg_bold = "\033[1;31m";

// Game states
typedef enum {
    GAME_MENU,
    GAME_PLAYING,
    GAME_LEVEL_UP,
    GAME_OVER
} GameState;

// Global game variables
int score;
int lifelines;
int current_level;
int candy_fall_speed; // Milliseconds delay
int level_target_scores[] = {5, 12, 20, 30, 45, 60, 80, 100, 125, 150, 180, 210, 240, 275, 310, 350, 400, 450, 500, 550};
int num_levels = sizeof(level_target_scores) / sizeof(level_target_scores[0]);

void clear_screen() {
#ifdef _WIN32
    system("cls");
#else
    printf("\033[2J\033[1;1H"); // Clear screen and move cursor to top-left
#endif
}

void gotoxy(int x, int y) {
#ifdef _WIN32
    COORD coord;
    coord.X = x;
    coord.Y = y;
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), coord);
#else
    printf("\033[%d;%dH", y + 1, x + 1);
#endif
}

// Custom kbhit (key-board hit) function
int kbhit_custom() {
#ifdef _WIN32
    return _kbhit();
#else
    struct termios oldt, newt;
    int ch;
    int oldf;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    oldf = fcntl(STDIN_FILENO, F_GETFL, 0);
    fcntl(STDIN_FILENO, F_SETFL, oldf | O_NONBLOCK);
    ch = getchar();
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    fcntl(STDIN_FILENO, F_SETFL, oldf);
    if(ch != EOF) {
        ungetc(ch, stdin);
        return 1;
    }
    return 0;
#endif
}

// Custom getch (get character) function
int getch_custom() {
#ifdef _WIN32
    return _getch();
#else
    struct termios oldt, newt;
    int ch;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    ch = getchar();
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    return ch;
#endif
}

void sleep_ms(int ms) {
#ifdef _WIN32
    Sleep(ms);
#else
    usleep(ms * 1000);
#endif
}

void play_catch_sound() {
#ifdef _WIN32
    Beep(900, 80); // High pitch, short duration
#else
    printf("\a"); // Terminal bell
#endif
}

void play_miss_sound() {
#ifdef _WIN32
    Beep(400, 150); // Lower pitch, longer duration
#else
    printf("\a"); // Terminal bell
#endif
}

void draw_game_area_border() {
    gotoxy(0, 2); // Start drawing border below header
    printf("%s+", white_fg_bold);
    for (int i = 0; i < WIDTH - 2; i++) {
        printf("-");
    }
    printf("+%s\n", reset);
    for (int y = 0; y < HEIGHT; y++) {
        gotoxy(0, y + 3); // Adjust Y for header
        printf("%s|%s", white_fg_bold, reset);
        gotoxy(WIDTH - 1, y + 3);
        printf("%s|%s\n", white_fg_bold, reset);
    }
    gotoxy(0, HEIGHT + 3); // Adjust Y for footer
    printf("%s+", white_fg_bold);
    for (int i = 0; i < WIDTH - 2; i++) {
        printf("-");
    }
    printf("+%s\n", reset);
}

void draw_board(int candy_x, int candy_y, int box_x, int candy_color) {
    clear_screen();

    // Header
    printf("%s%s", cyan_bg, bold);
    printf("   CANDY FALL FRENZY!   ");
    printf("%s%*s%s\n", reset, WIDTH - 24 - 1, "", reset); // Fill remaining space

    printf("%s", white_fg_bold);
    printf("LEVEL: %d/%d ", current_level + 1, num_levels);
    printf("SCORE: %d/%d ", score, level_target_scores[current_level]);
    printf("LIFELINES: ");
    for(int i = 0; i < lifelines; i++) {
        printf("%s%c%s ", red_fg_bold, 3, reset); // Heart symbol (ASCII 3)
    }
    printf("%*s%s\n", WIDTH - (30 + (current_level < 9 ? 1 : 0) + (score < 9 ? 1 : 0) + (level_target_scores[current_level] < 9 ? 1 : 0) + lifelines*2 + (num_levels < 9 ? 1 : 0) ) - 1 , "", reset); // Adjust for variable length

    draw_game_area_border();

    // Draw candy
    gotoxy(candy_x, candy_y + 3); // Adjust Y for header
    printf("%s%s%s", fg_colors[candy_color], CANDY_CHAR, reset);

    // Draw catcher box
    gotoxy(box_x, HEIGHT + 1); // Adjust Y to be inside the bottom border (Y+3 for header, -2 for border, -1 for box pos)
    printf("%s", yellow_fg_bold);
    for(int i = 0; i < BOX_WIDTH; i++) {
        printf("%s", BOX_CHAR_SEGMENT);
    }
    printf("%s", reset);

    gotoxy(0, HEIGHT + 4); // Position cursor below the game area for potential messages/input
}

void show_start_menu() {
    clear_screen();
    gotoxy(WIDTH / 2 - 10, HEIGHT / 2 - 3);
    printf("%s%sWELCOME TO CANDY FALL FRENZY!%s", cyan_bg, bold, reset);
    gotoxy(WIDTH / 2 - 12, HEIGHT / 2 - 1);
    printf("       %sControls:%s 'A'/'D' to move%s", green_fg_bold, yellow_fg_bold, reset);
    gotoxy(WIDTH / 2 - 12, HEIGHT / 2);
    printf("       %sExit:%s 'X'%s", green_fg_bold, yellow_fg_bold, reset);
    gotoxy(WIDTH / 2 - 15, HEIGHT / 2 + 2);
    printf("Press %s'S'%s to start the game or %s'Q'%s to quit.%s", green_fg_bold, reset, red_fg_bold, reset, reset);

    while (1) {
        if (kbhit_custom()) {
            char ch = getch_custom();
            if (ch == 's' || ch == 'S') {
                return; // Start game
            } else if (ch == 'q' || ch == 'Q') {
                exit(0); // Quit game
            }
        }
        sleep_ms(100);
    }
}

void show_level_up_screen() {
    clear_screen();
    gotoxy(WIDTH / 2 - 10, HEIGHT / 2 - 2);
    printf("%s%sLEVEL UP! You reached Level %d!%s", green_fg_bold, bold, current_level + 1, reset);
    gotoxy(WIDTH / 2 - 15, HEIGHT / 2);
    printf("Score needed for next level: %s%d%s%s", yellow_fg_bold, level_target_scores[current_level], reset, reset);
    gotoxy(WIDTH / 2 - 12, HEIGHT / 2 + 2);
    printf("Press any key to continue...%s", reset);
    getch_custom();
}

void show_game_over_screen() {
    clear_screen();
    gotoxy(WIDTH / 2 - 10, HEIGHT / 2 - 3);
    printf("%s%sGAME OVER!%s", red_fg_bold, bold, reset);
    gotoxy(WIDTH / 2 - 12, HEIGHT / 2 - 1);
    printf("Final Level: %s%d%s", yellow_fg_bold, current_level + 1, reset);
    gotoxy(WIDTH / 2 - 12, HEIGHT / 2);
    printf("Final Score: %s%d%s", yellow_fg_bold, score, reset);
    gotoxy(WIDTH / 2 - 15, HEIGHT / 2 + 2);
    printf("Press any key to exit or 'R' to restart.%s", reset);

    while (1) {
        if (kbhit_custom()) {
            char ch = getch_custom();
            if (ch == 'r' || ch == 'R') {
                // Reset game variables and restart
                score = 0;
                lifelines = 3;
                current_level = 0;
                candy_fall_speed = 150; // Initial speed
                return;
            } else {
                exit(0);
            }
        }
        sleep_ms(100);
    }
}

int main() {
    srand(time(NULL));

    GameState state = GAME_MENU;
    int candy_x, candy_y;
    int box_x;
    int candy_color;

    // Initial game setup (will be reset if restarting from Game Over)
    score = 0;
    lifelines = 3;
    current_level = 0;
    candy_fall_speed = 150; // Initial speed in ms

    while (1) {
        switch (state) {
            case GAME_MENU:
                show_start_menu();
                state = GAME_PLAYING;
                // Initialize game variables for first play
                candy_x = rand() % (WIDTH - 2) + 1;
                candy_y = 0;
                box_x = WIDTH / 2 - BOX_WIDTH / 2;
                candy_color = rand() % CANDY_COLORS;
                break;

            case GAME_PLAYING:
                draw_board(candy_x, candy_y, box_x, candy_color);

                // Move candy
                candy_y++;

                // Check input
                if (kbhit_custom()) {
                    char ch = getch_custom();
                    if (ch == 'a' || ch == 'A') {
                        if (box_x > 1) box_x--; // Keep inside border
                    } else if (ch == 'd' || ch == 'D') {
                        if (box_x < WIDTH - BOX_WIDTH - 1) box_x++; // Keep inside border
                    } else if (ch == 'x' || ch == 'X') {
                        state = GAME_OVER;
                        break;
                    }
                }

                // Collision
                if (candy_y >= HEIGHT - 1) { // Candy reaches the bottom of the game area
                    if (candy_x >= box_x && candy_x < box_x + BOX_WIDTH) {
                        score++;
                        play_catch_sound();
                        if (current_level < num_levels - 1 && score >= level_target_scores[current_level]) {
                            current_level++;
                            candy_fall_speed -= 10; // Increase difficulty
                            if (candy_fall_speed < 50) candy_fall_speed = 50; // Cap max speed
                            state = GAME_LEVEL_UP;
                            break;
                        }
                    } else {
                        lifelines--;
                        play_miss_sound();
                        if (lifelines <= 0) {
                            state = GAME_OVER;
                            break;
                        }
                    }
                    // Reset candy for next fall
                    candy_x = rand() % (WIDTH - 2) + 1;
                    candy_y = 0;
                    candy_color = rand() % CANDY_COLORS;
                }
                sleep_ms(candy_fall_speed);
                break;

            case GAME_LEVEL_UP:
                show_level_up_screen();
                state = GAME_PLAYING;
                // Reinitialize candy position after level up
                candy_x = rand() % (WIDTH - 2) + 1;
                candy_y = 0;
                candy_color = rand() % CANDY_COLORS;
                break;

            case GAME_OVER:
                show_game_over_screen();
                // If the user chose to restart, show_game_over_screen resets variables and returns
                // We then transition back to GAME_MENU to allow starting fresh.
                state = GAME_MENU;
                break;
        }
    }

    return 0;
}
