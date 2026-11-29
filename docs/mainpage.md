# Walk3D – Projekt áttekintés

**Projekt címe:** Walk3D  
**Készítő:** Kaba Kevin Zsolt  
**Neptun kód:** FF64XM  
**Dátum:** 2025. november 12.

---

## Bemutatkozás

A Walk3D egy **konzolalapú 3D labirintus-megjelenítő program**. Szöveges módon, ASCII karakterekkel rajzolja ki a 3D környezetet a terminálban, és lehetővé teszi a játékos számára, hogy billentyűzettel mozoghasson a labirintusban belső nézetes (first-person) perspektívából.

A program különlegessége, hogy nem igényel dedikált grafikus gyorsítást vagy grafikus felhasználói felületet (GUI) – teljes egészében a parancssori ablakban fut.

---

## Dokumentációk

A dokumentáció az alábbi részekből áll:

| Dokumentáció | Leírás | Fájl |
|--------------|--------|------|
| **Feladatkiírás (NHF 1)** | A projekt célja, bemeneti és kimeneti adatok, várható működés, korlátozások. | [feladatkiiras.md](feladatkiiras.md) |
| **Pontosított specifikáció (NHF 2)** | Részletes specifikáció: bemenetek, kimenetek, belső működés, adatszerkezetek. | [specifikacio.md](specifikacio.md) |
| **Felhasználói dokumentáció** | Rendszerkövetelmények, indítás, menürendszer, irányítás és térképformátum. | [felhasznaloi_dokumentacio.md](felhasznaloi_dokumentacio.md) |
| **Programozói dokumentáció** | Modulok felépítése, fordítási lépések, adatszerkezetek és függvények leírása. | [programozoi_dokumentacio.md](programozoi_dokumentacio.md) |
| **Forráskód** | A teljes C forráskód és fejlécfájlok. | `src/` mappa |

---

## A program indítása

1. Nyisson meg egy terminált vagy parancssort.
2. Navigáljon a programot tartalmazó mappába.
3. Futtassa a végrehajtható fájlt:

   ```bash
   3dgame.exe
   ```

A főmenü automatikusan megjelenik a program indításakor.

---

## Főmenü pontjai

| Menüpont | Leírás |
|----------|--------|
| **Resume** | Játék folytatása (csak ha van betöltött térkép). |
| **Load Map** | `.csv` formátumú térképfájlok listájának megnyitása és betöltése. |
| **Save Map** | Az aktuális térkép és játékospozíció mentése fájlba. |
| **Quit** | Biztonságos kilépés a programból. |

Játék közben az `ESC` billentyű megnyomásával nyitható meg vagy zárható be a menü.

---

## Irányítás billentyűzettel (játék közben)

| Billentyű | Művelet |
|-----------|---------|
| **W** | Előre mozgás |
| **S** | Hátrafelé mozgás |
| **A** | Balra fordulás |
| **D** | Jobbra fordulás |
| **ESC** | Menü megnyitása / bezárása |
| **Q** | Azonnali kilépés a programból |
| **M** | Minimap be- és kikapcsolása |
| **N** | Debug mód be- és kikapcsolása |

---

## Térképfájl formátuma (`.csv`)

Minden sor a labirintus egy sorát írja le, a cellákat vesszővel elválasztva:

| Jel | Jelentés |
|-----|----------|
| `#` | Fal |
| `.` | Üres, járható padló |
| `X` / `x` | Játékos kezdőpozíciója |

Minden sorban ugyanannyi oszlopnak kell lennie. A fájl utolsó sorában a következő láblécnek kell szerepelnie:

```text
NEPTUN_COD:FF64XM NEV:Kaba Kevin Zsolt
```

**Példa:**

```csv
#,#,#,#
#,.,.,#
#,X,.,#
#,#,#,#
NEPTUN_COD:FF64XM NEV:Kaba Kevin Zsolt
```

---

## Fordítás és dokumentáció generálása

A projekt fordítása `gcc` fordítóval:

```bash
gcc -std=c11 -Wall -Werror main.c map.c player.c render.c screen.c menu.c platform.c -pthread -lm -o 3dgame.exe
```

A Doxygen dokumentáció (HTML és PDF) a CMake `docs` céljának futtatásával készíthető el:

```bash
cmake --build <build_mappa> --target docs
```

A HTML kimenet a `<build_mappa>/docs/` mappában, a PDF pedig a `pdf_docs/3dGame_Manual.pdf` fájlban található.