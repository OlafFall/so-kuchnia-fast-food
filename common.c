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
