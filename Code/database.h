#ifndef DATABASE_H
#define DATABASE_H

#include <stdint.h>

#define MAX_USERS    10
#define UID_MAX_LEN  7
#define PIN_LENGTH   4

typedef struct {
    uint8_t used;
    uint8_t uid_len;
    uint8_t uid[UID_MAX_LEN];
    char    pin[PIN_LENGTH + 1];
    char    name[10];
} User;

void  db_init(void);
int   db_find_user(const uint8_t *uid, uint8_t uid_len);
User *db_get_user(int index);
int   db_add_user(const uint8_t *uid, uint8_t uid_len, const char *pin);
int   db_delete_user(const uint8_t *uid, uint8_t uid_len);
int   db_count_users(void);

#endif
