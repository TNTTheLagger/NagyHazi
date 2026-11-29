//NEPTUN_COD:FF64XM NEV:Kaba Kevin Zsolt
/**
 * @file map.h
 * @brief Térkép betöltése és mentése a Walk3D-ben.
 *
 * Ez a modul a labirintustérképek CSV fájlokból történő beolvasását és az
 * aktuális térkép (a játékos pozíciójával jelölve) CSV fájlba írását kezeli.
 *
 * Térképfájl formátum (.csv):
 * - Egy sor egy labirintussort ír le, a cellák vesszővel elválasztva.
 * - '#' = fal
 * - '.' = üres, járható padló
 * - 'X' vagy 'x' = játékos kezdőpozíciója (belsőleg '.'-ként tárolódik)
 * - Minden sor ugyanannyi oszlopot kell tartalmazzon.
 * - Az utolsó sorban szerepelnie kell a "NEPTUN_COD:FF64XM NEV:Kaba Kevin Zsolt" láblécnek.
 *
 * Példa érvényes térképfájlra:
 * @code
 * #,#,#,#
 * #,.,.,#
 * #,X,.,#
 * #,#,#,#
 * NEPTUN_COD:FF64XM NEV:Kaba Kevin Zsolt
 * @endcode
 *
 * @author Kaba Kevin Zsolt (Neptun: FF64XM)
 */

#ifndef INC_3DGAME_MAP_H
#define INC_3DGAME_MAP_H

/**
 * @brief Egy 2D labirintus/térkép reprezentációja CSV fájlból betöltve.
 *
 * A térkép egy egydimenziós @a m tömbben tárolódik, amelynek mérete
 * width * height. Az (x, y) koordinátájú cella az y * width + x indexen érhető el.
 */
typedef struct map {
    /** @brief A térkép szélessége cellákban (oszlopok száma). */
    int width;
    /** @brief A térkép magassága cellákban (sorok száma). */
    int height;
    /**
     * @brief Egydimenziós cellatömb (width * height elem).
     *
     * '#' falat, '.' padlót jelöl. A játékos kezdőcellája '.'-ként
     * tárolódik, miután a kezdőkoordináták rögzítésre kerültek. A tömböt
     * a load_map() foglalja dinamikusan; a hívónak kell felszabadítania.
     */
    char *m;
    /** @brief A játékos kezdőpozíciójának X koordinátája (oszlop). */
    int player_start_x;
    /** @brief A játékos kezdőpozíciójának Y koordinátája (sor). */
    int player_start_y;
} map;

/**
 * @brief Térkép betöltése CSV fájlból.
 *
 * A térkép szélességét az első sorból olvassa ki (vesszők száma alapján),
 * megszámolja a sorokat, ellenőrzi a lábléc sort, memóriát foglal a
 * cellatömbnek, és feltölti a tartalommal. A játékos kezdőjele ('X'/'x')
 * a player_start_x / player_start_y mezőkbe kerül, maga a cella pedig
 * padlóként ('.') tárolódik. A sorban nem szereplő cellák padlók ('.')
 * maradnak, mivel a tömb előzetesen '.' karakterekkel van feltöltve.
 *
 * Ha a fájl nem nyitható meg (vagy NULL az útvonal), hibaüzenetet ír ki és
 * nullázott @ref map struktúrát ad vissza. Sérült fájl (hiányzó/hibás lábléc,
 * érvénytelen méretek) vagy memóriafoglalási hiba esetén exit(EXIT_FAILURE)-rel
 * kilép.
 *
 * @param file_path A betöltendő .csv térképfájl elérési útja.
 * @return A betöltött @ref map struktúra (megnyitási hiba esetén nullázott).
 * @note A visszaadott térkép egy dinamikusan foglalt @c m tömböt birtokol;
 *       a hívónak kell felszabadítania (pl. free(map.m)), mielőtt új
 *       térképre cseréli.
 */
map load_map(char file_path[]);

/**
 * @brief Az aktuális játéktérkép mentése CSV fájlba.
 *
 * Az aktuális játéktérképet (@ref game_map) ugyanabban a CSV formátumban
 * menti lemezre, mint amilyenben a beolvasás történik. A játékos aktuális
 * pozícióját 'X' karakterrel jelöli a megfelelő cellában, a többi cellát
 * '#' (fal) vagy '.' (padló) karakterként írja ki. A fájlt a
 * "NEPTUN_COD:FF64XM NEV:Kaba Kevin Zsolt" lábléc zárja.
 *
 * Ha @a fname NULL vagy üres karakterlánc, a térkép a "map_saved.csv"
 * fájlba kerül mentésre.
 *
 * @param fname Kimeneti fájlnév, vagy NULL / "" az alapértelmezett
 *              "map_saved.csv" használatához.
 */
void save_map_to_file(const char *fname);

#endif // INC_3DGAME_MAP_H