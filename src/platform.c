//NEPTUN_COD:FF64XM NEV:Kaba Kevin Zsolt
/**
 * @file platform.c
 * @brief Operációsrendszer-függő műveletek megvalósítása.
 *
 * Ez a fájl implementálja a platform.h-ban deklarált függvényeket.
 * Két platformspecifikus ágat tartalmaz: Windows (Win32 API) és POSIX
 * (ioctl, gettimeofday, select).
 *
 * Windows oldalon:
 * - platform_get_console_size: GetConsoleScreenBufferInfo (hiba esetén 80x24)
 * - current_timestamp_ms: GetSystemTimeAsFileTime
 * - sleep_ms: Sleep
 * - platform_get_key_state: GetAsyncKeyState
 *
 * POSIX oldalon:
 * - platform_get_console_size: ioctl(TIOCGWINSZ) (hiba esetén 80x24)
 * - current_timestamp_ms: gettimeofday
 * - sleep_ms: select
 * - platform_get_key_state: Nincs implementálva (0-t ad vissza)
 *
 * @author Kaba Kevin Zsolt (Neptun: FF64XM)
 */

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <sys/ioctl.h>
#include <sys/time.h>
#include <unistd.h>
#endif

#include "debugmalloc.h"
#include "platform.h"

#ifdef _WIN32

/**
 * @brief A konzolablak aktuális méretének lekérdezése (Windows).
 *
 * @param cols Kimeneti mutató az oszlopok számához.
 * @param rows Kimeneti mutató a sorok számához.
 * @return 1 siker esetén, 0 hiba esetén (ilyenkor 80x24 alapértéket állít be).
 */
int platform_get_console_size(int *cols, int *rows) {
    if (!cols || !rows) return 0;

    CONSOLE_SCREEN_BUFFER_INFO csbi;
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    if (h == INVALID_HANDLE_VALUE || h == NULL || !GetConsoleScreenBufferInfo(h, &csbi)) {
        *cols = 80;
        *rows = 24;
        return 0;
    }

    *cols = csbi.srWindow.Right - csbi.srWindow.Left + 1;
    *rows = csbi.srWindow.Bottom - csbi.srWindow.Top + 1;
    return 1;
}

/**
 * @brief Aktuális időbélyeg lekérdezése ezredmásodpercben (Windows).
 *
 * @return Unix epoch óta eltelt idő ezredmásodpercben.
 */
uint64_t current_timestamp_ms(void) {
    FILETIME ft;
    GetSystemTimeAsFileTime(&ft);

    uint64_t tmpres = ((uint64_t)ft.dwHighDateTime << 32) | (uint64_t)ft.dwLowDateTime;
    tmpres /= 10ULL;
    if (tmpres >= 11644473600000000ULL) {
        tmpres -= 11644473600000000ULL;
    } else {
        tmpres = 0;
    }
    return tmpres / 1000ULL;
}

/**
 * @brief Végrehajtás szüneteltetése adott ezredmásodpercig (Windows).
 *
 * @param ms A várakozás hossza ezredmásodpercben.
 */
void sleep_ms(int ms) {
    if (ms <= 0) return;
    Sleep((DWORD)ms);
}

/**
 * @brief Billentyű állapotának lekérdezése (Windows).
 *
 * @param k Virtuális billentyűkód.
 * @return A GetAsyncKeyState visszatérési értéke.
 */
short platform_get_key_state(int k) {
    return GetAsyncKeyState(k);
}

#else // POSIX

/**
 * @brief A konzolablak aktuális méretének lekérdezése (POSIX).
 *
 * @param cols Kimeneti mutató az oszlopok számához.
 * @param rows Kimeneti mutató a sorok számához.
 * @return 1: siker esetén, 0: hiba esetén (ilyenkor 80x24 alapértéket állít be).
 */
int platform_get_console_size(int *cols, int *rows) {
    if (!cols || !rows) return 0;

    struct winsize w;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == -1 || w.ws_col == 0 || w.ws_row == 0) {
        *cols = 80;
        *rows = 24;
        return 0;
    }

    *cols = w.ws_col;
    *rows = w.ws_row;
    return 1;
}

/**
 * @brief Aktuális időbélyeg lekérdezése ezredmásodpercben (POSIX).
 *
 * @return Unix epoch óta eltelt idő ezredmásodpercben.
 */
uint64_t current_timestamp_ms(void) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (uint64_t)tv.tv_sec * 1000ULL + (uint64_t)(tv.tv_usec / 1000);
}

/**
 * @brief Végrehajtás szüneteltetése adott ezredmásodpercig (POSIX).
 *
 * @param ms A várakozás hossza ezredmásodpercben.
 */
void sleep_ms(int ms) {
    if (ms <= 0) return;

    struct timeval tv;
    tv.tv_sec = ms / 1000;
    tv.tv_usec = (ms % 1000) * 1000;
    select(0, NULL, NULL, NULL, &tv);
}

/**
 * @brief Billentyű állapotának lekérdezése (POSIX stub).
 *
 * @param k Virtuális billentyűkód (nem használt).
 * @return Mindig 0.
 */
short platform_get_key_state(int k) {
    (void)k;
    return 0;
}

#endif