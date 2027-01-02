// Proces dostawcy skladnikow (4 niezalezne zrodla dostaw).

// Zrodlo 1: bulka, bulka weganska
// Zrodlo 2: kotlet wolowy, filet z kurczaka, chrupiacy boczek
// Zrodlo 3: sos, sos BBQ
// Zrodlo 4: kotlet roslinny, dodatki warzywne, ser cheddar


#include "common.h"

static volatile sig_atomic_t g_stop = 0;

// Obsluga sygnalow SIGUSR1/SIGUSR2 od kierownika.

static void handle_stop(int sig) {
    (void)sig;
    g_stop = 1;
}

// Lista indeksow skladnikow obslugiwanych przez danego dostawce.
 
static int get_supplier_ingredients(int id, int out[4]) {
    switch (id) {
        case 1:
            out[0] = ING_BULKA;
            out[1] = ING_BULKA_WEGANSKA;
            return 2;
        case 2:
            out[0] = ING_KOTLET_WOLOWY;
            out[1] = ING_FILET_KURCZAK;
            out[2] = ING_BOCZEK;
            return 3;
        case 3:
            out[0] = ING_SOS;
            out[1] = ING_SOS_BBQ;
            return 2;
        case 4:
            out[0] = ING_KOTLET_ROSLINNY;
            out[1] = ING_WARZYWA;
            out[2] = ING_SER_CHEDDAR;
            return 3;
        default:
            return 0;
    }
}

// Punkt wejscia procesu dostawcy.

nt main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Uzycie: %s <numer_dostawcy 1..4>\n", argv[0]);
        return EXIT_FAILURE;
    }

    int id = atoi(argv[1]);
    if (id < 1 || id > NUM_SUPPLIERS) {
        fprintf(stderr, "Blad: nieprawidlowy numer dostawcy %d.\n", id);
        return EXIT_FAILURE;
    }

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_stop;
    sigemptyset(&sa.sa_mask);
    if (sigaction(SIGUSR1, &sa, NULL) == -1 || sigaction(SIGUSR2, &sa, NULL) == -1) {
        die_perror("sigaction (dostawca)");
    }

    srand((unsigned int)(time(NULL) ^ (getpid() << 8)));

    int shmid = get_shm_id(0, NULL);
    int semid = get_sem_id(0, NULL);
    SharedState *state = (SharedState *)shmat(shmid, NULL, 0);
    if (state == (void *)-1) {
        die_perror("shmat (dostawca)");
    }

    char role[32];
    snprintf(role, sizeof(role), "DOSTAWCA-%d", id);

    int my_ings[4];
    int my_count = get_supplier_ingredients(id, my_ings);
    log_event(semid, role, "Rozpoczeto prace dostawcy (zrodlo %d).", id);

    int rr_idx = 0; // Rotacja round-robin zapobiegajaca glodzeniu skladnikow 
	
    while (!g_stop) {
        /* Losowe opoznienie dostawy bez busy-waiting */
        long delay_us = 300000L + (rand() % 700000L);
        sleep_us(delay_us);

        if (g_stop) break;

        sem_lock(semid, SEM_SHM_MUTEX);
        if (!state->suppliers_running || !state->warehouse_running || state->save_and_exit) {
            sem_unlock(semid, SEM_SHM_MUTEX);
            break;
        }

        int ing_idx = my_ings[rr_idx % my_count];
        rr_idx++;
        int need_units = INGREDIENTS[ing_idx].units;

        if (state->used_units + need_units <= state->capacity_P) {
            state->stock[ing_idx]++;
            state->used_units += need_units;
            log_event(semid, role, "Dostarczono '%s' (+%d j.). Magazyn: %d/%d j.",
                      INGREDIENTS[ing_idx].name, need_units,
                      state->used_units, state->capacity_P);
        } else {
            log_event(semid, role, "Magazyn pelny (%d/%d j.) - oczekuje z '%s'.",
                      state->used_units, state->capacity_P,
                      INGREDIENTS[ing_idx].name);
        }

        sem_unlock(semid, SEM_SHM_MUTEX);
    }
	
	 sem_lock(semid, SEM_SHM_MUTEX);
    if (state->active_suppliers > 0) {
        state->active_suppliers--;
    }
    sem_unlock(semid, SEM_SHM_MUTEX);

    log_event(semid, role, "Zakonczono prace dostawcy.");

    if (shmdt(state) == -1) {
        perror("shmdt (dostawca)");
    }
    return EXIT_SUCCESS;
}

