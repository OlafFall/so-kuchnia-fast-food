// Wspolne definicje, struktury danych IPC, narzedzia do synchronizacji, walidacji wejscia i logowania dla symulacji kuchni "fast food".
// Plik zawiera mechanizmy System V IPC (pamiec dzielona, semafory) oraz sygnaly POSIX do sterowania praca procesow.


#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <signal.h>
#include <fcntl.h>
#include <time.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <sys/wait.h>
#include <sys/stat.h>

// Nazwa pliku uzywanego do generowania klucza IPC. 
#define FTOK_PATH "."

// Pamiec dzielona.
#define FTOK_PROJ_SHM 'M'

// Semafory.
#define FTOK_PROJ_SEM 'S'

// Plik przechowujacego stan magazynu.
#define WAREHOUSE_FILE "magazyn_stan.txt"

// Plik z logami symulacji.
#define LOG_FILE "symulacja.log"

// Minimalne prawa dostepu dla zasobow IPC i plikow
#define IPC_PERMS 0600

// Liczba typow skladnikow w magazynie.
#define NUM_INGREDIENTS 10

// Liczba niezaleznych dostawcow.
#define NUM_SUPPLIERS 4

// Liczba stanowisk produkcyjnych.
#define NUM_STATIONS 3

// Liczba dostepnych dan w menu.
#define NUM_DISHES 6

// Indeksy semaforow w zestawie System V.
enum SemIndex {
    SEM_SHM_MUTEX = 0, // Muteks chroniacy dostep do pamieci dzielonej.
    SEM_LOG_MUTEX = 1, // Muteks chroniacy zapis do pliku logow.
    SEM_COUNT     = 2  // Laczna liczba semaforow w zestawie.
};

// Indeksy skladnikow w magazynie.
enum IngredientIndex {
    ING_BULKA = 0,
    ING_BULKA_WEGANSKA = 1,
    ING_KOTLET_WOLOWY = 2,
    ING_FILET_KURCZAK = 3,
    ING_KOTLET_ROSLINNY = 4,
    ING_SOS = 5,
    ING_SOS_BBQ = 6,
    ING_WARZYWA = 7,
    ING_SER_CHEDDAR = 8,
    ING_BOCZEK = 9
};

// Indeksy dan przygotowywanych w kuchni.
enum DishIndex {
    DISH_HAMBURGER = 0,
    DISH_CHEESEBURGER = 1,
    DISH_PREMIUM = 2,
    DISH_KURCZAK = 3,
    DISH_WEGETARIANSKI = 4,
    DISH_WEGANSKI = 5
};

// Definicja skladnika (nazwa oraz pojemnosc).
typedef struct {
    const char *name;
    int units;
} IngredientInfo;

// Definicja przepisu na danie.
typedef struct {
    const char *name;
    int station;
    int req[NUM_INGREDIENTS];
} DishRecipe;

// Aktualny stan magazynu, pojemniki na gotowe dania, flagi sterujace praca procesow oraz liczniki statystyczne.

typedef struct {
    int capacity_P; 
    int used_units;
    int stock[NUM_INGREDIENTS];

    int bin_cap[NUM_STATIONS];
    int bin_count[NUM_STATIONS];
    int produced_dishes[NUM_DISHES];

    int kitchen_running;
    int warehouse_running;
    int suppliers_running;
    int save_and_exit;

    pid_t manager_pid;
    pid_t supplier_pids[NUM_SUPPLIERS];
    pid_t worker_pids[NUM_STATIONS];

    int active_suppliers;
    int active_workers;
} SharedState;

// Unia wymagana przez funkcje semctl() w standardzie POSIX/System V.
union semun {
    int val;
    struct semid_ds *buf;
    unsigned short *array;
};

// Flaga sygnalu SIGINT ustawiana przez procedure obslugi sygnalu.
extern volatile sig_atomic_t g_sigint_received;

// Tablice stalych zdefiniowane w common.c
extern const IngredientInfo INGREDIENTS[NUM_INGREDIENTS];
extern const DishRecipe RECIPES[NUM_DISHES];

// Deklaracje funkcji pomocniczych
void die_perror(const char *msg);
void sleep_us(long delay_us);
int sem_op(int semid, unsigned short sem_num, short op);
void sem_lock(int semid, unsigned short sem_num);
void sem_unlock(int semid, unsigned short sem_num);
void log_event(int semid, const char *role, const char *fmt, ...);
int read_int_in_range(const char *prompt, int min_val, int max_val);
int calculate_used_units(const int stock[NUM_INGREDIENTS]);
int save_warehouse_to_file(const SharedState *state);
int load_warehouse_from_file(SharedState *state);
int get_shm_id(int create, key_t *out_key);
int get_sem_id(int create, key_t *out_key);

#endif /* COMMON_H */
