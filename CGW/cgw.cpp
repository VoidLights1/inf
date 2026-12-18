#include <stdlib.h>
#define _POSIX_C_SOURCE 200809L
#include <windows.h>
#define GLUT_DISABLE_ATEXIT_HACK
#include <glut.h>
#include <GL/gl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <limits.h>

/* ================= Конфигурация ================= */
static int    g_win_w        = 800;
static int    g_win_h        = 600;
static int    g_cols         = 100;   // столбцов
static int    g_max_h_cells  = 100;   // визуальный потолок высоты (единиц)
static int    g_n_flakes     = 5000;  // всего снежинок
static int    g_batch_size   = 5;     // спавн за шаг (5/16мс ≈ 300/с макс)
static int    g_max_active   = 1000;  // одновременно в воздухе
static double g_fall_speed   = 2.0;   // базовая скорость, px/кадр
static float  g_flake_mass   = 0.2f;  // сколько высоты добавляет 1 снежинка

/* ================= Состояние ================= */
typedef struct { float x, y, vy; int col; } Flake;

static float *g_height = NULL;   // ВАЖНО: float!
static Flake *g_flakes = NULL;
static int    g_capacity = 0;
static int    g_spawned  = 0;
static int    g_active   = 0;
static int    g_fallen   = 0;
static int    g_target   = 0;

/* ================= Инструментирование ================= */
static unsigned long long g_comparisons = 0;
static unsigned long long g_operations  = 0;
static double g_total_time     = 0.0;
static double g_last_step_time = 0.0;
static double g_last_land_time = 0.0;
static int    g_steps          = 0;

/* ================= Режимы ================= */
static int g_batch_mode = 0;
static int g_quad_mode  = 0;
static int g_show_stats = 1;

/* ================= Время ================= */
static double now_sec(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

/* ================= Инициализация ================= */
static void init_state(int cols, int max_h, int target) {
    g_cols = cols; g_max_h_cells = max_h; g_target = target;
    g_capacity = target + 100;
    g_height = (float*)calloc(cols, sizeof(int));
    g_flakes = (Flake*)calloc(g_capacity, sizeof(Flake));
    if (!g_height || !g_flakes) { fprintf(stderr, "OOM\n"); exit(1); }
    g_spawned = g_active = g_fallen = 0;
    g_comparisons = g_operations = 0;
    g_total_time = g_last_step_time = g_last_land_time = 0.0;
    g_steps = 0;
}

static void spawn_one(void) {
    if (g_spawned >= g_target || g_active >= g_capacity) return;
    Flake *f = &g_flakes[g_active];
    f->col = rand() % g_cols;
    float col_w = (float)g_win_w / g_cols;
    f->x = f->col * col_w + (rand() % (int)(col_w > 1 ? col_w : 1));
    f->y = g_win_h + (rand() % 50);
    f->vy = g_fall_speed * (0.5f + (rand() % 100) / 100.0f);
    g_active++;
    g_spawned++;
}

static void remove_active(int idx) {
    g_active--;
    if (idx < g_active) g_flakes[idx] = g_flakes[g_active];
}

/* ================= Шаг симуляции ================= */
static double simulate_step(void) {
    double t0 = now_sec();

    /* Спавн — с ограничением по активным снежинкам */
    for (int s = 0; s < g_batch_size
         && g_spawned < g_target
         && g_active < g_max_active; s++)
        spawn_one();

    float cell_h = (float)g_win_h / g_max_h_cells;

    for (int i = 0; i < g_active; ) {
        Flake *f = &g_flakes[i];
        f->y -= f->vy;

        float surface_y = g_height[f->col] * cell_h;

        g_comparisons++;
        if (f->y <= surface_y) {
            double lt0 = now_sec();

            g_height[f->col] += g_flake_mass;   /* плавный рост */
            g_operations++;
            g_fallen++;

            /* Лавина при переполнении столбца */
            if (g_height[f->col] >= g_max_h_cells) {
                for (int d = -1; d <= 1; d += 2) {
                    int nc = f->col + d;
                    g_comparisons++;
                    if (nc >= 0 && nc < g_cols &&
                        g_height[nc] < g_height[f->col] - 1.0f) {
                        g_height[nc]   += g_flake_mass;
                        g_height[f->col] -= g_flake_mass;
                        g_operations++;
                        break;
                    }
                }
            }

            if (g_quad_mode) {
                float mx = 0;
                for (int c = 0; c < g_cols; c++) {
                    g_comparisons++;
                    if (g_height[c] > mx) mx = g_height[c];
                }
                g_operations += g_cols;
            }

            g_last_land_time = now_sec() - lt0;
            remove_active(i);
        } else {
            i++;
        }
    }

    g_last_step_time = now_sec() - t0;
    g_total_time += g_last_step_time;
    g_steps++;
    return g_last_step_time;
}

/* ================= Статистика ================= */
static void compute_stats(float *volume, double *fill,
                          float *minh, float *maxh) {
    float v = 0, mn = 1e9f, mx = -1e9f;
    for (int c = 0; c < g_cols; c++) {
        v += g_height[c];
        if (g_height[c] < mn) mn = g_height[c];
        if (g_height[c] > mx) mx = g_height[c];
    }
    *volume = v;
    *fill = 100.0 * v / ((double)g_cols * g_max_h_cells);
    *minh = mn; *maxh = mx;
}

/* ================= Отрисовка ================= */
static void draw_text(float x, float y, const char *text) {
    glRasterPos2f(x, y);
    while (*text) { glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *text++); }
}

static void render(void) {
    glClearColor(0.05f, 0.05f, 0.15f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glColor3f(0.85f, 0.88f, 1.0f);
    float col_w  = (float)g_win_w / g_cols;
    float cell_h = (float)g_win_h / g_max_h_cells;
    for (int c = 0; c < g_cols; c++) {
        if (g_height[c] > 0.01f) {
            float h = g_height[c] * cell_h;
            glBegin(GL_QUADS);
            glVertex2f(c * col_w, 0);
            glVertex2f((c + 1) * col_w, 0);
            glVertex2f((c + 1) * col_w, h);
            glVertex2f(c * col_w, h);
            glEnd();
        }
    }

    glColor3f(1.0f, 1.0f, 1.0f);
    glPointSize(2.5f);
    glBegin(GL_POINTS);
    for (int i = 0; i < g_active; i++)
        glVertex2f(g_flakes[i].x, g_flakes[i].y);
    glEnd();

    if (g_show_stats) {
        float vol, mn, mx; double fill;
        compute_stats(&vol, &fill, &mn, &mx);
        char buf[256];
        glColor3f(1.0f, 1.0f, 0.5f);

        snprintf(buf, sizeof(buf),
                 "Spawned: %d/%d  Active: %d  Fallen: %d",
                 g_spawned, g_target, g_active, g_fallen);
        draw_text(10, g_win_h - 20, buf);

        snprintf(buf, sizeof(buf),
                 "Elements: %d  Volume: %.1f  Fill: %.2f%%  min=%.2f max=%.2f",
                 g_fallen, vol, fill, mn, mx);
        draw_text(10, g_win_h - 40, buf);

        snprintf(buf, sizeof(buf),
                 "Last step: %.6f s  Last landing: %.6f s",
                 g_last_step_time, g_last_land_time);
        draw_text(10, g_win_h - 60, buf);

        snprintf(buf, sizeof(buf),
                 "Total: %.4f s  Comp: %llu  Ops: %llu  mass=%.2f",
                 g_total_time, g_comparisons, g_operations, g_flake_mass);
        draw_text(10, g_win_h - 80, buf);

        snprintf(buf, sizeof(buf),
                 "Cols: %d  MaxH: %d  Steps: %d  max_active=%d",
                 g_cols, g_max_h_cells, g_steps, g_max_active);
        draw_text(10, g_win_h - 100, buf);
    }
    glutSwapBuffers();
}

static void display(void) { render(); }
static void reshape(int w, int h) {
    g_win_w = w; g_win_h = h;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    glOrtho(0, w, 0, h, -1, 1);
    glMatrixMode(GL_MODELVIEW);  glLoadIdentity();
}

static void keyboard(unsigned char key, int x, int y) {
    (void)x; (void)y;
    if (key == 's' || key == 'S') g_show_stats = !g_show_stats;
    else if (key == 'r' || key == 'R') {
        memset(g_height, 0, g_cols * sizeof(float));
        g_spawned = g_active = g_fallen = 0;
        g_comparisons = g_operations = 0;
        g_total_time = g_steps = 0;
    } else if (key == 27) exit(0);
}

static void timer_cb(int value) {
    (void)value;
    simulate_step();

    if (g_batch_mode && g_fallen >= g_target) {
        float vol, mn, mx; double fill;
        compute_stats(&vol, &fill, &mn, &mx);
        printf("BATCH_RESULT\n");
        printf("cols=%d\n", g_cols);
        printf("max_h=%d\n", g_max_h_cells);
        printf("n_flakes=%d\n", g_target);
        printf("total_fallen=%d\n", g_fallen);
        printf("total_volume=%.4f\n", vol);
        printf("total_time=%.6f\n", g_total_time);
        printf("steps=%d\n", g_steps);
        printf("comparisons=%llu\n", g_comparisons);
        printf("operations=%llu\n", g_operations);
        printf("fill_percent=%.4f\n", fill);
        printf("min_height=%.4f\n", mn);
        printf("max_height=%.4f\n", mx);
        printf("flake_mass=%.4f\n", g_flake_mass);
        printf("avg_step_time=%.9f\n", g_total_time / (g_steps ? g_steps : 1));
        printf("END_BATCH\n");
        fflush(stdout);
        exit(0);
    }

    glutPostRedisplay();
    glutTimerFunc(16, timer_cb, 0);
}

/* ================= main ================= */
int main(int argc, char **argv) {
    int cols = 100, max_h = 100, n_flakes = 5000;
    int batch = 0, quad = 0;
    unsigned seed = (unsigned)time(NULL);
    int batch_size = -1;            // -1: авто (5 интерактивно / 50 в batch)
    int max_active = 1000;
    float mass = 0.2f;

    for (int i = 1; i < argc; i++) {
        if      (!strcmp(argv[i], "-c") && i+1 < argc) cols       = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-h") && i+1 < argc) max_h      = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-n") && i+1 < argc) n_flakes   = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-s") && i+1 < argc) seed       = (unsigned)atoi(argv[++i]);
        else if (!strcmp(argv[i], "-b") && i+1 < argc) batch_size = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-m") && i+1 < argc) mass       = (float)atof(argv[++i]);
        else if (!strcmp(argv[i], "-a") && i+1 < argc) max_active = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--batch")) batch = 1;
        else if (!strcmp(argv[i], "--quad"))  quad  = 1;
        else if (!strcmp(argv[i], "--help")) {
            printf("Usage: %s [-c cols] [-h max_h] [-n flakes] [-s seed]\n"
                   "          [-b batch_size] [-m flake_mass] [-a max_active]\n"
                   "          [--batch] [--quad]\n", argv[0]);
            printf("Defaults: cols=100 max_h=100 n=5000 mass=0.2 max_active=1000\n");
            return 0;
        }
    }
    if (cols < 1) cols = 1;
    if (max_h < 1) max_h = 1;
    if (n_flakes < 1) n_flakes = 1;
    if (batch_size < 0) batch_size = batch ? 50 : 5;
    if (max_active < 1) max_active = 1;
    if (mass <= 0) mass = 0.2f;

    srand(seed);
    g_batch_mode = batch;
    g_quad_mode  = quad;
    g_batch_size = batch_size;
    g_max_active = max_active;
    g_flake_mass = mass;

    init_state(cols, max_h, n_flakes);

    if (batch) {
        while (g_fallen < g_target && g_steps < 10000000)
            simulate_step();
        float vol, mn, mx; double fill;
        compute_stats(&vol, &fill, &mn, &mx);
        printf("BATCH_RESULT\n");
        printf("cols=%d\n", g_cols);
        printf("max_h=%d\n", g_max_h_cells);
        printf("n_flakes=%d\n", g_target);
        printf("total_fallen=%d\n", g_fallen);
        printf("total_volume=%.4f\n", vol);
        printf("total_time=%.6f\n", g_total_time);
        printf("steps=%d\n", g_steps);
        printf("comparisons=%llu\n", g_comparisons);
        printf("operations=%llu\n", g_operations);
        printf("fill_percent=%.4f\n", fill);
        printf("min_height=%.4f\n", mn);
        printf("max_height=%.4f\n", mx);
        printf("flake_mass=%.4f\n", g_flake_mass);
        printf("avg_step_time=%.9f\n", g_total_time / (g_steps ? g_steps : 1));
        printf("END_BATCH\n");
        return 0;
    }

    int glut_argc = 1;
    char *glut_argv[] = { argv[0], NULL };
    glutInit(&glut_argc, glut_argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowSize(g_win_w, g_win_h);

    char title[256];
    snprintf(title, sizeof(title),
             "Snowfall  cols=%d  maxH=%d  n=%d  mass=%.2f",
             cols, max_h, n_flakes, mass);
    glutCreateWindow(title);

    glEnable(GL_POINT_SMOOTH);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutTimerFunc(16, timer_cb, 0);

    glutMainLoop();
    return 0;
}