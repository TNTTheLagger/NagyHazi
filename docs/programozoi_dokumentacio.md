# Walk3D – Programozói dokumentáció

**Projekt címe:** Walk3D  
**Készítő:** Kaba Kevin Zsolt  
**Neptun kód:** FF64XM  
**Dátum:** 2025. november 12.

---

## 1. A rendszer architektúrája és moduljai

A **Walk3D** moduláris felépítésű, C nyelven írt konzolalkalmazás. Az egyes részfeladatok (bemenetkezelés, pályabetöltés, 3D raycasting számítás, terminál-pufferelés, menürendszer, operációsrendszer-absztrakció) különálló `.c` és `.h` forrásfájlokba vannak szervezve.

| Modul / Fájl | Típus | Feladat és felelősségi kör |
|--------------|-------|----------------------------|
| `main.c` | Forrásfájl | Belépési pont (`main()`), fő játékciklus, képkockaidőzítés (delta time), képernyő-átméretezés ütemezése, debug kiírás és kilépéskori erőforrás-felszabadítás. |
| `globals.h` | Fejlécfájl | A modulok között megosztott globális állapotváltozók (`game_map`, `player`, `output_screen`, `running`, `debug_mode`, `map_shown`, `current_map_path`) `extern` deklarációi. |
| `map.h` / `map.c` | Modul | A `map` adatszerkezet definíciója, `.csv` pályafájlok beolvasása, formai és lábléc-ellenőrzése, pálya mentése fájlba, valamint a lefoglalt pályamemória felszabadítása. |
| `player.h` / `player.c` | Modul | A `player_model` struktúra definíciója, játékos kezdőállapotának beállítása, időalapú mozgás és forgás számítása tengelyenkénti ütközésvizsgálattal. |
| `render.h` / `render.c` | Modul | Párhuzamosított 3D raycasting motor (`pthread` worker pool), távolságalapú fal- és padlóárnyékolás, valamint a 10×10-es minimap kirajzolása. |
| `screen.h` / `screen.c` | Modul | A `screen` 2D karakterpuffer kezelése, terminálméret követése, egymenetes (`fwrite`) villogásmentes képernyőfrissítés és ANSI kurzorvezérlés. |
| `menu.h` / `menu.c` | Modul | Dinamikus menürendszer (`menu_t`, `menu_item`), főmenü és `.csv` fájllistázó almenü összeállítása, billentyűzet-navigáció és menüpontokhoz kötött visszahívások (callbackek). |
| `platform.h` / `platform.c` | Modul | Operációsrendszer-függő hívások (konzolméret, milliszekundumos időbélyeg, várakozás, billentyűállapot) egységes felület mögé zárása (Win32 API / POSIX). |
| `debugmalloc.h` | Fejlécfájl | Dinamikus memóriakezelést ellenőrző könyvtár (szivárgások és túlindexelések detektálása kanári bájtokkal és foglalási táblával). |

---

## 2. Fejlesztői környezet, könyvtárak és fordítás

### Használt könyvtárak és függőségek
* **C szabványos könyvtár (C11):** `<stdio.h>`, `<stdlib.h>`, `<string.h>`, `<stdbool.h>`, `<stdint.h>`, `<ctype.h>`, `<math.h>`.
* **POSIX szálkezelés (`pthread`):** A 3D képkocka oszlopainak párhuzamos kiszámításához (`pthread_create`, `pthread_join`, mutexek és feltételi változók).
* **Operációsrendszer-specifikus API-k:**
  * Windows alatt: `<windows.h>` (`GetConsoleScreenBufferInfo`, `GetSystemTimeAsFileTime`, `Sleep`, `GetAsyncKeyState`, `FindFirstFileA` / `FindNextFileA`).
  * POSIX / Linux alatt: `<sys/ioctl.h>`, `<sys/time.h>`, `<unistd.h>`, `<dirent.h>`.
* **Memóriaellenőrzés:** `debugmalloc.h` (előfeldolgozó makrókkal felüldefiniálja a `malloc`, `calloc`, `realloc`, `free`, `strdup` függvényeket).

### Fordítás parancssorból (`gcc`)
A program `-Wall -Werror` kapcsolókkal figyelmeztetésmentesen lefordul. Linux / HSzK környezetben:

```bash
gcc -std=c11 -Wall -Werror main.c map.c player.c render.c screen.c menu.c platform.c -pthread -lm -o walk3d
```

Windows (MinGW-w64) környezetben:

```bash
gcc -std=c11 -Wall -Werror main.c map.c player.c render.c screen.c menu.c platform.c -pthread -lm -o 3dgame.exe
```

### Fordítás CMake segítségével
A projekt gyökerében található `CMakeLists.txt` használatával:

```bash
cmake -B build
cmake --build build
```

---

## 3. Adatszerkezetek és tervezési megfontolások

### 3.1 `screen` – Kétszintű dinamikus 2D kijelzőpuffer (`screen.h`)

```c
typedef struct screen {
    int width;
    int height;
    char **display;
} screen;
```

* **Tárolt adatok:** A konzolablak aktuális szélessége (`width`), magassága (`height`), valamint egy kétdimenziós karaktertömb (`char **display`), ahol `display[y][x]` az `(x, y)` képernyőcella karaktere.
* **Tervezési megfontolás (kétszintű indirekció):** A terminálablak mérete futásidőben változhat, ezért a puffer mérete fordítási időben nem ismert. A `display` egy dinamikusan foglalt mutatótömb (`char **`), amelynek minden eleme egy külön dinamikusan foglalt karaktertömbre (`char *`) mutat. Ez lehetővé teszi az egyes képernyősorok közvetlen, soronkénti `memcpy()` műveletekkel történő másolását (például a minimap és a debug szöveg ráírásakor, illetve a kimeneti puffer összeállításakor).

### 3.2 `menu_t` és `menu_item` – Dinamikus menürendszer (`menu.h`)

```c
typedef struct menu_item {
    char *text;
    void (*action)(void);
} menu_item;

typedef struct menu_t {
    menu_item *items;
    int count;
    int capacity;
    int selected;
} menu_t;
```

* **Tárolt adatok:** A `menu_t` struktúra tárolja a menüpontok dinamikusan bővülő tömbjét (`items`), az aktuális elemszámot (`count`), a lefoglalt kapacitást (`capacity`) és a kijelölt sor indexét (`selected`). Minden `menu_item` egy dinamikusan foglalt címkeszöveget (`char *text`) és egy művelet-függvénymutatót (`action`) tartalmaz.
* **Tervezési megfontolás (kétszintű indirekció):** A térképválasztó almenüben a `.csv` fájlok száma előre nem ismert, ezért a menüpontok tömbje geometriai növekedéssel (`capacity * 2`, `realloc`) bővül. Mivel minden elem szövege is dinamikusan foglalt (`strdup`), a menü tetszőleges hosszúságú fájlneveket képes tárolni fix pufferméret korlátozása nélkül. A függvénymutatók használata szétválasztja a menü megjelenítését és navigációját az egyes menüpontok üzleti logikájától.

### 3.3 `map` – Labirintustérkép reprezentáció (`map.h`)

```c
typedef struct map {
    int width;
    int height;
    char *m;
    int player_start_x;
    int player_start_y;
} map;
```

* **Tárolt adatok:** A pálya oszlop- és sorszáma (`width`, `height`), a cellákat sorfolytonosan tároló egydimenziós karaktertömb (`m`), valamint a kezdőpozíció koordinátái (`player_start_x`, `player_start_y`).
* **Tervezési megfontolás:** A raycasting algoritmus minden képkockában több ezer cellalekérdezést végez (`y * width + x`). Az egydimenziós, folytonos memóriaterület kiváló gyorsítótár-kihasználást (cache locality) biztosít, és egyetlen `malloc` / `free` párral kezelhető.

### 3.4 `player_model` – Játékosállapot (`player.h`)

```c
typedef struct player_model {
    double x;
    double y;
    double a;
    double fov;
    double speed;
    double turn_speed;
    int render_distance;
} player_model;
```

* **Tárolt adatok:** A játékos szubcellás világkoordinátái (`x`, `y`), nézési irányszöge radiánban (`a`), teljes látószöge (`fov`), mozgási és fordulási sebessége (`speed`, `turn_speed`), valamint a maximális látótávolsága (`render_distance`).
* **Tervezési megfontolás:** A lebegőpontos (`double`) koordináták és sebességértékek lehetővé teszik a folyamatos, képkockaidővel (`elapsed_ms`) arányos mozgást anélkül, hogy a játékos celláról cellára ugrálna.

### 3.5 `ThArr` – Munkaszál-készlet a rendereléshez (`render.c`)

```c
typedef struct ThArr {
    pthread_t *Th;
    int width;
    pthread_mutex_t mtx;
    pthread_cond_t start_cv;
    pthread_cond_t done_cv;
    int frame_id;
    int remaining;
    bool running;
} ThArr;
```

* **Tárolt adatok:** A munkaszálak azonosítóit tároló dinamikus tömb (`Th`), a szálak száma (amely megegyezik a képernyő oszlopszámával), a szinkronizációhoz használt mutex (`mtx`) és két feltételi változó (`start_cv`, `done_cv`), valamint a képkocka-számláló (`frame_id`) és a hátralévő oszlopok száma (`remaining`).
* **Tervezési megfontolás:** Ahelyett, hogy a program minden képkockában új szálakat hozna létre és szüntetne meg, egy állandó munkaszál-készletet (worker pool) tart fenn. A szálak csak képernyő-átméretezéskor épülnek újra, így minimális az operációs rendszer ütemezési terhelése.

---

## 4. Modulok és függvények részletes leírása

### 4.1 `map` modul (`map.h`, `map.c`)

* **`bool load_map(const char *path, map *out_map)`**
  * **Feladat:** Beolvassa a megadott elérési útvonalú `.csv` térképfájlt, ellenőrzi a sorok egyforma szélességét és a kötelező láblécet (`NEPTUN_COD:FF64XM NEV:Kaba Kevin Zsolt`), majd feltölti az `out_map` struktúrát.
  * **Paraméterek:** `path` – a megnyitandó fájl elérési útja (nem lehet `NULL`); `out_map` – a célstruktúra mutatója (nem lehet `NULL`).
  * **Visszatérési érték:** `true` sikeres betöltés esetén, `false` fájlnyitási, formátum- vagy memóriafoglalási hiba esetén (hiba esetén a korábbi érvényes térkép érintetlen marad).
* **`bool save_map_to_file(const char *path, const map *m, const player_model *p)`**
  * **Feladat:** Kiírja a térkép aktuális állapotát CSV formátumban a megadott fájlba. A játékos aktuális cellájába `X` karakter kerül, a fájl végét pedig a kötelező lábléc zárja.
  * **Paraméterek:** `path` – célfájl útvonala; `m` – mentendő térkép; `p` – aktuális játékosállapot.
  * **Visszatérési érték:** `true` sikeres mentéskor, `false` hiba esetén.
* **`void free_map(map *m)`**
  * **Feladat:** Felszabadítja a térkép cellatömbjét (`m->m`), és nullázza a struktúra mezőit.
  * **Paraméterek:** `m` – a felszabadítandó térkép mutatója.

### 4.2 `player` modul (`player.h`, `player.c`)

* **`void setup_player_global(void)`**
  * **Feladat:** Inicializálja a globális `player` példányt: a játékost a betöltött térkép kezdőcellájának közepére (`+0.5, +0.5`) helyezi, és beállítja az alapértelmezett látómezőt ($\pi / 3$), sebességet és látótávolságot.
  * **Előfeltétel:** A `game_map` struktúrának érvényes kezdőkoordinátákkal kell rendelkeznie.
* **`void update_player_movement(double elapsed_ms)`**
  * **Feladat:** Lekérdezi a billentyűzet állapotát, és `elapsed_ms` alapján frissíti a játékos pozícióját (`W`/`S`) és irányszögét (`A`/`D`). Az ütközésvizsgálat tengelyenként külön történik (`is_walkable`), így falnak ütközéskor a játékos a fal mentén csúszva mozoghat tovább. Kezeli a `Q` (kilépés), valamint élérzékeléssel az `M` (minimap) és `N` (debug mód) kapcsolókat.
  * **Paraméterek:** `elapsed_ms` – az előző képkocka óta eltelt idő ezredmásodpercben.

### 4.3 `render` modul (`render.h`, `render.c`)

* **`void render_frame(void)`**
  * **Feladat:** Kiszámítja a teljes 3D képkockát az `output_screen` pufferbe. Ha a kijelző szélessége megváltozott, újraindítja a munkaszálakat, majd jelzi a `start_cv` feltételi változón a szálaknak, és megvárja, amíg minden oszlop elkészül (`done_cv`).
* **`void *calc_column(void *z)`**
  * **Feladat:** Egy munkaszál belépési pontja (`pthread_create`). Várakozik a következő képkocka indítására, kiszámítja a `z` paraméterben kapott oszlopindexhez tartozó sugarat (raycasting), kitölti a mennyezet, a fal és a padló karaktereit, majd jelzi a befejezést.
  * **Paraméterek:** `z` – az oszlop indexe `intptr_t`-ből `void *` típussá alakítva.
  * **Visszatérési érték:** `NULL` a szál leállításakor.
* **`void render_map(void)`**
  * **Feladat:** A játékos körüli 10×10-es terület falait (`#`) és a játékos pozícióját (`P`) egy ideiglenes pufferbe rajzolja, majd átmásolja az `output_screen.display` bal felső sarkába.
* **`void free_screen_workers(void)` és `void free_minimap(void)`**
  * **Feladat:** Leállítják és bevárják (`pthread_join`) a munkaszálakat, megsemmisítik a mutexet és a feltételi változókat, valamint felszabadítják a száltömb és a minimap lefoglalt memóriáját.

### 4.4 `screen` modul (`screen.h`, `screen.c`)

* **`void get_screen_size(void)`**
  * **Feladat:** Elrejti a terminál kurzorát (`\x1b[?25l` ANSI szekvenciával), és meghívja az `update_screen_size()` függvényt a kezdeti puffer lefoglalásához.
* **`void update_screen_size(void)`**
  * **Feladat:** Lekérdezi a konzol méretét. Ha a méret megváltozott, felszabadítja a régi `display` puffert, lefoglalja az új kétdimenziós karaktertömböt, szóközökkel tölti fel, és törli a terminál képernyőjét (`\x1b[2J\x1b[H`).
* **`void render_screen(void)`**
  * **Feladat:** A `display` összes sorát egyetlen összefüggő kimeneti pufferbe másolja ANSI szinkronizációs keretjelzőkkel (`\x1b[?2026h` ... `\x1b[?2026l`), és egyetlen `fwrite()` hívással írja ki a szabványos kimenetre, megszüntetve a képernyő villogását.
* **`void free_screen(void)`**
  * **Feladat:** Felszabadítja a 2D kijelzőpuffert és a kimeneti puffert, majd újra láthatóvá teszi a kurzort (`\x1b[?25h`).

### 4.5 `menu` modul (`menu.h`, `menu.c`)

* **`void menu_init(menu_t *m)` / `void menu_free(menu_t *m)`**
  * **Feladat:** Inicializálja, illetve felszabadítja a menü struktúrát (beleértve az egyes menüpontok dinamikusan foglalt `text` sztringjeit és az `items` tömböt).
* **`bool menu_add_item(menu_t *m, const char *text, void (*action)(void))`**
  * **Feladat:** Hozzáad egy új menüpontot a menühöz, szükség esetén megduplázva az `items` tömb kapacitását.
  * **Visszatérési érték:** `true` siker esetén, `false` memóriafoglalási hiba esetén.
* **`void setup_main_menu(void)`**
  * **Feladat:** Felépíti a főmenüt (`Resume`, `Load Map`, `Save Map`, `Quit`), valamint regisztrálja a program végi automatikus memóriafelszabadítást (`atexit`).
* **`void menu_update_input(menu_t *m)` / `void menu_render(const menu_t *m)`**
  * **Feladat:** Élérzékeléssel feldolgozza a fel/le navigációt (`W`/`S`, nyilak) és az `ENTER` kiválasztást, illetve középre igazítva kirajzolja az aktív menüt az `output_screen` pufferbe.

### 4.6 `platform` modul (`platform.h`, `platform.c`)

* **`int platform_get_console_size(int *cols, int *rows)`** – Lekérdezi a terminál oszlop- és sorszámát (hiba esetén `80 × 24` alapértelmezett értéket állít be; visszatérési értéke `1` siker, `0` hiba esetén).
* **`uint64_t current_timestamp_ms(void)`** – Visszaadja az aktuális időbélyeget ezredmásodpercben a képkockaidő (`elapsed_ms`) méréséhez.
* **`void sleep_ms(int ms)`** – Szünetelteti az aktuális szál futását a megadott ezredmásodpercig.
* **`short platform_get_key_state(int k)`** – Lekérdezi a megadott billentyű aktuális állapotát (Windows alatt `GetAsyncKeyState(k)`, POSIX alatt `0`-t ad vissza).

---

## 5. Fő programciklus, többszálúság és memóriakezelés

### 5.1 Fő játékciklus (`main.c`)
A `main()` függvény inicializálja a kijelzőt, a játékost és a főmenüt, majd belép a `while (running)` ciklusba:
1. Kiszámítja az előző képkocka óta eltelt időt (`elapsed_ms = now - last_time`).
2. Ha a menü aktív (`menu_active`), feldolgozza a menü bemeneteit és kirajzolja a menüt (`menu_render`).
3. Ellenkező esetben minden 60. képkockában ellenőrzi a terminál méretét (`update_screen_size`), frissíti a játékos mozgását (`update_player_movement`), párhuzamosan kiszámítja a 3D nézetet (`render_frame`), majd igény szerint rárajzolja a minimapot (`render_map`) és a képkockasebességet (`Framerate`).
4. Megjeleníti a kész képkockát (`render_screen`), és rövid várakozással (`sleep_ms`) korlátozza a felesleges CPU-terhelést.
5. A ciklusból kilépve sorrendben felszabadítja a minimap puffert, a munkaszálakat, a képernyőpuffert, a térképet és a menüt.

### 5.2 Szinkronizáció és `debugmalloc` használata
* **Szálbiztonság:** A munkaszálak (`calc_column`) futás közben nem végeznek dinamikus memóriafoglalást vagy felszabadítást, és nem hívnak `debugmalloc` függvényeket; kizárólag a már lefoglalt `output_screen.display` és `game_map.m` tömböket olvassák/írják diszjunkt oszlopindexek (`x`) mentén. A képkockák indítását és bevárását a `ScreenWorkers.mtx` mutex és a `start_cv` / `done_cv` feltételi változók védik adatverseny (data race) ellen.
* **Memóriahiba-ellenőrzés:** A `debugmalloc.h` minden fordítási egységben a szabványos fejlécek után van beillesztve. A könyvtár a program leállásakor ellenőrzi, hogy maradt-e felszabadítatlan memóriablokk, illetve történt-e írás a foglalt területek előtti/utáni kanári bájtokba.

---

## 6. Korlátozások és platformfüggőségek

* **Billentyűzet-kezelés:** A valós idejű, nem blokkoló billentyűállapot-lekérdezés (`GetAsyncKeyState`) Windows-specifikus. POSIX rendszereken a program lefordul, de a `platform_get_key_state()` csonk implementációként `0`-t ad vissza.
* **Szöveges raycasting:** A megjelenítés cellaalapú raycastingot használ egységes falmagassággal és textúrák nélkül; a mélységérzetet a távolságalapú ASCII karakterárnyékolás biztosítja.