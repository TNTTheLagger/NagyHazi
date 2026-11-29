# NHF 1. – Feladatkiírás

**Projekt címe:** Walk3D  
**Készítő:** Kaba Kevin Zsolt  
**Neptun kód:** FF64XM  
**Dátum:** 2025. november 12.

---

## 1. A projekt célja

A Walk3D egy **konzolalapú 3D labirintus-megjelenítő program**. Szöveges módon, ASCII karakterekkel rajzolja ki a 3D környezetet, és lehetővé teszi a játékos számára, hogy billentyűzettel mozoghasson a labirintusban belső nézetes (first-person) perspektívából.

A program különlegessége, hogy nem igényel grafikus gyorsítást vagy grafikus felhasználói felületet (GUI) – teljes egészében a parancssori ablakban fut.

---

## 2. Mit tud a program?

A felhasználó a következő műveleteket végezheti el:

* Különböző `.csv` formátumú térképfájlok betöltése és váltása.
* Mozgás és forgás a labirintusban belső nézetes (first-person) nézőpontból.
* Az aktuális térkép és játékospozíció mentése fájlba.
* Menü használata a játék szüneteltetéséhez, térkép betöltéséhez, mentéséhez és a programból való kilépéshez.
* Debug mód be- és kikapcsolása (képkockasebesség / FPS megjelenítése).
* Minimap (felülnézeti térkép) be- és kikapcsolása a képernyő bal felső sarkában.

---

## 3. Bemeneti adatok

A program `.csv` formátumú térképfájlokat használ bemenetként, amelyeket a felhasználó a **Load Map** menüpontból választhat ki.

### Térképfájl formátuma (`.csv`)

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

## 4. Kimeneti adatok

A program alapértelmezés szerint nem hoz létre kimeneti fájlt, kivéve ha a felhasználó a **Save Map** menüpontot választja. Ekkor az aktuális térkép és a játékos pozíciója egy `.csv` fájlba kerül mentésre (`map_saved.csv`, illetve a betöltött térképfájl neve).

A képernyőn a 3D környezetet ASCII karakterekkel jeleníti meg:

* **Falak:** `#`, `@`, `M` stb. különböző árnyalatokban (minél közelebb van a fal, annál sötétebb karakter jelenik meg)
* **Padló:** `.`, `'`, `,`, `~` stb. távolságalapú gradienssel
* **Mennyezet / üres tér:** szóköz (`' '`) karakter

---

## 5. Várható működés

1. A program elindítása után megjelenik a főmenü.
2. A felhasználó betölthet egy térképet a **Load Map** menüpont segítségével.
3. A betöltés után belső nézetben navigálhat a labirintusban (`W`, `A`, `S`, `D`).
4. Az `M` billentyűvel ki- és bekapcsolható a minimap, az `N` billentyűvel pedig a debug mód.
5. Az `ESC` billentyű megnyomása megnyitja a menüt.
6. A `Q` billentyű megnyomása leállítja a játékciklust és kilép a programból.
7. A program leállításakor minden dinamikusan lefoglalt memória felszabadításra kerül.

---

## 6. Korlátozások

* Elsődlegesen Windows operációs rendszert céloz meg (a valós idejű billentyűzet-lekérdezés a Windows API-ra épül).
* A konzolablaknak legalább 80×24 karakteres méretűnek kell lennie.
* A raycasting alapú 3D megjelenítés textúrák nélküli, és csak a falat, a padlót, valamint a mennyezetet különbözteti meg.