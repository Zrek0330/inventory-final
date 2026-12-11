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
    int price;                 //-1 -> 還沒定價 
    Batch *head, *tail;        //head 最舊，取貨從這裡取
    struct Product *next;      // 產品串列依 ID 排序 
} Product;

typedef struct CartItem {
    char pid[ID_LEN];
    int qty;
    struct CartItem *next;
} CartItem;

typedef struct Cart {
    char id[ID_LEN];
    CartItem *items;
    struct Cart *next;
} Cart;

typedef struct {
    int active;
    char a[ID_LEN];
    int n;
    char b[ID_LEN];
    int p;
} Promo;

typedef struct {
    Product *products;
    Cart *carts;
    Promo promo;
    long revenue, cogs, gift_cost;
    int next_batch;
} Store;




Product *get_or_create_product(Store *s, const char *id, const char *name);
void add_batch(Product *p, int id, int qty, int cost);
Product *find_product(Store *s, const char *id);
long product_stock(const Product *p);
long take_fifo(Product *p, int qty);
void free_cart(Cart *c);
void cmd_cart(Store *s, const char *cid);
void cmd_add(Store *s, const char *cid, const char *pid, int qty);
void cmd_checkout(Store *s, const char *cid);
void store_init(Store *s);
void store_free(Store *s);

void cmd_import(Store *s, const char *file);
void cmd_price(Store *s, const char *pid, int price);
void cmd_query(Store *s, const char *pid);
void cmd_report(Store *s);
void cmd_promo(Store *s, const char *a, int n, const char *b, int p);
void cmd_cart(Store *s, const char *cid);
void cmd_add(Store *s, const char *cid, const char *pid, int qty);
void cmd_checkout(Store *s, const char *cid);

long take_fifo(Product *p, int qty);
long product_stock(const Product *p);
void cmd_save(Store *s, const char *file);
void cmd_load(Store *s, const char *file);

/* 新的功能 */
void cmd_list(Store *s);/* 查看 */
void cmd_search(Store *s, const char *keyword);/* 找product */
void cmd_lowstock(Store *s, int limit);/* 顯示低庫存 */
void cmd_restock(Store *s, int safe_stock, int target_stock);/* 補貨建議 */
void cmd_remove(Store *s, const char *cid, const char *pid);/* 移掉cart的其中一個item */
void cmd_cancel(Store *s, const char *cid);/*丟棄整台購物車，不扣庫存*/


#endif