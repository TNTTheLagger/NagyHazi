# NHF 2. – Pontosított specifikáció

**Projekt címe:** Walk3D  
**Készítő:** Kaba Kevin Zsolt  
**Neptun kód:** FF64XM  
**Dátum:** 2025. november 12.

---

## 1. Áttekintés

A Walk3D egy konzolalapú, interaktív 3D labirintus-megjelenítő program. ASCII karakterekkel rajzolja ki a 3D környezetet a terminálban, és a felhasználó billentyűzettel irányíthatja a játékost a labirintusban. A program egy időalapú főciklust futtat, amely folyamatosan frissíti a játékos állapotát és újrarajzolja a képkockát.

---

## 2. Bemeneti adatok

### 2.1 Térképfájl (`.csv`)

A program `.csv` formátumú térképfájlokat olvas be, amelyeket a felhasználó a **Load Map** menüpontból választhat ki.

**Formátum:**
* Minden sor a labirintus egy sorát írja le, a cellákat vesszővel elválasztva.
* `#` = fal
* `.` = üres, járható padló
* `X` / `x` = játékos kezdőpozíciója (belsőleg `.`-ként tárolódik)
* Minden sorban ugyanannyi oszlopnak kell lennie.
* A fájl utolsó sorában a következő láblécnek kell szerepelnie:
  `NEPTUN_COD:FF64XM NEV:Kaba Kevin Zsolt`

**Példa:**

```csv
#,#,#,#
#,.,.,#
#,X,.,#
#,#,#,#
NEPTUN_COD:FF64XM NEV:Kaba Kevin Zsolt
```

### 2.2 Billentyűzet-bemenetek

A program folyamatosan lekérdezi a billentyűzet állapotát:

| Billentyű | Művelet (játék közben) | Művelet (menüben) |
|-----------|------------------------|-------------------|
| W / fel nyíl | Előre mozgás | Felfelé lépkedés a menüben |
| S / le nyíl | Hátrafelé mozgás | Lefelé lépkedés a menüben |
| A / bal nyíl | Balra fordulás | — |
| D / jobb nyíl | Jobbra fordulás | — |
| ENTER | — | Kijelölt elem kiválasztása |
| ESC | Menü megnyitása / bezárása | — |
| Q | Azonnali kilépés | — |
| M | Minimap be- és kikapcsolása | — |
| N | Debug mód be- és kikapcsolása | — |

---

## 3. Kimeneti adatok

### 3.1 Képernyőkimenet

A program a terminálablakban megjeleníti a 3D környezetet:

* **Falak:** `#`, `@`, `M` stb. karakterek különböző árnyalatokban. Minél közelebb van a fal, annál sötétebb karakter jelenik meg.
* **Padló:** `.`, `'`, `,`, `~` stb. karakterek távolságalapú gradienssel.
* **Mennyezet / üres tér:** szóköz (`' '`) karakter a horizont felett.

### 3.2 Mentési fájl

Ha a felhasználó a **Save Map** menüpontot választja, a program az aktuális térképet a játékos pozíciójával együtt `.csv` fájlba menti:

* Alapértelmezett fájlnév: `map_saved.csv`
* Ha egy fájl már be volt töltve, az felülíródik.
* A játékos aktuális pozíciója `X`-ként kerül mentésre.
* A fájl végét a `NEPTUN_COD:FF64XM NEV:Kaba Kevin Zsolt` lábléc zárja.

---

## 4. Belső működés

### 4.1 Főciklus (`main.c`)

A `main()` függvény:

1. Inicializálja a képernyő méretét (`get_screen_size`).
2. Beállítja a játékost a betöltött térkép alapján (`setup_player_global`).
3. Létrehozza a főmenüt (`setup_main_menu`).
4. Futtatja a főciklust addig, amíg a `running` változó igaz:
   - Ha a menü aktív, feldolgozza a menü bemeneteit.
   - Minden 60. képkockában ellenőrzi és frissíti a képernyő méretét.
   - Frissíti a játékos mozgását időalapúan (`update_player_movement`).
   - Rendereli a 3D képkockát (`render_frame`).
   - Ha be van kapcsolva, kirajzolja a minimapot (`render_map`).
   - Ha be van kapcsolva, megjeleníti a debug információt (`Framerate`).
   - Kiírja a képernyőpuffert a terminálra (`render_screen`).
   - Törli a puffer tartalmát a következő képkockához.
   - Az `ESC` billentyű hatására megnyitja a menüt.
5. Kilépéskor felszabadítja az összes lefoglalt erőforrást (térkép, menü, képernyőpuffer, munkaszálak, minimap).

### 4.2 Térképbetöltés (`map.c`)

A `load_map()` függvény:

1. Megnyitja a `.csv` fájlt.
2. Az első sor vesszőszámából kiszámítja a térkép szélességét.
3. Megszámolja a sorokat a térkép magasságának meghatározásához.
4. Érvényesíti a lábléc sort; hiba esetén megszakítja a betöltést (`false` visszatérési értékkel).
5. Memóriát foglal a cellatömbnek (`width * height` bájt).
6. Feltölti a cellákat a fájl tartalmával (`#`, `.`, `X`/`x`).
7. Az `X`/`x` cellákat `.`-ként tárolja, a kezdőkoordinátákat pedig a `player_start_x` / `player_start_y` mezőkbe menti.

A `save_map_to_file()` függvény az aktuális térképet menti CSV formátumban a játékos pozíciójával együtt.

### 4.3 Játékosmozgás (`player.c`)

A `setup_player_global()` beállítja a kezdőpozíciót, a nézési irányt, a látómezőt, a sebességet és a látótávolságot.

Az `update_player_movement(double elapsed_ms)`:

* **W / S:** Előre-/hátraléptetés a játékos nézési iránya szerint (`sin`, `cos` függvényekkel), tengelyenkénti ütközésvizsgálattal (így a fal mentén csúszva is akadálytalanul mozoghat).
* **A / D:** Balra/jobbra fordulás (`player.a` módosítása).
* **Q:** `running = false` beállítása.
* **M:** `map_shown` állapotának váltása (élérzékeléssel, blokkoló várakozás nélkül).
* **N:** `debug_mode` állapotának váltása (élérzékeléssel, blokkoló várakozás nélkül).

A mozgás időalapúan történik, ezért sebessége független a számítógép teljesítményétől.

### 4.4 Képernyőrenderelés (`screen.c`, `render.c`)

A `render_frame()` párhuzamosan számítja ki az összes oszlopot `pthread` munkaszálakkal (`calc_column`):

1. Minden szál egy sugarat számít ki a játékos nézési iránya és a látómező alapján.
2. A sugarat lépteti addig, amíg falat nem talál vagy el nem éri a `render_distance` határt.
3. A fal árnyalatát a távolság alapján állítja be (`get_shade`).
4. A mennyezet üres (`' '`), a padló pedig távolságalapú gradienssel van kitöltve.

A `render_screen()` egyetlen összefüggő karakterláncba másolja a puffert, és egyetlen `fwrite()` hívással írja ki a képernyőre, ami minimalizálja a villogást.

A `render_map()` egy 10×10-es minimapot rajzol a képernyő bal felső sarkába, ahol a `#` a falakat, a `P` pedig a játékost jelöli.

### 4.5 Menürendszer (`menu.c`)

A menü egy `menu_t` struktúrából áll, amely `menu_item` elemeket tartalmaz (szöveg + művelet-függvénypointer).

* **Főmenü:** `Resume`, `Save map` (ha van betöltött térkép), `Load map`, `Quit`.
* **Térképmenü:** `<- Back` + a mappa `.csv` fájljai.

A `menu_update_input()` a nyílbillentyűkkel (`W`/`S` vagy fel/le nyíl) navigál, `ENTER`-rel pedig kiválaszt. A `Resume` és `Save map` menüpontok automatikusan megjelennek vagy eltűnnek attól függően, hogy van-e betöltött térkép.

### 4.6 Platformabsztrakció (`platform.c`)

| Függvény | Windows implementáció | POSIX implementáció |
|----------|-----------------------|---------------------|
| `platform_get_console_size` | `GetConsoleScreenBufferInfo` | `ioctl(TIOCGWINSZ)` |
| `current_timestamp_ms` | `GetSystemTimeAsFileTime` | `gettimeofday` |
| `sleep_ms` | `Sleep` | `usleep` |
| `platform_get_key_state` | `GetAsyncKeyState` | Nincs implementálva (0-t ad vissza) |

### 4.7 Memória-hibakeresés (`debugmalloc.h`)

A `debugmalloc.h` előfeldolgozó makrókkal felüldefiniálja a `malloc`, `calloc`, `realloc`, `free`, `strdup` és `strndup` függvényeket. Minden foglaláshoz kanári bájtokat helyez a blokk elejére és végére, ezzel detektálva a memóriatúlindexelést. A program kilépésekor ellenőrzi és naplózza az esetleges memóriaszivárgásokat.

---

## 5. Adatszerkezetek

| Struktúra | Fájl | Leírás |
|-----------|------|--------|
| `map` | `map.h` | Térkép: szélesség, magasság, cellatömb, kezdőpozíció |
| `player_model` | `player.h` | Játékos: `x`, `y`, nézési irány, látómező, sebesség, látótávolság |
| `screen` | `screen.h` | Konzolos puffer: szélesség, magasság, 2D karaktertömb |
| `menu_item` | `menu.h` | Menüelem: szöveg, művelet-függvénypointer |
| `menu_t` | `menu.h` | Menü: elemek tömbje, darabszám, kapacitás, kijelölt index |
| `ThArr` | `render.c` | Munkaszál-készlet (worker pool): szálak, mutex, feltételi változók, keretállapot |
| `DebugmallocEntry` | `debugmalloc.h` | Foglalt blokk metaadatai (cím, méret, forrásfájl, sorszám) |
| `DebugmallocData` | `debugmalloc.h` | Singleton állapot: naplófájl, statisztikák, hasítótábla |

---

## 6. Fő függvények

| Függvény | Fájl | Leírás |
|----------|------|--------|
| `load_map` | `map.c` | Térkép betöltése CSV fájlból |
| `save_map_to_file` | `map.c` | Térkép mentése CSV fájlba |
| `setup_player_global` | `player.c` | Játékos inicializálása |
| `update_player_movement` | `player.c` | Játékos mozgásának frissítése |
| `get_screen_size` | `screen.c` | Kijelző inicializálása |
| `update_screen_size` | `screen.c` | Kijelző méretének frissítése |
| `render_screen` | `screen.c` | Képernyőpuffer kimenetre írása |
| `render_frame` | `render.c` | 3D képkocka renderelése (párhuzamosan) |
| `render_map` | `render.c` | Minimap renderelése |
| `calc_column` | `render.c` | Egy oszlop kiszámítása munkaszálon belül |
| `menu_init` | `menu.c` | Menü inicializálása |
| `menu_add_item` | `menu.c` | Elem hozzáadása menühöz |
| `menu_render` | `menu.c` | Menü renderelése |
| `menu_update_input` | `menu.c` | Menü bemeneteinek feldolgozása |
| `setup_main_menu` | `menu.c` | Főmenü beállítása |
| `platform_get_console_size` | `platform.c` | Konzol méretének lekérése |
| `current_timestamp_ms` | `platform.c` | Időbélyeg lekérése ms-ben |
| `sleep_ms` | `platform.c` | Várakozás megadott ms ideig |
| `platform_get_key_state` | `platform.c` | Billentyű állapotának lekérése |

---

## 7. Kimenő fájlok

| Fájl | Leírás |
|------|--------|
| `map_saved.csv` | Mentett térkép (alapértelmezett) |
| `<betöltött_fájl>.csv` | Felülírt térkép, ha volt betöltött fájl |

---

## 8. Korlátozások és feltételezések

* A program Windowsra van optimalizálva (a valós idejű billentyűzet-lekérdezés a Windows API-hoz kötött).
* A konzolablaknak legalább 80×24 karakteres méretűnek kell lennie.
* A raycasting alapú 3D megjelenítés textúrák nélküli, és csak a falat, a padlót, valamint a mennyezetet különbözteti meg.
* A `debugmalloc` nem szálbiztos (csak a fő szálon végzett foglalásokhoz használatos).