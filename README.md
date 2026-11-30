# Kuchnia w restauracji „fast food” — Projekt Systemy Operacyjne

Projekt z przedmiotu **Systemy Operacyjne** (studia stacjonarne) realizowany w języku **C/C++** z uruchomieniem na serwerze `torus.uck.pk.edu.pl`.

## Założenia tematu
Symulacja działania kuchni restauracji fast food oparta na procesach (`fork()` / `exec()`) oraz systemowych mechanizmach synchronizacji i komunikacji międzyprocesowej (IPC), bez stosowania *busy waiting*.

### Główne elementy symulacji
* **Procesy / role:**
  * **Kierownik** — sterowanie przebiegiem symulacji i wysyłanie poleceń (`polecenie_1` .. `polecenie_4`),
  * **Dostawca** — 4 niezależne źródła dostaw składników w losowych momentach czasu,
  * **Pracownik** — obsługa stanowisk 1, 2 i 3 wraz z pojemnikami na gotowe dania o pojemnościach odpowiednio `P1`, `P2` i `P3`.
* **Magazyn składników:** pojemność `P` jednostek, różne rozmiary składników w jednostkach magazynowych, zapis stanu magazynu do pliku oraz jego odtwarzanie przy ponownym uruchomieniu.
* **Logi:** zapis przebiegu symulacji do pliku tekstowego / plików tekstowych.

## Kompilacja i uruchomienie
Docelowe środowisko: Linux (`torus.uck.pk.edu.pl`). Szczegółowe instrukcje kompilacji (`make` / `g++` / `gcc`) i uruchamiania zostaną uzupełnione wraz z rozwojem kodu.

## Status prac
* [x] Wybór tematu i utworzenie repozytorium
* [ ] Szkielet procesów (`fork` / `exec`) i obsługa błędów (`errno` / `perror`)
* [ ] Magazyn, synchronizacja i obsługa poleceń
* [ ] Zapis logów, testy i raport końcowy (PDF)
