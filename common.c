// Implementacja wspolnych funkcji pomocniczych (IPC, logowanie, walidacja danych wejsciowych, trwalosc stanu magazynu).

#include "common.h"
volatile sig_atomic_t g_sigint_received = 0;
#include <stdarg.h>

// Tabela rozmiarow i nazw skladnikow
const IngredientInfo INGREDIENTS[NUM_INGREDIENTS] = {
    {"bulka",            1},
    {"bulka weganska",   1},
    {"kotlet wolowy",    1},
    {"filet z kurczaka", 1},
    {"kotlet roslinny",  1},
    {"sos",              2},
    {"sos BBQ",          2},
    {"dodatki warzywne", 2},
    {"ser cheddar",      3},
    {"chrupiacy boczek", 3}
};

// Tabela przepisow dla wszystkich dan przypisanych do stanowisk
const DishRecipe RECIPES[NUM_DISHES] = {
    {"Hamburger",          1, {1, 0, 1, 0, 0, 1, 0, 1, 0, 0}},
    {"Cheeseburger",       1, {1, 0, 1, 0, 0, 1, 0, 1, 1, 0}},
    {"Burger premium",     1, {1, 0, 1, 0, 0, 0, 1, 1, 0, 1}},
    {"Kanapka z drobiem",  2, {1, 0, 0, 1, 0, 1, 0, 1, 0, 0}},
    {"Burger wegetarianski",3,{1, 0, 0, 0, 1, 0, 1, 1, 0, 0}},
    {"Burger weganski",    3, {0, 1, 0, 0, 1, 0, 1, 1, 0, 0}}
};

// Komunikat bledu systemowego

void die_perror(const char *msg) {
    perror(msg);
    exit(EXIT_FAILURE);
}

// Usypianie biezacy proces na zadana liczbe mikrosekund i obsluga klawisza EINTR.

void sleep_us(long delay_us) {
    if (delay_us <= 0) {
        return;
    }

    struct timespec req;
    req.tv_sec = delay_us / 1000000L;
    req.tv_nsec = (delay_us % 1000000L) * 1000L;

    struct timespec rem;
    while (nanosleep(&req, &rem) == -1) {
        if (errno == EINTR) {
            req = rem;
            continue;
        }
        perror("nanosleep");
        break;
    }
}

// Wykonanie pojedynczej operacje na semaforze System V z obsluga EINTR.

int sem_op(int semid, unsigned short sem_num, short op) {
    struct sembuf sb;
    sb.sem_num = sem_num;
    sb.sem_op = op;
    sb.sem_flg = 0;

    while (semop(semid, &sb, 1) == -1) {
        if (errno == EINTR) {
            continue; // Ponowienie operacji po przerwaniu przez sygnal
        }
        return -1;
    }
    return 0;
}

// Opuszczenie semafora (blokada sekcji krytycznej).

void sem_lock(int semid, unsigned short sem_num) {
    if (sem_op(semid, sem_num, -1) == -1) {
        perror("sem_lock (semop)");
    }
}

// Podniesienie semafora (zwolnienie sekcji krytycznej).

void sem_unlock(int semid, unsigned short sem_num) {
    if (sem_op(semid, sem_num, 1) == -1) {
        perror("sem_unlock (semop)");
    }
}
