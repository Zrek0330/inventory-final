#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "store.h"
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
while((p = s->products) != NULL)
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
while((p = s->products) != NULL)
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
while((p = s->products) != NULL)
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
