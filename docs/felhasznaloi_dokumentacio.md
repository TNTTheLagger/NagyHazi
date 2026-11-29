# Walk3D – Felhasználói dokumentáció

**Projekt címe:** Walk3D  
**Készítő:** Kaba Kevin Zsolt  
**Neptun kód:** FF64XM  
**Dátum:** 2025. november 12.

---

## 1. A program célja

A **Walk3D** egy konzolablakban futó, interaktív 3D labirintus-megjelenítő alkalmazás. A program grafikus felület (GUI) és dedikált grafikus gyorsítás nélkül, kizárólag ASCII karakterek segítségével rajzolja ki a térbeli környezetet a terminálban, és belső nézetes (first-person) navigációt tesz lehetővé.

A felhasználó saját vagy előre elkészített `.csv` formátumú pályákat tölthet be, bejárhatja a labirintust, valós időben megjelenítheti a felülnézeti térképet (minimap) és a teljesítményadatokat, valamint elmentheti az aktuális játékállást.

---

## 2. Rendszerkövetelmények és a program indítása

### Rendszerkövetelmények
* **Operációs rendszer:** Windows (a valós idejű, folyamatos billentyűzet-lekérdezés a Windows API-ra épül).
* **Konzolablak mérete:** Legalább **80 × 24 karakter** (nagyobb ablakméret esetén a megjelenítés automatikusan igazodik a terminál méretéhez).
* **Térképfájlok:** Legalább egy érvényes `.csv` kiterjesztésű pályafájl a program munkakönyvtárában.

### Indítás
1. Nyisson meg egy parancssort (Command Prompt) vagy Windows Terminal ablakot.
2. Lépjen be abba a könyvtárba, amely a lefordított végrehajtható fájlt és a `.csv` térképfájlokat tartalmazza.
3. Indítsa el a programot:

   ```bash
   3dgame.exe
   ```

Indítás után a program elrejti a villogó kurzort, és azonnal megjeleníti a főmenüt.

---

## 3. Menürendszer használata

A menüben a **W** / **Fel nyíl** és az **S** / **Le nyíl** billentyűkkel lehet lépkedni a menüpontok között, a kiválasztás pedig az **ENTER** billentyűvel történik.

### Főmenü pontjai

| Menüpont | Elérhetőség | Funkció |
|----------|-------------|---------|
| **Resume** | Csak betöltött térkép esetén | Visszatérés a játékba a menü bezárásával. |
| **Load Map** | Mindig elérhető | Megnyitja a munkakönyvtárban található `.csv` térképfájlok listáját. |
| **Save Map** | Csak betöltött térkép esetén | Elmenti az aktuális pályát és a játékos jelenlegi pozícióját `.csv` fájlba. |
| **Quit** | Mindig elérhető | Biztonságosan leállítja a programot, felszabadítja a memóriát, és visszaállítja a kurzort. |

### Térkép kiválasztása (`Load Map`)
* A **Load Map** menüpontot kiválasztva a program kilistázza a könyvtárban található összes `.csv` fájlt.
* A lista tetején szereplő **`<- Back`** (vissza) opcióval módosítás nélkül visszatérhet a főmenübe.
* Egy pályafájl kiválasztásakor a program betölti a labirintust, a játékost a kezdőpozícióra helyezi, és automatikusan elindítja a 3D nézetet.

---

## 4. Irányítás játék közben

A labirintusban való mozgás folyamatos, időalapú vezérléssel működik, így több billentyű egyidejű lenyomása (például előrehaladás közbeni fordulás) is támogatott:

| Billentyű | Művelet | Leírás |
|-----------|---------|--------|
| **W** | Előre mozgás | A játékos a nézési iránya felé halad. Falnak ütközéskor a fal mentén csúszva folytatja a mozgást. |
| **S** | Hátrafelé mozgás | A játékos a nézési irányával ellentétes irányba lép. |
| **A** | Balra fordulás | A kamera és a nézési irány balra fordul. |
| **D** | Jobbra fordulás | A kamera és a nézési irány jobbra fordul. |
| **M** | Minimap kapcsolása | Ki- vagy bekapcsolja a képernyő bal felső sarkában látható 10×10-es felülnézeti térképet. |
| **N** | Debug mód kapcsolása | Ki- vagy bekapcsolja az aktuális képkockasebesség (`Framerate`) megjelenítését. |
| **ESC** | Menü megnyitása | Szünetelteti a játékot és megnyitja a főmenüt. |
| **Q** | Azonnali kilépés | Leállítja a játékciklust és kilép az alkalmazásból. |

---

## 5. Bemeneti és kimeneti fájlok

### 5.1 Bemeneti térképfájlok (`.csv`)

A program pontosvessző helyett **vesszővel elválasztott** (`.csv`) szöveges fájlokból olvassa be a pályákat.

#### Megengedett cellaértékek
* `#` – Áthatolhatatlan fal.
* `.` – Üres, járható padló.
* `X` vagy `x` – A játékos kezdőpozíciója (betöltéskor a program járható cellaként kezeli, és a játékost a cella középpontjába helyezi).

#### Formai követelmények
1. A labirintus minden sorának **azonos számú oszlopból** kell állnia.
2. A pálya széleit ajánlott `#` falakkal körbevenni, hogy a játékos ne lásson ki a pályáról.
3. A fájl **utolsó sorának** pontosan a következő azonosító láblécet kell tartalmaznia:

```text
NEPTUN_COD:FF64XM NEV:Kaba Kevin Zsolt
```

#### Példa érvényes térképfájlra

```csv
#,#,#,#,#,#
#,X,.,.,.,#
#,.,#,#,.,#
#,.,.,.,.,#
#,#,#,#,#,#
NEPTUN_COD:FF64XM NEV:Kaba Kevin Zsolt
```

### 5.2 Képernyőkimenet

A terminálablakban megjelenő 3D nézet három rétegből áll:
* **Mennyezet:** A látóhatár feletti terület üres szóköz karakterekkel jelenik meg.
* **Falak:** A távolságtól függő árnyalással (`$`, `@`, `#`, `M`, `+`, `:`, `.` stb.) rajzolódnak ki; minél közelebb van egy fal, annál sűrűbb karakter jelöli.
* **Padló:** A képernyő aljától a horizontig távolságalapú karaktergradienssel jelenik meg.
* **Minimap (opcionális):** Bekapcsolt állapotban a bal felső sarokban a `#` karakterek a környező falakat, a `P` karakter pedig a játékos aktuális celláját mutatja.

### 5.3 Mentési kimenet (`Save Map`)

A **Save Map** menüpont kiválasztásakor a program elmenti a labirintus szerkezetét és a játékos aktuális pozícióját:
* Ha a pálya egy betöltött fájlból származik, a program felülírja azt az aktuális játékospozícióval (`X` karakterrel jelölve a játékos aktuális celláját).
* Ha nincs rögzített forrásfájl, a mentés a `map_saved.csv` fájlba történik.
* A mentett fájl végére automatikusan bekerül a kötelező lábléc sor.

---

## 6. Hibakezelés és gyakori tudnivalók

* **Érvénytelen térképfájl:** Ha a kiválasztott `.csv` fájl sérült, nem olvasható, nem egyforma hosszú sorokat tartalmaz, vagy hiányzik belőle a kötelező lábléc, a program elutasítja a betöltést, és nem írja felül az esetlegesen korábban betöltött érvényes pályát.
* **Konzol átméretezése futás közben:** A program rendszeresen ellenőrzi a terminálablak méretét. Átméretezés esetén a képernyőpuffer és a megjelenítés automatikusan alkalmazkodik az új szélességhez és magassághoz.
* **Billentyűk ragadása elkerülése:** A menüben és a gyorsbillentyűknél (`M`, `N`) élérzékelés működik, így egy gombnyomás csak egyszer hajtódik végre akkor is, ha a billentyűt hosszabban nyomva tartja.
* **Billentyűk ragadása elkerülése:** A menüben és a gyorsbillentyűknél (`M`, `N`) élérzékelés működik, így egy gombnyomás csak egyszer hajtódik végre akkor is, ha a billentyűt hosszabban nyomva tartja.