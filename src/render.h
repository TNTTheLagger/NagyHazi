//NEPTUN_COD:FF64XM NEV:Kaba Kevin Zsolt
/**
 * @file render.h
 * @brief 3D raycasting képkocka renderelés és minimap megjelenítés.
 *
 * Ez a modul a 3D labirintus megjelenítéséért felelős raycasting algoritmust
 * deklarálja többszálú (pthread) végrehajtással, valamint a minimap
 * (térképnézet) kirajzolását és az erőforrások felszabadítását.
 *
 * A renderelés több munkaszálon fut párhuzamosan: minden oszlophoz egy saját
 * szál számítja ki a falat és a padlót (calc_column), a fő szál pedig
 * megvárja az összes oszlop elkészültét (render_frame).
 *
 * @author Kaba Kevin Zsolt (Neptun: FF64XM)
 */

#ifndef INC_3DGAME_RENDER_H
#define INC_3DGAME_RENDER_H

/**
 * @brief Képernyőfeldolgozó munkaszálak leállítása és felszabadítása.
 *
 * Leállítja a szálakat, megvárja a befejezésüket (pthread_join), felszabadítja
 * a lefoglalt memóriát és megszünteti a szinkronizációs primitíveket.
 */
void free_screen_workers(void);

/**
 * @brief Egy oszlop kiszámítása munkaszálon belül (pthread belépési pont).
 *
 * Ez a függvény a pthread_create által indított szál belépési pontja. Várakozik
 * a következő képkocka jelzésére, kiszámítja a hozzárendelt oszlop falát és
 * padlóját, majd jelzi a befejezést.
 *
 * @param z A kezelendő oszlop indexe (void * pointerként átadva).
 * @return NULL.
 */
void *calc_column(void *z);

/**
 * @brief Egy teljes 3D képkocka renderelése a kijelző pufferébe.
 *
 * Újraindítja a munkaszálakat, ha a kijelző szélessége megváltozott, majd
 * párhuzamosan kiszámítja az összes oszlopot, és megvárja, amíg minden szál
 * elkészül.
 */
void render_frame(void);

/**
 * @brief Minimap (térképnézet) renderelése a kijelző bal felső sarkába.
 *
 * A játékos körüli falakat ('#') és a játékos pozícióját ('P') rajzolja ki
 * a kijelző felső részére.
 */
void render_map(void);

/**
 * @brief Minimap ideiglenes pufferének felszabadítása.
 */
void free_minimap(void);

#endif // INC_3DGAME_RENDER_H