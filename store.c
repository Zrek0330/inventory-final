

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "store.h"




void store_init(Store *s)
{
    memset(s, 0, sizeof *s);
    s->next_batch = 1;
}


Product *find_product(Store *s, const char *id)
{
    Product *p;
    for (p = s->products; p != NULL; p = p->next)
    {
        int c = strcmp(p->id, id);
        if (c == 0) return p;
        if (c > 0) break;  
    }
    return NULL;
}

Product *get_or_create_product(Store *s, const char *id, const char *name)
{
    Product *p = find_product(s, id);
    Product **pp;

    if (p != NULL){ return p;}else{

    p = malloc(sizeof *p);
    if (p == NULL) exit(1);

    snprintf(p->id, sizeof p->id, "%s", id);
    snprintf(p->name, sizeof p->name, "%s", name);
    p->price = -1;
    p->head = p->tail = NULL;

    pp = &s->products;
    while (*pp != NULL && strcmp((*pp)->id, id) < 0)
        pp = &(*pp)->next;
    p->next = *pp;
    *pp = p;

    return p;
}
}



void add_batch(Product *p, int id, int qty, int cost)
{
    Batch *b;

b = (Batch *)malloc(sizeof *b);
    if (b == NULL) exit(1);
    b->id = id;
    b->qty = qty;
    b->cost = cost;
    b->next = NULL;


if(p->tail ==NULL){
p->head = b;}
else{
p->tail->next = b;}
                  
p->tail = b;

}




void cmd_price(Store *s, const char *pid, int price)
{
    Product *p;

    p = find_product(s, pid);
if(p == NULL){
    puts("ERR NO_PRODUCT");
    return;
}
p->price = price;
  
printf("OK PRICE %s %d\n", pid, price);

}
long product_stock(const Product *p)
{
    long total = 0;
   Batch *b;

   for(b = p->head; b !=NULL; b = b->next){
    total+= b->qty;
   }
    return total;
}



void cmd_query(Store *s, const char *pid)
{
    Product *p;
    const Batch *b;

p = find_product(s, pid);
if(p == NULL){
    puts("ERR NO_PRODUCT");
    return;
}
printf("QUERY %s %s ", p->id, p->name);
if(p->price < 0){
    printf("price=none ");
}else{
    printf("price=%d ", p->price);
}

printf("stock=%ld\n", product_stock(p));

  for(b = p->head; b != NULL; b = b->next){
printf("  #%d qty=%d cost=%d\n", b->id, b->qty, b->cost);

}
}


void cmd_report(Store *s)
{
    const Product *p;
    puts("REPORT");
    for (p = s->products; p != NULL; p = p->next)
    {
        long stock = product_stock(p), value = 0;
        Batch *b;
        if (stock <= 0) continue;
        for (b = p->head; b != NULL; b = b->next)
            value += (long)b->qty * b->cost;
        printf("  %s stock=%ld value=%ld\n", p->id, stock, value);
    }
    printf("REVENUE %ld\n", s->revenue);
    printf("COGS %ld\n", s->cogs);
    printf("GIFTCOST %ld\n", s->gift_cost);
    printf("PROFIT %ld\n", s->revenue - s->cogs - s->gift_cost);
}
void cmd_promo(Store *s, const char *a, int n, const char *b, int p)
{
    s->promo.active = 1;
    snprintf(s->promo.a, sizeof s->promo.a, "%s", a);
    s->promo.n = n;
    snprintf(s->promo.b, sizeof s->promo.b, "%s", b);
    s->promo.p = p;
    puts("OK PROMO");
}

void store_free(Store *s)
{
    Product *p;

   p = s->products;

    while (p != NULL)
    {
        Product *next_p;

        next_p = p->next;
        while (p->head != NULL)
        {
            Batch *b = p->head;
            p->head = b->next;
            free(b);
        }

        

        free(p);

      p = next_p;
    }

    s->products = NULL;

    while (s->carts != NULL)
{
    Cart *next = s->carts->next;
    free_cart(s->carts);
    s->carts = next;
}
}



long take_fifo(Product *p, int qty)
{
    long cost = 0;

    while (qty > 0 && p->head != NULL)
    {
        Batch *b = p->head;
        int t = b->qty < qty ? b->qty : qty;

        cost += (long)t * b->cost;
        b->qty -= t;
        qty -= t;

        if (b->qty == 0)
        {
            p->head = b->next;
            if (p->head == NULL)
                p->tail = NULL;
            free(b);
        }
    }
    return cost;
}


/* ---------- 新功能---------- */
//印出來的格式
static void print_product_line(const Product *p)
{
    printf("  %s %s ", p->id, p->name);
    if (p->price < 0)
        printf("price=none ");
    else
        printf("price=%d ", p->price);
    printf("stock=%ld\n", product_stock(p));
}

void cmd_list(Store *s)
{
    const Product *p;

    puts("LIST");
    for (p = s->products; p != NULL; p = p->next)
        print_product_line(p);
}

void cmd_search(Store *s, const char *keyword)
{
    const Product *p;
    int found = 0;

    printf("SEARCH %s\n", keyword);
    for (p = s->products; p != NULL; p = p->next)
    {
        if (strstr(p->name, keyword) != NULL)
        {
            print_product_line(p);
            found++;
        }
    }
    if (found == 0)
        puts("  none");
}

void cmd_lowstock(Store *s, int limit)
{
    const Product *p;
    int found = 0;

    printf("LOWSTOCK %d\n", limit);
    for (p = s->products; p != NULL; p = p->next)
    {
        if (product_stock(p) < limit)
        {
            print_product_line(p);
            found++;
        }
    }
    if (found == 0)
        puts("  none");
}

void cmd_restock(Store *s, int safe_stock, int target_stock)
{
    const Product *p;
    int found = 0;
    puts("RESTOCK");

    for (p = s->products; p != NULL; p = p->next)
    {
        long stock = product_stock(p);

        if (stock < safe_stock)
        {
            printf("  %s %s\n", p->id, p->name);
            printf("  Current Stock: %ld\n", stock);
            printf("  Suggested Restock: %ld\n",
                   target_stock - stock);
            found++;
        }
    }

    if (found == 0)
        puts("  No restock needed");
}
