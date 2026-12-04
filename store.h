#ifndef STORE_H
#define STORE_H

#define ID_LEN 16
#define NAME_LEN 32

typedef struct Batch {
    int id, qty, cost;
    struct Batch *next;
} Batch;

typedef struct Product {
    char id[ID_LEN];
    char name[NAME_LEN];
    int price;                 /* -1 = 還沒定價 */
    Batch *head, *tail;        /* head 最舊，取貨從這裡取 */
    struct Product *next;      /* 產品串列依 ID 排序 */
} Product;

typedef struct {
    Product *products;
    long revenue, cogs, gift_cost;
    int next_batch;            /* 從 1 開始 */
} Store;

void store_init(Store *s);
void store_free(Store *s);
void cmd_import(Store *s, const char *file);
void cmd_price(Store *s, const char *pid, int price);
void cmd_query(Store *s, const char *pid);
void cmd_report(Store *s);

#endif