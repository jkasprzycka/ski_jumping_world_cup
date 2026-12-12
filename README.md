# Symulacja sezonu Pucharu Świata w skokach narciarskich (2026/2027)

Projekt realizujący symulację sezonu Pucharu Świata w skokach narciarskich 2026/2027.

## Funkcjonalności
- **Struktury danych:** Program przechowuje dane o skoczkach, konkursach, wietrze i wynikach w dedykowanych strukturach oraz obsługuje skocznie normalne, duże i mamucie.
- **Oficjalne zasady FIS:** dwie serie konkursowe (awans najlepszej 30), odrzucanie skrajnych not z 5 ocen sędziów, przeliczniki za punkt K (2.0 pkt/m na NH, 1.8 pkt/m na LH, 1.2 pkt/m na FH) oraz punktacja PŚ (100, 80, 60, ..., 1).
- **Realistyczna losowość:** odległość zależna od siły zawodnika względem punktu K (`strength * K`), jego powtarzalności (`consistency`), wiatru pod narty/w plecy (`windSkill`), lotności obiektu (`flightProfile`) oraz stylu (`styleSkill`).
- **Kwota krajowa (max 2 razy na kraj) i mechanizm wymiany:** w maksymalnie 2 losowych konkursach u siebie gospodarz wystawia 4 dodatkowych skoczków z puli Pucharu Kontynentalnego / FIS Cup. Jeśli skoczek z kwoty krajowej zajmie wyższe miejsce niż zawodnik z podstawowej kadry tego samego kraju, następuje wymiana między podstawową stawką PŚ a kwotą krajową.
- **Wielowątkowa symulacja Monte Carlo (`std::thread`):** oblicza prawdopodobieństwo zdobycia Kryształowej Kuli, miejsca na podium, miejsca w TOP 10 oraz średnią liczbę awansów z kwoty krajowej i eksportuje pełną tabelę do `results_summary.csv`.

## Budowanie projektu (CMake)
Zalecany jest tryb `Release`, aby symulacja wielu sezonów wykonała się w kilka sekund. W tym celu należy otworzyć terminal w głównym folderze projektu i wykonać poniższe polecenia:

```bash
cmake -S ski_jumping -B ski_jumping_build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build ski_jumping_build
```

## Uruchomienie symulacji
Po zbudowaniu projektu uruchomić plik wykonywalny z poziomu konsoli:

- **Podgląd 1 sezonu krok po kroku** (wyświetlenie zwycięzców kolejnych konkursów oraz wymian z kwoty krajowej):
  ```powershell
  .\ski_jumping_build\ski_jumping_sim.exe 1 data --verbose
  ```

- **Symulacja wielu sezonów** (np. `100000` lub `1000000` – obliczenie prawdopodobieństwa zdobycia Kryształowej Kuli, podium i Top 10):
  ```powershell
  .\ski_jumping_build\ski_jumping_sim.exe 100000 data
  ```

- **Symulacja bez kwoty krajowej** (stała stawka PŚ przez cały sezon, bez wymian zawodników):
  ```powershell
  .\ski_jumping_build\ski_jumping_sim.exe 100000 data --no-quota
  ```

Po zakończeniu obliczeń w konsoli wyświetli się Top 25 klasyfikacji generalnej, a pełna tabela dla wszystkich zawodników zostanie zapisana w pliku `results_summary.csv`.

## Format plików wejściowych (`data/`)
- `calendar_26_27.csv`: `city,country,hill_name,k_point,hill_size,hill_type,flight_profile`
- `world_cup_jumpers.csv` oraz `national_quota_jumpers.csv`: `first_name,last_name,country,strength,consistency,style_skill,wind_skill`
