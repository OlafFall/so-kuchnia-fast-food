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

// int main() {
//     }

    // Rozpoczecie pracy dostawcy 
	
    // while () {
    // }
