

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "store.h"

int main(void)
{
    Store store;
    char line[512];
    char *av[6];

    store_init(&store);

    while (fgets(line, sizeof line, stdin) != NULL)
    {
        int n = 0;
        char *p = line;
size_t n0 = strlen(line);
while (n0 > 0 && (line[n0 - 1] == '\n' || line[n0 - 1] == '\r'))
    line[--n0] = '\0';

        while(*p != '\0')
        {
            while (*p == ' ') p++;
            if (*p == '\0') break;
            if (n < 6) av[n++] = p; 
            while (*p != '\0' && *p != ' ') p++;
            if (*p == '\0') break;
            *p++ = '\0';
        }
       
       if(n == 0) continue;

        if (strcmp(av[0], "IMPORT") == 0)
        {
            cmd_import(&store, av[1]);
        }
        else if (strcmp(av[0], "PRICE") == 0 && n >= 3)
        {
            cmd_price(&store, av[1], (int)strtol(av[2], NULL, 10));
        }
        else if (strcmp(av[0], "QUERY") == 0 && n >= 2)
        {
            cmd_query(&store, av[1]);
        }
        else if (strcmp(av[0], "REPORT") == 0 && n >= 1)
        {
            cmd_report(&store);
        }
        else if (strcmp(av[0], "PROMO") == 0 && n >= 5)
        {
            cmd_promo(&store, av[1], (int)strtol(av[2], NULL, 10), av[3], (int)strtol(av[4], NULL, 10));
        }
        else if (strcmp(av[0], "QUIT") == 0)
        {
            break;
        }
    }

    store_free(&store);

    printf("BYE\n");
    return 0;
}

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


void cmd_import(Store *s, const char *file)
{
    FILE *f;
    char line[512];
    int count = 0;

    f = fopen(file, "r");
    if (f == NULL)
    {
        puts("ERR FILE_OPEN");
        return;
    }

    while (fgets(line, sizeof line, f) != NULL)
    {
        char *p1, *p2, *p3;
        Product *p;
        size_t n = strlen(line);

        while (n > 0 && (line[n-1] == '\n' || line[n-1] == '\r'))
            line[--n] = '\0';
        if (n == 0) continue;

        p1 = strstr(line, "###");
        p2 = (p1 != NULL) ? strstr(p1 + 3, "@@@") : NULL;
        p3 = (p2 != NULL) ? strstr(p2 + 3, "&&&") : NULL;
        if (p3 == NULL) continue;

        *p1 = '\0';// 把input切三段(id,qty,batch)
        *p2 = '\0';
        *p3 = '\0';

        p = get_or_create_product(s, line, p1 + 3);
        add_batch(p, s->next_batch++,
                  (int)strtol(p2 + 3, NULL, 10),
                  (int)strtol(p3 + 3, NULL, 10));
        count++;
    }

    fclose(f);
    printf("OK IMPORT %d\n", count);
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