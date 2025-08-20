#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <windows.h>
#include <stdbool.h>

#include "colors.h"

#pragma region Defines

#define width_console 150
#define width_game 42
//#define width_game 7
#define width_start (width_console/2) - (width_game/2)
#define height_console 40
#define height_game 20
//#define height_game 7
#define height_start (height_console/2) - (height_game/2)
#define max_size (height_game - 2) * (width_game - 2) + 1
#define slow 200
#define normal 100
#define fast 50

#define isUp (GetAsyncKeyState(0x26) & 0x8000)
#define isW (GetAsyncKeyState(0x57) & 0x8000)
#define isDown (GetAsyncKeyState(0x28) & 0x8000)
#define isS (GetAsyncKeyState(0x53) & 0x8000)
#define isLeft (GetAsyncKeyState(0x25) & 0x8000)
#define isA (GetAsyncKeyState(0x41) & 0x8000)
#define isRight (GetAsyncKeyState(0x27) & 0x8000)
#define isD (GetAsyncKeyState(0x44) & 0x8000)
#define isSpace (GetAsyncKeyState(0x20) & 0x8000)
#define isEscape (GetAsyncKeyState(0x1B) & 0x8000)

#define MAX_DEFAULT_FRUITS 20
#define MAX_SPAWN_FRUITS 10
bool eaten = 0, win = 0, not_move = false;
int moves = 0, fruit_count = 1, default_fruit_count = 1, speed = normal;

#pragma endregion

#pragma region Structs
static char* color_object[] = { FLOOR, WALL, SNAKE_HEAD, SNAKE_BODY, SNAKE_TAIL, WALL };
static char* color_fruit[] = { APPLE, TANGERINE, GRAPE, BANANA, LIME, BERRY, WALL };
static char* fruit_name[] = { "Apple", "Orange", "Grape", "Banana", "Lime", "Berry", "Wall" };
static char* color_fruit_text[] = { APPLE_TEXT, TANGERINE_TEXT, GRAPE_TEXT, BANANA_TEXT, LIME_TEXT, BERRY_TEXT, WALL_TEXT };

enum Objects { floor, wall, snake, body_type, food, tail };
enum Fruits { apple, tangerine, grape, banana, lime, berry, wall_fruit, fruit_size };
enum Direction { STOP, UP, DOWN, LEFT, RIGHT } DIR = STOP;

struct Object { enum Objects type;}; 
struct Object map[height_game][width_game];
struct Position { int x, y; };

struct BodyPart{struct Position pos; int number;};

struct Snake{
    int length;
    struct Position body[max_size];
    struct Position head;
    struct Position tail;
    struct Position next;
    enum Fruits last_eaten;
    int times_eaten[fruit_size];
} player = {.length = 0};

struct Fruit{
    struct Position pos;
    enum Fruits type;
    bool active; // whether the fruit is currently on the map
    bool effect_active;
    int effect_duration; // in moves
    int effect_start; // value of the effect, e.g., speed increase
    int effect_end;
    bool enabled;
} fruit[MAX_DEFAULT_FRUITS];
#pragma endregion

void gotoxy(int x, int y) {
    COORD pos = { (SHORT)x + 1, (SHORT)y };
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), pos);
}

void screen_pos() {
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &csbi);
    int width = csbi.srWindow.Right - csbi.srWindow.Left + 1;
    int height = csbi.srWindow.Bottom - csbi.srWindow.Top + 1;

    if (width < width_console || height < height_console) {
        char command[100];
        sprintf(command, "mode con cols=%d lines=%d", width_console, height_console-3);
        system(command);
    }

    int pixel_width = width_console * 8;
    int pixel_height = height_console * 16;
    int posX = (GetSystemMetrics(SM_CXSCREEN) - pixel_width) / 2;
    int posY = (GetSystemMetrics(SM_CYSCREEN) - pixel_height) / 2;
    HWND consoleWindow = GetConsoleWindow();
    SetWindowPos(consoleWindow, NULL, posX, posY, pixel_width, pixel_height, SWP_NOZORDER);
    SetConsoleTitle("Snake!");
}

int fruit_weights[fruit_size] = {20,10,3,5,30,5,1};
int pick_fruit() {
    int total = 0, r, sum = 0;
    for (int j = 0; j < fruit_size; j++) total += fruit_weights[j];
    r = rand() % total;
    for (int j = 0; j < fruit_size; j++)
        if ((sum += fruit_weights[j]) > r) return j;
    return 0;
}

void fruit_pos(int i){
    int x, y, attempts = 0;
    if(!fruit[i].active) {
        do {
            x = rand() % (width_game - 2) + 1; // random x position
            y = rand() % (height_game - 2) + 1; // random y position
            attempts++;
            if (attempts == 100)return;
        } while (map[y][x].type != floor || map[y][x].type == tail);
        fruit[i].pos.x = x;
        fruit[i].pos.y = y;
        fruit[i].active = true;
        fruit[i].type = pick_fruit(); // random fruit type
        map[y][x].type = food;
        gotoxy(fruit[i].pos.x + width_start,
               fruit[i].pos.y + height_start);
        printf("%s ", color_fruit[fruit[i].type]);
    }
}

void remove_fruit(int idx) {
    map[fruit[idx].pos.y][fruit[idx].pos.x].type = floor;
    for (int j = idx; j < fruit_count - 1; j++) {
        fruit[j] = fruit[j + 1];
    }
    fruit_count--;
    if (fruit_count >= 0 && fruit_count < MAX_DEFAULT_FRUITS) {
        fruit[fruit_count].active = false;
    }
}


void fruit_eat(int i);
void random_teleport_fruit(int i){
    int j;
    if (fruit_count > 1) {
        not_move = true;

        // 1. Snake walks normally
        player.body[0] = player.head;
        map[player.body[0].y][player.body[0].x].type = body_type;
        gotoxy(player.body[0].x + width_start, player.body[0].y + height_start);
        printf(SNAKE_BODY" ");

        player.head = player.next;
        map[player.head.y][player.head.x].type = snake;
        gotoxy(player.head.x + width_start, player.head.y + height_start);
        printf(SNAKE_HEAD" ");

        for (j = player.length; j > 0; j--) {
            player.body[j] = player.body[j - 1];
        }

        player.tail = player.body[player.length];
        map[player.tail.y][player.tail.x].type = floor;
        gotoxy(player.tail.x + width_start, player.tail.y + height_start);
        printf(FLOOR" ");
        // 2. Choses random fruit
        int random_fruit;
        do {
            random_fruit = rand() % fruit_count;
        } while (random_fruit == i);

        enum Fruits second_fruit_type = fruit[random_fruit].type;
        struct Position dest = fruit[random_fruit].pos;

        remove_fruit(random_fruit);
        // 4. Moves snake to fruit
        player.body[0] = player.head;
        map[player.body[0].y][player.body[0].x].type = body_type;
        gotoxy(player.body[0].x + width_start, player.body[0].y + height_start);
        printf(SNAKE_BODY" ");

        player.head = dest;
        map[player.head.y][player.head.x].type = snake;
        gotoxy(player.head.x + width_start, player.head.y + height_start);
        printf(SNAKE_HEAD" ");

        for (j = player.length; j > 0; j--) {
            player.body[j] = player.body[j - 1];
        }

        player.tail = player.body[player.length];
        map[player.tail.y][player.tail.x].type = floor;
        gotoxy(player.tail.x + width_start, player.tail.y + height_start);
        printf(FLOOR" ");
        // 5. Applies the effect of the second fruit
        fruit_eat(random_fruit);
        // 6. Update fruits in map
        fruit_pos(i);
        if (fruit_count < MAX_DEFAULT_FRUITS) {
            fruit_pos(fruit_count);
            fruit_count++;
        }
    } else {
        if (default_fruit_count < MAX_DEFAULT_FRUITS)
            default_fruit_count += 1;
        for (int k = 0; k < 1 && fruit_count < MAX_DEFAULT_FRUITS; k++) {
            fruit_pos(fruit_count);
            fruit_count++;
        }
    }
}

void redraw_map();
void fruit_eat(int i) {
    int j,k;
    player.last_eaten = fruit[i].type;
    player.times_eaten[player.last_eaten]++;
    remove_fruit(i);
    switch (player.last_eaten) {
        case apple: // nothing
            break;
        case tangerine: // increase speed
            if (speed > fast) speed -= 5;
            break;
        case grape: // teleport snake to a random fruit
            redraw_map();
            random_teleport_fruit(i);
            break;
        case banana: // add 5 fruits to the map
            for ( k = 0; k < 5 && fruit_count < MAX_DEFAULT_FRUITS; k++) {
                fruit_pos(fruit_count);
                fruit_count++;
            }
            break;
        case lime:  // invert controls
            fruit[lime].effect_duration += 20;
            fruit[lime].effect_start = moves;
            fruit[lime].effect_end = fruit[lime].effect_start + fruit[lime].effect_duration;
            fruit[lime].enabled = true;
            break;
        case berry: // increase default fruit count
            if (default_fruit_count < MAX_SPAWN_FRUITS)
                default_fruit_count += 1;
            for ( k = 0; k < 2 && fruit_count < MAX_SPAWN_FRUITS; k++) {
                fruit_pos(fruit_count);
                fruit_count++;
            }
            break;
        case wall_fruit: // enables wall passing
            fruit[wall_fruit].enabled = true;
            fruit_weights[wall_fruit] = 0;
    }
    if (fruit_count < default_fruit_count && fruit_count < MAX_SPAWN_FRUITS) {
        fruit_pos(fruit_count);
        fruit_count++;
    }
    
}

void start_map(){
    int x, y, i;
    printf("\33[?25l"); // some com o mouse
    printf("\x1b[2J\x1b[H");    // limpa a tela
    
    for (y = 0; y < height_game; y++) { // start walls and floor
        for (x = 0; x < width_game; x++) {
            if (y == 0 || y == height_game - 1 || x == 0 || x == width_game - 1) {
                map[y][x].type = wall;
            } else {
                map[y][x].type = floor;
            }
        }
    }
    
    player.head.x = width_game / 2;
    player.head.y = height_game / 2;
    player.body[0] = player.head;
    map[player.head.y][player.head.x].type = snake;
    for(i = 0; i < fruit_count; i++) {
        fruit_pos(i);
    }

    gotoxy(-1, 0),printf(FLOOR);
    for (y = 0; y < height_console; y++) { // redraw map
        for (x = 0; x < width_console; x++) {
            printf(" ");
        }
        printf("\n");
    }

    gotoxy(width_start,height_start);
    for (y = 0; y < height_game; y++) {
        for (x = 0; x < width_game; x++) {
            if (map[y][x].type == food) {
                int fruit_index = -1;
                for (int f = 0; f < fruit_count; f++) {
                    if (fruit[f].active && fruit[f].pos.x == x && fruit[f].pos.y == y) fruit_index = f;
                }
                printf("%s ", color_fruit[fruit_index != -1 ? fruit[fruit_index].type : 0]);
            } else {
                printf("%s ", color_object[map[y][x].type]);
            }
        }
        gotoxy(width_start, height_start + y +1);
    }

    for(i = 0; i < fruit_size; i++) {
        if (i < wall_fruit) {
            gotoxy(10, i + height_start+1); // left
            printf(FLOOR"%s%s:\t%.3d\t\t", color_fruit_text[i], fruit_name[i], player.times_eaten[i]);
        } else {
            gotoxy(10 + width_start + width_game, i + height_start+1 - wall_fruit);  // right
            if (fruit[i].enabled){
                printf(FLOOR "%s%s: %sACTIVATED", color_fruit_text[i], fruit_name[i], TITLE);
            } else{
                printf(FLOOR "%s%s: %sINACTIVE   ", INACTIVE, fruit_name[i], WRONG);
            }
        }
    }

}

void redraw_map() {
    int i;
    if(eaten){
        for(i = 0; i < fruit_size; i++) {
            if (i < wall_fruit) {
                if(i == player.last_eaten && !fruit[i].enabled) {
                    gotoxy(10, i + height_start+1); // left
                    printf(FLOOR"%s%s:\t%.3d\t\t", color_fruit_text[i], fruit_name[i], player.times_eaten[i]);
                }
            } else {
                gotoxy(10 + width_start + width_game, i + height_start+1 - wall_fruit);  // right
                if (fruit[i].enabled){
                    printf(FLOOR "%s%s: %sACTIVATED", color_fruit_text[i], fruit_name[i], TITLE);
                } else{
                    printf(FLOOR "%s%s: %sINACTIVE   ", INACTIVE, fruit_name[i], WRONG);
                }
            }
        }
    } else {
        for(i = 0; i < wall_fruit; i++) {
            if (fruit[i].enabled || (fruit[i].effect_end == moves)) {
                gotoxy(10, i + height_start+1);
                printf(FLOOR"%s%s:\t%.3d\tMoves left: %.3d", color_fruit_text[i], fruit_name[i], player.times_eaten[i], fruit[i].effect_duration);
            }
        }
    }
    
    gotoxy(width_start, height_game + height_start);
    printf(RESET "%sScore: %.4d\tMoves: %.5d\tCurrent Fruits:%.2d\n", STATS, player.length, moves, fruit_count);
    gotoxy(width_start, height_game + height_start + 1);
    printf("Speed: %.3d\tMax Fruits:%.2d%s", speed, default_fruit_count, RESET);
    eaten = false, not_move = false;
}

void move_snake(int i){
    player.body[0] = player.head;
    if (eaten && !not_move) {
        if (player.length == 1){
            player.tail = player.body[0];
            map[player.tail.y][player.tail.x].type = tail;
            player.head = player.next;
            map[player.head.y][player.head.x].type = snake;
            gotoxy(player.tail.x+width_start, player.tail.y+height_start);
            printf(SNAKE_TAIL" ");
        }
        if (player.length > 1){
            map[player.tail.y][player.tail.x].type = floor;
            gotoxy(player.tail.x+width_start, player.tail.y+height_start);
            printf(FLOOR" ");
            for(i = player.length; i > 0; i--) {
                player.body[i] = player.body[i - 1];
            }
            player.tail = player.body[player.length-1];
            map[player.head.y][player.head.x].type = body_type;
            player.head = player.next;
            map[player.head.y][player.head.x].type = snake;
            gotoxy(player.body[0].x+width_start, player.body[0].y+height_start);
            printf(SNAKE_BODY" ");
        }
        
    } else if (!eaten && !not_move) {
        if (player.length == 0){
            map[player.body[0].y][player.body[0].x].type = floor;
            player.head = player.next;
            map[player.head.y][player.head.x].type = snake;
            gotoxy(player.body[0].x+width_start, player.body[0].y+height_start);
            printf(FLOOR" ");
        }
        else if (player.length == 1){
            map[player.tail.y][player.tail.x].type = floor;
            gotoxy(player.tail.x+width_start, player.tail.y+height_start);
            printf(FLOOR" ");
            player.tail = player.body[0];
            map[player.tail.y][player.tail.x].type = tail;
            player.head = player.next;
            map[player.head.y][player.head.x].type = snake;
            gotoxy(player.tail.x+width_start, player.tail.y+height_start);
            printf(SNAKE_TAIL" ");
        }
        else if (player.length > 1){
            map[player.tail.y][player.tail.x].type = floor;
            gotoxy(player.tail.x+width_start, player.tail.y+height_start);
            printf(FLOOR" ");
            for(i = player.length; i > 0; i--) {
                player.body[i] = player.body[i - 1];
            }
            player.tail = player.body[player.length];
            map[player.tail.y][player.tail.x].type = tail;
            gotoxy(player.tail.x+width_start, player.tail.y+height_start);
            printf(SNAKE_TAIL" ");
            map[player.head.y][player.head.x].type = body_type;
            player.head = player.next;
            map[player.head.y][player.head.x].type = snake;
            gotoxy(player.body[0].x+width_start, player.body[0].y+height_start);
            printf(SNAKE_BODY" ");
        }
    }
    gotoxy(player.head.x+width_start, player.head.y+height_start);
    printf(SNAKE_HEAD" ");
}

void player_movement(){
    int x, y, i;
    
    if (DIR == STOP) return;

    player.next = player.head;
    
    if (!fruit[wall_fruit].enabled) {
        switch (DIR){
            case UP: player.next.y--; break;
            case DOWN: player.next.y++; break;
            case LEFT: player.next.x--; break;
            case RIGHT: player.next.x++; break;
        }

        enum Objects next_type = map[player.next.y][player.next.x].type;
        if (next_type == wall || next_type == body_type) {DIR = STOP; return;} 
    } else{

        switch (DIR) {
            case UP:
                if (player.next.y == 1) {
                    player.next.y = height_game - 2;
                } else {
                    player.next.y--;
                }
                break;
            case DOWN:
                if (player.next.y == height_game - 2) {
                    player.next.y = 1;
                } else {
                    player.next.y++;
                }
                break;
            case LEFT:
                if (player.next.x == 1) {
                    player.next.x = width_game - 2;
                } else {
                    player.next.x--;
                }
                break;
            case RIGHT:
                if (player.next.x == width_game - 2) {
                    player.next.x = 1;
                } else {
                    player.next.x++;
                }
                break;
        }
        enum Objects next_type = map[player.next.y][player.next.x].type;
        if (next_type == body_type) {DIR = STOP; return;} 
    }
    
    for ( i = 0; i < fruit_count;i++) {
        if (fruit[i].active && player.next.x == fruit[i].pos.x && player.next.y == fruit[i].pos.y) {
            player.length++;
            eaten = true;
            fruit_eat(i);
            break;
        }
    }
    for ( i = 0; i < fruit_size; i++){
        if (fruit[i].enabled && (i < wall_fruit)){
            fruit[i].effect_duration--;
            if (fruit[i].effect_duration == 0) fruit[i].enabled = false;
        }
    }
    move_snake(i);
    gotoxy(width_start, height_start);
    printf(WALL" "); 
    moves++;
}

DWORD WINAPI movement(LPVOID lpParam) {
    while (!win) {
        if(!fruit[lime].enabled){
            if (isUp || isW) DIR = UP;
            else if (isDown || isS) DIR = DOWN;
            else if (isLeft || isA) DIR = LEFT;
            else if (isRight || isD) DIR = RIGHT;
            else if (isSpace) DIR = STOP;
            else if (isEscape) {
            HWND hwnd = GetConsoleWindow();
            if (hwnd) {
                PostMessage(hwnd, WM_CLOSE, 0, 0);
            }
            ExitProcess(0);
            }
        } else {
            if (isUp || isW) DIR = DOWN;
            else if (isDown || isS) DIR = UP;
            else if (isLeft || isA) DIR = RIGHT;
            else if (isRight || isD) DIR = LEFT;
            else if (isSpace) DIR = STOP;
            else if (isEscape) {
            HWND hwnd = GetConsoleWindow();
            if (hwnd) {
                PostMessage(hwnd, WM_CLOSE, 0, 0);
            }
            ExitProcess(0);
            }
        }
        Sleep(10);
    }
    return 0;
}

int main(){
    srand(time(NULL));
    screen_pos();
    HANDLE MovementThread = CreateThread(NULL, 0, movement, NULL, 0, NULL);
    start_map();

    while(!win){
        player_movement();
        redraw_map();
        Sleep(speed);
        if(player.length+1 == max_size - 1) {
            win = true;
            break;
        }
    }

    WaitForSingleObject(MovementThread, INFINITE);
    CloseHandle(MovementThread);

    gotoxy(width_start, height_console);
    printf(TITLE"CONGRATULATIONS!!! YOU WIN!!! Moves used: %d%s", moves, RESET);
}