
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "store.h"

static Cart *find_cart(Store *s, const char *cid)
{
    Cart *c;
    for (c = s->carts; c != NULL; c = c->next)
    {
        if (strcmp(c->id, cid) == 0) return c;
    }
    return NULL;
}

void cmd_cart(Store *s, const char *cid)
{
    Cart *c = malloc(sizeof *c);
    if (c == NULL) exit(1);

    snprintf(c->id, sizeof c->id, "%s", cid);
    c->items = NULL;
    c->next = s->carts;
    s->carts = c;

    printf("OK CART %s\n", cid);
}

void cmd_add(Store *s, const char *cid, const char *pid, int qty){
    Cart *c  = find_cart(s, cid);

    if(c == NULL){
    printf("ERR NO_CART\n");
    return;
    }
    Product *p = find_product(s, pid);
    if(p == NULL){
        printf("ERR NO_PRODUCT\n");
        return;
    }
    /*if(qty <= 0){
        printf("ERR INVALID_QTY\n");
        return;
    }*/
    if(c->items == NULL){
        CartItem *item = malloc(sizeof *item);
        if(item == NULL) exit(1);

        item->qty = qty;
        item->pid[0] = '\0';
        snprintf(item->pid, sizeof item->pid, "%s", pid);
        item->next = NULL;
        c->items = item;
        printf("OK ADD %s %s %d\n", cid, pid, item->qty);
}else{
        CartItem *item = c->items;
        while(item != NULL){
            if(strcmp(item->pid, pid) == 0){
                item->qty += qty;
                printf("OK ADD %s %s %d\n", cid, pid, item->qty);
                return;
            }
            item = item->next;
        }

    CartItem **pp = &c->items;
    CartItem *new_item;

    while (*pp != NULL && strcmp((*pp)->pid, pid) < 0)
    pp = &(*pp)->next;

    new_item = malloc(sizeof *new_item);
    if (new_item == NULL) exit(1);

    snprintf(new_item->pid, sizeof new_item->pid, "%s", pid);
    new_item->qty = qty;
    new_item->next = *pp;
    *pp = new_item;
printf("OK ADD %s %s %d\n", cid, pid, new_item->qty);

    }
}


void free_cart(Cart *c)
{
    while (c->items != NULL)
    {
        CartItem *next = c->items->next;
        free(c->items);
        c->items = next;
    }
    free(c);
}


static int cart_qty(const Cart *c, const char *pid)
{
    const CartItem *it;

    for (it = c->items; it != NULL; it = it->next)
    {
        if (strcmp(it->pid, pid) == 0)
            return it->qty;
    }
    return 0;
}
void cmd_checkout(Store *s, const char *cid)
{
    Cart *c, **pp;
    CartItem *it;
    long total = 0, cost = 0;

    pp = &s->carts;
    while (*pp != NULL && strcmp((*pp)->id, cid) != 0)
        pp = &(*pp)->next;
    if (*pp == NULL)
    {
        puts("ERR NO_CART");
        return;
    }
    c = *pp;
    *pp = c->next;

    for (it = c->items; it != NULL; it = it->next)
    {
        Product *p = find_product(s, it->pid);
        if (p->price < 0)
        {
            puts("ERR NO_PRICE");
            free_cart(c);
            return;
        }
        if (product_stock(p) < it->qty)
        {
            printf("ERR INSUFFICIENT %s\n", it->pid);
            free_cart(c);

            return;
        }
    }

    int promo_on;


    promo_on = s->promo.active && cart_qty(c, s->promo.a) >= s->promo.n;

    printf("RECEIPT %s\n", cid);
    for (it = c->items; it != NULL; it = it->next)
    {
        Product *p = find_product(s, it->pid);
int pct = 100;
if (promo_on && strcmp(it->pid, s->promo.b) == 0)
    pct = s->promo.p;
            long sub = ((long)p->price * it->qty* pct + 50) / 100;

        if (pct == 100)
        {
            printf("  %s x%d @%d = %ld\n", it->pid, it->qty, p->price, sub);
        }
        else
        {
            printf("  %s x%d @%d *%d%% = %ld\n", it->pid, it->qty, p->price, pct, sub);
        }
        total += sub;
        cost += take_fifo(p, it->qty);
    }

    printf("TOTAL %ld\n", total);
    printf("COST %ld\n", cost);

    /* 贈品 */
    long gift_cost = 0;
    int gifts = (int)(total / 1000);
    int given = 0, i;

    for (i = 0; i < gifts; i++)
    {
        Product *q, *best = NULL;
        int best_v = 0, unit;

        for (q = s->products; q != NULL; q = q->next)
        {
            int v;
            if (q->price < 0 || q->head == NULL)
                continue;
            v = q->price - q->head->cost;
            if (best == NULL || v < best_v)
            {
                best = q;
                best_v = v;
            }
        }
        if (best == NULL)
            break;

        unit = best->head->cost;
        take_fifo(best, 1);
        printf("GIFT %s @%d\n", best->id, unit);
        gift_cost += unit;

        given++;
    }

    if (given == 0)
        puts("GIFT none");
    if (given < gifts)
        printf("GIFT_SHORT %d\n", gifts - given);

    printf("PROFIT %ld\n", total - cost - gift_cost);

    s->gift_cost += gift_cost;
    s->revenue += total;
    s->cogs += cost;
    free_cart(c);
}


/* ---------- 新功能 ---------- */

void cmd_remove(Store *s, const char *cid, const char *pid)
{
    Cart *c = find_cart(s, cid);
    CartItem **pp;

    if (c == NULL)
    {
        puts("ERR NO_CART");
        return;
    }

    pp = &c->items;
    while (*pp != NULL && strcmp((*pp)->pid, pid) != 0)
        pp = &(*pp)->next;

    if (*pp == NULL)
    {
        puts("ERR NO_PRODUCT");
        return;
    }

    {
        CartItem *gone = *pp;
        *pp = gone->next;
        free(gone);
    }
    printf("OK REMOVE %s %s\n", cid, pid);
if (c->items == NULL)
    {
        Cart **cp = &s->carts;
        while (*cp != NULL && *cp != c)
            cp = &(*cp)->next;
        if (*cp == c)
        {
            *cp = c->next;
            free_cart(c);
        }
    }
}

void cmd_cancel(Store *s, const char *cid)
{
    Cart **pp = &s->carts;

    while (*pp != NULL && strcmp((*pp)->id, cid) != 0)
        pp = &(*pp)->next;

    if (*pp == NULL)
    {
        puts("ERR NO_CART");
        return;
    }

    {
        Cart *gone = *pp;
        *pp = gone->next;
        free_cart(gone);
    }
    printf("OK CANCEL %s\n", cid);
}
 