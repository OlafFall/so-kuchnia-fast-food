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

// Usypianie biezacego procesu na zadana liczbe mikrosekund i obsluga klawisza EINTR.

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

// Obsluga logow

void log_event(int semid, const char *role, const char *fmt, ...) {
    time_t now = time(NULL);
    struct tm tm_buf;
    localtime_r(&now, &tm_buf);

    char time_str[32];
    strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", &tm_buf);

    char msg_buf[512];
    va_list args;
    va_start(args, fmt);
    vsnprintf(msg_buf, sizeof(msg_buf), fmt, args);
    va_end(args);

    sem_lock(semid, SEM_LOG_MUTEX);

    int fd = open(LOG_FILE, O_WRONLY | O_CREAT | O_APPEND, IPC_PERMS);
    if (fd == -1) {
        perror("open (LOG_FILE)");
    } else {
        char line_buf[640];
        int len = snprintf(line_buf, sizeof(line_buf),
                           "[%s] [PID:%d] [%s] %s\n",
                           time_str, getpid(), role, msg_buf);
        if (len > 0) {
            if (write(fd, line_buf, (size_t)len) == -1) {
                perror("write (LOG_FILE)");
            }
        }
        if (close(fd) == -1) {
            perror("close (LOG_FILE)");
        }
    }

    sem_unlock(semid, SEM_LOG_MUTEX);
}

// Walidacja danych wejsciowych uzytkownika z obsluga bledow

int read_int_in_range(const char *prompt, int min_val, int max_val) {
    char buf[128];
    for (;;) {
        if (g_sigint_received) {
            return -1;
        }

        printf("%s [%d..%d]: ", prompt, min_val, max_val);
        fflush(stdout);

        if (fgets(buf, sizeof(buf), stdin) == NULL) {
            if (g_sigint_received) {
                clearerr(stdin);
                return -1;
            }
            if (feof(stdin)) {
                fprintf(stderr, "\nBlad: nieoczekiwany koniec strumienia wejsciowego.\n");
                exit(EXIT_FAILURE);
            }
            if (errno == EINTR) {
                clearerr(stdin);
                continue;
            }
            perror("fgets");
            clearerr(stdin);
            continue;
        }

        // Usun znak nowej linii
        buf[strcspn(buf, "\r\n")] = '\0';

        if (buf[0] == '\0') {
            fprintf(stderr, "Blad walidacji: nie podano zadnej wartosci. Wpisz liczbe calkowita.\n");
            continue;
        }

        char *endptr = NULL;
        errno = 0;
        long val = strtol(buf, &endptr, 10);

        if (errno == ERANGE) {
            fprintf(stderr, "Blad walidacji: liczba poza zakresem typu long.\n");
            continue;
        }
        if (endptr == buf || *endptr != '\0') {
            fprintf(stderr, "Blad walidacji: '%s' nie jest poprawna liczba calkowita (nie wpisuj liter ani spacji).\n", buf);
            continue;
        }
        if (val < min_val || val > max_val) {
            fprintf(stderr, "Blad walidacji: wartosc %ld jest poza dozwolonym zakresem [%d..%d].\n",
                    val, min_val, max_val);
            continue;
        }

        return (int)val;
    }

// Obliczenie lacznej liczby zajetych jednostek magazynowych.

int calculate_used_units(const int stock[NUM_INGREDIENTS]) {
    int total = 0;
    for (int i = 0; i < NUM_INGREDIENTS; i++) {
        total += stock[i] * INGREDIENTS[i].units;
    }
    return total;
}

// Zapisanie aktualnego stanu magazynu do pliku tekstowego.

int save_warehouse_to_file(const SharedState *state) {
    int fd = open(WAREHOUSE_FILE, O_WRONLY | O_CREAT | O_TRUNC, IPC_PERMS);
    if (fd == -1) {
        perror("open (save WAREHOUSE_FILE)");
        return -1;
    }

    char buf[256];
    int offset = 0;
    for (int i = 0; i < NUM_INGREDIENTS; i++) {
        offset += snprintf(buf + offset, sizeof(buf) - (size_t)offset, "%d\n", state->stock[i]);
    }

    if (write(fd, buf, (size_t)offset) == -1) {
        perror("write (save WAREHOUSE_FILE)");
        close(fd);
        return -1;
    }

    if (close(fd) == -1) {
        perror("close (save WAREHOUSE_FILE)");
        return -1;
    }
    return 0;
}

// Odtworzenie stanu magazynu z pliku tekstowego przy ponownym uruchomieniu.

int load_warehouse_from_file(SharedState *state) {
    FILE *fp = fopen(WAREHOUSE_FILE, "r");
    if (fp == NULL) {
        if (errno == ENOENT) {
            return 0; /* Brak pliku - start z pustym magazynem */
        }
        perror("fopen (load WAREHOUSE_FILE)");
        return -1;
    }

    int temp_stock[NUM_INGREDIENTS] = {0};
    for (int i = 0; i < NUM_INGREDIENTS; i++) {
        if (fscanf(fp, "%d", &temp_stock[i]) != 1 || temp_stock[i] < 0) {
            fprintf(stderr, "Ostrzezenie: uszkodzony plik stanu magazynu, start z pustym magazynem.\n");
            fclose(fp);
            return 0;
        }
    }

    fclose(fp);

    int units = calculate_used_units(temp_stock);
    if (units > state->capacity_P) {
        fprintf(stderr, "Ostrzezenie: zapisany stan magazynu (%d j.) przekracza pojemnosc P=%d. Start z pustym magazynem.\n",
                units, state->capacity_P);
        return 0;
    }

    for (int i = 0; i < NUM_INGREDIENTS; i++) {
        state->stock[i] = temp_stock[i];
    }
    state->used_units = units;
    return 1;
}

// Pobranie lub utworzenie segmentu pamieci dzielonej.

int get_shm_id(int create, key_t *out_key) {
    key_t key = ftok(FTOK_PATH, FTOK_PROJ_SHM);
    if (key == -1) {
        die_perror("ftok (shm)");
    }
    if (out_key) *out_key = key;

    int flags = create ? (IPC_CREAT | IPC_PERMS) : IPC_PERMS;
    int shmid = shmget(key, sizeof(SharedState), flags);
    if (shmid == -1) {
        die_perror("shmget");
    }
    return shmid;
}

// Pobranie lub utworzenie zestawu semaforow.

int get_sem_id(int create, key_t *out_key) {
    key_t key = ftok(FTOK_PATH, FTOK_PROJ_SEM);
    if (key == -1) {
        die_perror("ftok (sem)");
    }
    if (out_key) *out_key = key;

    int flags = create ? (IPC_CREAT | IPC_PERMS) : IPC_PERMS;
    int semid = semget(key, SEM_COUNT, flags);
    if (semid == -1) {
        die_perror("semget");
    }
    return semid;
}
