#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "store.h"

static int read_line(FILE *f, char *buf, size_t size)
{
    size_t len;
    if (fgets(buf, (int)size, f) == NULL) return 0;
    len = strlen(buf);
    while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r'))
        buf[--len] = '\0';
    return 1;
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


void cmd_save(Store *s, const char *file)
{
    FILE *f;
    Product *p;
    const Batch *b;
    int products = 0, batches = 0;
    p = s->products;    
while( p != NULL)
    {
        products++;
        for (b = p->head; b != NULL; b = b->next)
        {
            if (b->qty > 0)
                batches++;
        }
        p = p->next;
    }
f = fopen(file, "w");
if(f == NULL){
    puts("ERR FILE_OPEN");
    return;
}
fprintf(f, "NEXT_BATCH %d\n", s->next_batch);
fprintf(f, "PRODUCTS %d\n", products);
p = s->products;
while(p != NULL)
    {
        if (p->price < 0)
            fprintf(f, "%s -1\n", p->id);
        else
            fprintf(f, "%s %d\n", p->id, p->price);
            fprintf(f, "%s\n", p->name);
        p = p->next;
    }

if (s->promo.active)
{
    fprintf(f, "PROMO 1\n");
    fprintf(f, "%s %d %s %d\n", s->promo.a, s->promo.n, s->promo.b, s->promo.p);
}else{
    fprintf(f, "PROMO 0\n");
}
fprintf(f, "TOTALS %ld %ld %ld\n", s->revenue, s->cogs, s->gift_cost);
fprintf(f, "BATCHES %d\n", batches);
p = s->products;
while(p != NULL)
    {
        for (b = p->head; b != NULL; b = b->next)
        {
            if (b->qty > 0)
                fprintf(f, "%s %d %d %d\n", p->id, b->id, b->qty, b->cost);
        }
        p = p->next;
    }
fclose(f);
puts("OK SAVE");
}


void cmd_load(Store *s, const char *file)
{
    FILE *f = fopen(file, "r");
    Store t;
    char line[512], id[ID_LEN], id2[ID_LEN];
    int count, i, price, n, bid, qty, cost;

    if (f == NULL) {
        puts("ERR FILE_OPEN");
        return;
    }
    store_init(&t);

    /*if (!read_line(f, line, sizeof line)) {
        puts("ERR FILE_READ");
        fclose(f);
        return;
    }*/
    read_line(f, line, sizeof line);
    sscanf(line, "NEXT_BATCH %d", &t.next_batch);

    /*if (!read_line(f, line, sizeof line)) {
        puts("ERR FILE_READ");
        fclose(f);
        return;
    }*/

        count = 0;
read_line(f, line, sizeof line);
sscanf(line, "PRODUCTS %d", &count);
for (i = 0; i < count; i++)
{
    Product *p;
    read_line(f, line, sizeof line);
    if (sscanf(line, "%15s %d", id, &price) != 2) break;
    if (!read_line(f, line, sizeof line)) line[0] = '\0';
    p = get_or_create_product(&t, id, line);
    p->price = price;
}
       /*if (!read_line(f, line, sizeof line)) {
            puts("ERR FILE_READ");
            fclose(f);
            return;
        }*/
   
    
count = 0;
  read_line(f, line, sizeof line);
    sscanf(line, "PROMO %d", &count);
    if (count > 0)
{
    read_line(f, line, sizeof line);
    if (sscanf(line, "%15s %d %15s %d", id, &n, id2, &price) == 4)
    {
        t.promo.active = 1;
        snprintf(t.promo.a, sizeof t.promo.a, "%s", id);
        t.promo.n = n;
        snprintf(t.promo.b, sizeof t.promo.b, "%s", id2);
        t.promo.p = price;
    }
}
    

 read_line(f, line, sizeof line);
 sscanf(line, "TOTALS %ld %ld %ld",&t.revenue,&t.cogs,&t.gift_cost );
 count = 0;
read_line(f, line, sizeof line);
sscanf(line, "BATCHES %d", &count);
for (i = 0; i < count; i++)
{
    Product *p;
    read_line(f, line, sizeof line);
    if (sscanf(line, "%15s %d %d %d", id, &bid, &qty, &cost) != 4) break;
    p = find_product(&t, id);
    if (p != NULL) add_batch(p, bid, qty, cost);
}

 fclose(f);
 store_free(s); 
 *s = t;
 puts("OK LOAD");
  
}
