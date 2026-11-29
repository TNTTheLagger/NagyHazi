//NEPTUN_COD:FF64XM NEV:Kaba Kevin Zsolt
/**
 * @file platform.h
 * @brief Operációsrendszer-függő műveletek absztrakciós rétege.
 *
 * Ez a modul a platformfüggő műveleteket (konzol mérete, időbélyeg, várakozás,
 * billentyűzet állapota) absztrahálja, hogy a program többi része független
 * maradjon a futtató operációs rendszertől (Windows / POSIX).
 *
 * Windows esetén a Win32 API-t (<windows.h>) használja, POSIX rendszereken
 * pedig a <sys/ioctl.h>, <sys/time.h> és <unistd.h> felületeket.
 *
 * @author Kaba Kevin Zsolt (Neptun: FF64XM)
 */

#ifndef INC_3DGAME_PLATFORM_H
#define INC_3DGAME_PLATFORM_H

#include <stdint.h>

/**
 * @brief Konzolablak méretének lekérése oszlopokban és sorokban.
 *
 * Windows esetén a GetConsoleScreenBufferInfo(), POSIX esetén az
 * ioctl(TIOCGWINSZ) hívást használja. Hiba esetén 80x24 alapértelmezett
 * méretet állít be.
 *
 * @param cols Kimeneti mutató az oszlopok számának tárolásához.
 * @param rows Kimeneti mutató a sorok számának tárolásához.
 * @return 1: siker esetén, 0: hiba esetén.
 */
int platform_get_console_size(int *cols, int *rows);

/**
 * @brief Aktuális időbélyeg lekérése ezredmásodpercben.
 *
 * A Unix epoch óta eltelt időt adja vissza ezredmásodpercben.
 *
 * @return Az aktuális idő ezredmásodpercben (uint64_t).
 */
uint64_t current_timestamp_ms(void);

/**
 * @brief Végrehajtás szüneteltetése megadott ezredmásodpercig.
 *
 * @param ms A várakozás ideje ezredmásodpercben (0 vagy negatív érték esetén
 *           azonnal visszatér).
 */
void sleep_ms(int ms);

/**
 * @brief Billentyű állapotának lekérése.
 *
 * Windows esetén a GetAsyncKeyState() függvényt hívja; a visszaadott érték
 * legfelső bitje jelzi, hogy a billentyű jelenleg le van-e nyomva (0x8000
 * maszkkal ellenőrizhető). POSIX rendszereken nincs implementálva, mindig
 * 0-t ad vissza.
 *
 * @param k A lekérendő billentyű kódja (VK_* konstans vagy ASCII karakterkód).
 * @return A billentyű állapota (platformfüggő).
 */
short platform_get_key_state(int k);

#endif // INC_3DGAME_PLATFORM_H