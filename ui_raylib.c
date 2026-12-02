#define _POSIX_C_SOURCE 200809L
#include "ui_raylib.h"

#include <pthread.h>
#include <stdatomic.h>
#include <math.h>
#include <stdio.h>
#include <time.h>

#include "raylib.h"
#include "raymath.h"
#include "board.h"
#include "monte_carlo.h"
#include "rules.h"

#define WINDOW_MIN_WIDTH 900
#define WINDOW_MIN_HEIGHT 650

typedef struct {
    HexBoard board;
    unsigned threads;
    uint64_t simulations;
    uint64_t seed;
    HexMoveStat best;
    int success;
    atomic_int done;
} SearchTask;

typedef struct {
    float radius;
    float step_x;
    float step_y;
    float board_width;
    float board_height;
    Vector2 origin;
} BoardLayout;

static const Color WOOD_DARK = {91, 45, 22, 255};
static const Color WOOD_MID = {145, 77, 36, 255};
static const Color WOOD_LIGHT = {190, 116, 58, 255};
static const Color WOOD_GRAIN = {219, 157, 91, 72};
static const Color TILE_BASE = {203, 137, 66, 255};
static const Color TILE_LIGHT = {237, 184, 104, 255};
static const Color TILE_EDGE = {126, 71, 34, 255};
static const Color STONE_BLACK = {25, 29, 34, 255};
static const Color STONE_WHITE = {229, 235, 239, 255};

static void *search_run(void *arg) {
    SearchTask *task = arg;
    // La búsqueda corre aparte para que la ventana siga respondiendo.
    task->success = hex_monte_carlo_best_move(&task->board, HEX_COMPUTER,
        task->simulations, task->threads, task->seed, &task->best, NULL, 0);
    atomic_store(&task->done, 1);
    return NULL;
}

// Calcula dónde van las casillas y cuánto espacio puede ocupar el tablero.
static BoardLayout calculate_layout(int size, int screen_width, int screen_height) {
    const float margin_x = 28.0f;
    const float margin_top = 82.0f;
    const float margin_bottom = 42.0f;
    const float frame_radius = 1.25f;
    // El tablero se inclina; por eso su esquina ocupa más espacio que una cuadrícula recta.
    const float footprint_w = 1.5f * (size - 1) + 2.0f;
    const float footprint_h = 2.5980762f * (size - 1) + 2.0f;
    const float available_width = (float)screen_width - margin_x * 2.0f;
    const float available_height = (float)screen_height - margin_top - margin_bottom;
    float radius_x = available_width / (footprint_w + frame_radius * 2.0f);
    float radius_y = available_height / (footprint_h + frame_radius * 2.0f);
    float radius = fminf(radius_x, radius_y);
    radius = fminf(radius, 36.0f);

    BoardLayout layout = {0};
    layout.radius = radius;
    layout.step_x = 1.5f * radius;
    layout.step_y = sqrtf(3.0f) * radius;
    layout.board_width = 2.0f * radius + (size - 1) * layout.step_x;
    layout.board_height = 2.0f * radius + (size - 1) * (layout.step_y + layout.step_y * 0.5f);
    float area_left = margin_x;
    float area_width = (float)screen_width - margin_x * 2.0f;
    float area_top = margin_top;
    float area_height = (float)screen_height - margin_top - margin_bottom;
    float area_center_x = area_left + area_width * 0.5f;
    float area_center_y = area_top + area_height * 0.5f;
    layout.origin = (Vector2){area_center_x - layout.board_width * 0.5f,
                              area_center_y - layout.board_height * 0.5f};
    return layout;
}

static Vector2 cell_center(const BoardLayout *layout, int row, int col) {
    // Cada columna también baja un poco para formar el rombo de Hex.
    return (Vector2){layout->origin.x + layout->radius + col * layout->step_x,
                     layout->origin.y + layout->radius + row * layout->step_y +
                         col * layout->step_y * 0.5f};
}

static void draw_wood_frame(Rectangle frame) {
    // Varias capas de color hacen que el borde parezca una pieza de madera.
    DrawRectangleRounded((Rectangle){frame.x + 7, frame.y + 9, frame.width, frame.height},
                         0.055f, 12, (Color){38, 23, 15, 110});
    DrawRectangleRounded(frame, 0.055f, 12, WOOD_DARK);
    DrawRectangleRounded((Rectangle){frame.x + 5, frame.y + 5, frame.width - 10, frame.height - 10},
                         0.045f, 12, WOOD_LIGHT);
    DrawRectangleRounded((Rectangle){frame.x + 11, frame.y + 11, frame.width - 22, frame.height - 22},
                         0.035f, 10, WOOD_DARK);
    DrawRectangleRounded((Rectangle){frame.x + 17, frame.y + 17, frame.width - 34, frame.height - 34},
                         0.025f, 8, WOOD_MID);
    DrawRectangleRounded((Rectangle){frame.x + 21, frame.y + 21, frame.width - 42, frame.height - 42},
                         0.02f, 6, (Color){116, 62, 31, 255});

    for (int i = 0; i < 9; ++i) {
        float x = frame.x + 26.0f;
        float y = frame.y + 28.0f + i * ((frame.height - 56.0f) / 8.0f);
        DrawLineEx((Vector2){x, y}, (Vector2){frame.x + frame.width - 26.0f, y + 1.0f},
                   1.0f, WOOD_GRAIN);
    }
    DrawRectangleRoundedLinesEx(frame, 0.055f, 12, 3.0f, (Color){222, 164, 98, 255});
}

static void draw_stone(Vector2 center, float radius, int is_white) {
    // Sombra y brillo ayudan a distinguir las fichas del dibujo plano del tablero.
    Color stone = is_white ? STONE_WHITE : STONE_BLACK;
    Color shadow = is_white ? (Color){65, 52, 40, 120} : (Color){0, 0, 0, 150};
    Color shine = is_white ? (Color){255, 255, 255, 190} : (Color){148, 159, 170, 150};
    DrawCircleV((Vector2){center.x + radius * 0.10f, center.y + radius * 0.16f}, radius * 0.78f, shadow);
    DrawCircleV(center, radius * 0.76f, (Color){31, 27, 24, 255});
    DrawCircleV(center, radius * 0.69f, stone);
    DrawCircleV((Vector2){center.x - radius * 0.20f, center.y - radius * 0.23f}, radius * 0.19f, shine);
    DrawCircleLines((int)center.x, (int)center.y, radius * 0.69f,
                    is_white ? (Color){178, 187, 194, 255} : (Color){9, 12, 15, 255});
}

static void draw_tile(const BoardLayout *layout, int row, int col, char cell,
                      int hovered, int winner_cell) {
    Vector2 center = cell_center(layout, row, col);
    float radius = layout->radius * 0.96f;
    Vector2 shadow_center = {center.x + 2.0f, center.y + 3.0f};
    DrawPoly(shadow_center, 6, radius, 30.0f, (Color){71, 39, 21, 130});
    DrawPoly(center, 6, radius, 30.0f, TILE_EDGE);
    DrawPoly(center, 6, radius * 0.91f, 30.0f,
             hovered ? TILE_LIGHT : TILE_BASE);
    DrawPoly((Vector2){center.x - radius * 0.04f, center.y - radius * 0.08f},
             6, radius * 0.70f, 30.0f, (Color){225, 160, 81, 255});
    DrawPoly((Vector2){center.x - radius * 0.07f, center.y - radius * 0.17f},
             6, radius * 0.57f, 30.0f, hovered ? (Color){246, 201, 130, 255} : TILE_LIGHT);
    DrawPolyLinesEx(center, 6, radius * 0.96f, 30.0f, 1.2f, (Color){103, 55, 27, 255});
    if (winner_cell) {
        DrawPolyLinesEx(center, 6, radius * 0.83f, 30.0f, 3.0f, (Color){255, 236, 156, 255});
    }
    if (cell == HEX_HUMAN) draw_stone(center, radius * 0.52f, 0);
    else if (cell == HEX_COMPUTER) draw_stone(center, radius * 0.52f, 1);
}

static void draw_arrow(Vector2 from, Vector2 to, Color color, float thickness) {
    DrawLineEx(from, to, thickness, color);
    Vector2 direction = Vector2Normalize(Vector2Subtract(to, from));
    Vector2 side = {-direction.y, direction.x};
    Vector2 tip = to;
    Vector2 base = Vector2Subtract(tip, Vector2Scale(direction, thickness * 2.8f));
    Vector2 left = Vector2Add(base, Vector2Scale(side, thickness * 1.5f));
    Vector2 right = Vector2Subtract(base, Vector2Scale(side, thickness * 1.5f));
    DrawTriangle(tip, left, right, color);
}

static void draw_board(const HexBoard *board, const BoardLayout *layout,
                       int searching, HexResult result) {
    const float radius = layout->radius;
    Vector2 top_left = cell_center(layout, 0, 0);
    Vector2 top_right = cell_center(layout, 0, board->size - 1);
    Vector2 bottom_left = cell_center(layout, board->size - 1, 0);
    Vector2 bottom_right = cell_center(layout, board->size - 1, board->size - 1);
    Color human_edge = (Color){24, 25, 27, 255};
    Color computer_edge = (Color){247, 245, 237, 255};

    Rectangle frame = {
        layout->origin.x - radius * 1.25f,
        layout->origin.y - radius * 1.25f,
        layout->board_width + radius * 2.50f,
        layout->board_height + radius * 2.50f
    };
    draw_wood_frame(frame);

    // El centro queda en tonos cálidos para combinar con el marco.
    DrawRectangleRounded((Rectangle){frame.x + 24, frame.y + 24,
        frame.width - 48, frame.height - 48}, 0.025f, 8, (Color){174, 101, 45, 255});
    for (int stripe = 0; stripe < 7; ++stripe) {
        float y = frame.y + 28.0f + stripe * ((frame.height - 56.0f) / 6.0f);
        DrawLineEx((Vector2){frame.x + 26.0f, y},
                   (Vector2){frame.x + frame.width - 26.0f, y + 1.0f}, 1.0f,
                   (Color){231, 165, 92, 55});
    }

    // Las bandas muestran qué bordes debe unir cada color.
    DrawLineEx((Vector2){top_left.x - radius * 0.80f, top_left.y - radius * 0.43f},
               (Vector2){bottom_left.x - radius * 0.80f, bottom_left.y + radius * 0.43f}, 14.0f, human_edge);
    DrawLineEx((Vector2){top_right.x + radius * 0.80f, top_right.y - radius * 0.43f},
               (Vector2){bottom_right.x + radius * 0.80f, bottom_right.y + radius * 0.43f}, 14.0f, human_edge);
    DrawLineEx((Vector2){top_left.x - radius * 0.50f, top_left.y - radius * 0.90f},
               (Vector2){top_right.x + radius * 0.50f, top_right.y - radius * 0.90f}, 14.0f, computer_edge);
    DrawLineEx((Vector2){bottom_left.x - radius * 0.50f, bottom_left.y + radius * 0.90f},
               (Vector2){bottom_right.x + radius * 0.50f, bottom_right.y + radius * 0.90f}, 14.0f, computer_edge);

    // Las flechas fuera del marco ayudan a seguir la dirección de cada conexión.
    draw_arrow((Vector2){frame.x + radius * 0.28f, (top_left.y + bottom_left.y) * 0.5f},
               (Vector2){frame.x - radius * 0.18f, (top_left.y + bottom_left.y) * 0.5f}, human_edge, 5.0f);
    draw_arrow((Vector2){frame.x + frame.width - radius * 0.28f, (top_right.y + bottom_right.y) * 0.5f},
               (Vector2){frame.x + frame.width + radius * 0.18f, (top_right.y + bottom_right.y) * 0.5f}, human_edge, 5.0f);
    draw_arrow((Vector2){(top_left.x + top_right.x) * 0.5f, frame.y + radius * 0.28f},
               (Vector2){(top_left.x + top_right.x) * 0.5f, frame.y - radius * 0.18f}, computer_edge, 5.0f);
    draw_arrow((Vector2){(bottom_left.x + bottom_right.x) * 0.5f, frame.y + frame.height - radius * 0.28f},
               (Vector2){(bottom_left.x + bottom_right.x) * 0.5f, frame.y + frame.height + radius * 0.18f}, computer_edge, 5.0f);

    DrawText("A", (int)(top_left.x - radius * 0.55f), (int)(top_left.y - radius * 1.35f),
             (int)fmaxf(12.0f, radius * 0.55f), (Color){79, 44, 25, 255});
    DrawText(TextFormat("%d", board->size), (int)(bottom_left.x - radius * 0.55f),
             (int)(bottom_left.y + radius * 0.86f), (int)fmaxf(12.0f, radius * 0.55f),
             (Color){79, 44, 25, 255});
    DrawText(TextFormat("%c", 'A' + board->size - 1), (int)(top_right.x + radius * 0.30f),
             (int)(top_right.y - radius * 1.30f), (int)fmaxf(12.0f, radius * 0.55f),
             (Color){79, 44, 25, 255});

    for (int r = 0; r < board->size; ++r) {
        for (int c = 0; c < board->size; ++c) {
            char cell = board->cells[r][c];
            Vector2 center = cell_center(layout, r, c);
            int hovered = cell == HEX_EMPTY && !searching && result == HEX_CONTINUES &&
                          CheckCollisionPointCircle(GetMousePosition(), center, radius);
            draw_tile(layout, r, c, cell, hovered, 0);
        }
    }
}



int hex_raylib_run(int size, unsigned threads, uint64_t simulations) {
    HexBoard board;
    if (!hex_board_init(&board, size)) return 1;
    InitWindow(1120, 760, "HEX - Monte Carlo paralelo");
    SetWindowMinSize(WINDOW_MIN_WIDTH, WINDOW_MIN_HEIGHT);
    SetTargetFPS(60);
    (void)time(NULL);

    SearchTask task = {0};
    pthread_t search_thread;
    int searching = 0, search_started = 0;
    HexResult result = HEX_CONTINUES;
    char status[80] = "Tu turno";

    // En cada vuelta atendemos clics, revisamos la IA y redibujamos la ventana.
    while (!WindowShouldClose()) {
        int screen_width = GetScreenWidth();
        int screen_height = GetScreenHeight();
        BoardLayout layout = calculate_layout(size, screen_width, screen_height);

        if (searching && !search_started) {
            if (pthread_create(&search_thread, NULL, search_run, &task) == 0) search_started = 1;
            else { searching = 0; snprintf(status, sizeof(status), "Error al iniciar la IA"); }
        }
        // Cuando la IA termina, colocamos su movimiento y comprobamos quién ganó.
        if (searching && search_started && atomic_load(&task.done)) {
            (void)pthread_join(search_thread, NULL);
            search_started = 0;
            searching = 0;
            if (task.success && hex_board_play(&board, task.best.row, task.best.col, HEX_COMPUTER))
                snprintf(status, sizeof(status), "IA: %c%d (%.0f%%)", 'A' + task.best.col,
                         task.best.row + 1, task.best.win_rate * 100.0);
            else snprintf(status, sizeof(status), "La IA no encontró movimiento");
            result = hex_board_result(&board);
            if (result == HEX_HUMAN_WINS) snprintf(status, sizeof(status), "Ganan negras");
            else if (result == HEX_COMPUTER_WINS) snprintf(status, sizeof(status), "Ganan blancas");
        }

        // El jugador solo puede poner una ficha en una casilla libre.
        if (!searching && result == HEX_CONTINUES && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Vector2 mouse = GetMousePosition();
            for (int r = 0; r < size; ++r) {
                int selected = 0;
                for (int c = 0; c < size; ++c) {
                    Vector2 center = cell_center(&layout, r, c);
                    if (CheckCollisionPointCircle(mouse, center, layout.radius * 0.94f) &&
                        hex_board_play(&board, r, c, HEX_HUMAN)) {
                        result = hex_board_result(&board);
                        selected = 1;
                        if (result == HEX_CONTINUES) {
                            task.board = board;
                            task.threads = threads;
                            task.simulations = simulations;
                            task.seed = (uint64_t)time(NULL) ^ (uint64_t)GetRandomValue(1, 0x7fffffff);
                            task.success = 0;
                            atomic_store(&task.done, 0);
                            searching = 1;
                            search_started = 0;
                            snprintf(status, sizeof(status), "Pensando...");
                        } else snprintf(status, sizeof(status), "Ganan negras");
                        break;
                    }
                }
                if (selected) break;
            }
        }

        BeginDrawing();
        ClearBackground((Color){47, 31, 22, 255});
        draw_board(&board, &layout, searching, result);
        // Al acabar la partida, mostramos únicamente quién ganó.
        if (result != HEX_CONTINUES) {
            const char *message = result == HEX_HUMAN_WINS ? "Ganan negras" : "Ganan blancas";
            int font_size = 34;
            int message_width = MeasureText(message, font_size);
            DrawRectangleRounded((Rectangle){(screen_width - message_width - 54) * 0.5f,
                24.0f, (float)message_width + 54.0f, 58.0f}, 0.25f, 12,
                (Color){36, 27, 21, 230});
            int message_x = (screen_width - message_width) / 2;
            DrawText(message, message_x + 2, 38, font_size, (Color){20, 15, 12, 255});
            DrawText(message, message_x, 36, font_size, RAYWHITE);
        }
        EndDrawing();
    }

    if (searching && search_started) (void)pthread_join(search_thread, NULL);
    CloseWindow();
    return 0;
}
