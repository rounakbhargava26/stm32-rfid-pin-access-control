#include "project.h"
#include "database.h"
#include <string.h>
#include <stdio.h>

#define USER_SECTOR  11
#define USER_ADDR    0x080E0000UL
#define DB_MAGIC     0x52464944UL

typedef struct {
    uint32_t magic;
    User     users[MAX_USERS];
} UserTable;

static UserTable table;

static void flash_wait(void)
{
    while (FLASH->SR & FLASH_SR_BSY);
}

static void flash_unlock(void)
{
    if (FLASH->CR & FLASH_CR_LOCK) {
        FLASH->KEYR = 0x45670123;
        FLASH->KEYR = 0xCDEF89AB;
    }
    FLASH->SR = 0xF3;
}

static void flash_lock(void)
{
    FLASH->CR |= FLASH_CR_LOCK;
}

static void flash_erase_sector(uint32_t sector)
{
    flash_wait();
    FLASH->CR &= ~(FLASH_CR_PSIZE | FLASH_CR_SNB);
    FLASH->CR |= FLASH_CR_PSIZE_1;
    FLASH->CR |= FLASH_CR_SER | (sector << 3);
    FLASH->CR |= FLASH_CR_STRT;
    flash_wait();
    FLASH->CR &= ~(FLASH_CR_SER | FLASH_CR_SNB);
}

static void flash_write_word(uint32_t addr, uint32_t data)
{
    flash_wait();
    FLASH->CR &= ~FLASH_CR_PSIZE;
    FLASH->CR |= FLASH_CR_PSIZE_1 | FLASH_CR_PG;
    *(volatile uint32_t *)addr = data;
    flash_wait();
    FLASH->CR &= ~FLASH_CR_PG;
}

static void flash_write_block(uint32_t addr, const void *data, uint32_t bytes)
{
    const uint32_t *words = (const uint32_t *)data;
    uint32_t i;

    for (i = 0; i < bytes / 4; i++) {
        flash_write_word(addr + 4 * i, words[i]);
    }
}

static int uid_equal(const uint8_t *a, uint8_t a_len, const uint8_t *b, uint8_t b_len)
{
    return (a_len == b_len) && (memcmp(a, b, a_len) == 0);
}

static void save_table(void)
{
    flash_unlock();
    flash_erase_sector(USER_SECTOR);
    flash_write_block(USER_ADDR, &table, sizeof(table));
    flash_lock();
}

void db_init(void)
{
    int i;
    int j;
    int users = 0;

    memcpy(&table, (const void *)USER_ADDR, sizeof(table));

    if (table.magic != DB_MAGIC) {
        printf("Database: no table in flash yet, creating an empty one (erase takes 1-2 s)...\n");
        memset(&table, 0, sizeof(table));
        table.magic = DB_MAGIC;
        save_table();
        printf("Database: empty table saved, %s\n",
               (*(volatile uint32_t *)USER_ADDR == DB_MAGIC) ? "read-back OK" : "READ-BACK FAILED (flash write problem)");
    }

    for (i = 0; i < MAX_USERS; i++) {
        if (table.users[i].used) {
            users++;
            printf("Database: slot %d = %s, UID ", i, table.users[i].name);
            for (j = 0; j < table.users[i].uid_len; j++) printf("%02X ", table.users[i].uid[j]);
            printf("\n");
        }
    }
    printf("Database: %d of %d users stored\n", users, MAX_USERS);
}

int db_find_user(const uint8_t *uid, uint8_t uid_len)
{
    int i;

    for (i = 0; i < MAX_USERS; i++) {
        if (table.users[i].used &&
            uid_equal(table.users[i].uid, table.users[i].uid_len, uid, uid_len)) {
            return i;
        }
    }
    return -1;
}

User *db_get_user(int index)
{
    return &table.users[index];
}

int db_add_user(const uint8_t *uid, uint8_t uid_len, const char *pin)
{
    int i;

    for (i = 0; i < MAX_USERS; i++) {
        if (!table.users[i].used) {
            table.users[i].used = 1;
            table.users[i].uid_len = uid_len;
            memcpy(table.users[i].uid, uid, uid_len);
            strcpy(table.users[i].pin, pin);
            sprintf(table.users[i].name, "USER%d", i + 1);
            save_table();
            printf("Database: user %s saved to flash\n", table.users[i].name);
            return i;
        }
    }
    return -1;
}

int db_delete_user(const uint8_t *uid, uint8_t uid_len)
{
    int i = db_find_user(uid, uid_len);

    if (i < 0) {
        return 0;
    }
    memset(&table.users[i], 0, sizeof(User));
    save_table();
    return 1;
}

int db_count_users(void)
{
    int i;
    int n = 0;

    for (i = 0; i < MAX_USERS; i++) {
        if (table.users[i].used) n++;
    }
    return n;
}
