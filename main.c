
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

       if (strcmp(av[0], "IMPORT") == 0 && n >= 2)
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
        }else if (strcmp(av[0], "CART") == 0 && n >= 2)
        {
            cmd_cart(&store, av[1]);
        }
        else if (strcmp(av[0], "ADD") == 0 && n >= 4)
        {
            cmd_add(&store, av[1], av[2], (int)strtol(av[3], NULL, 10));
        }
        else if (strcmp(av[0], "LIST") == 0)
        {
            cmd_list(&store);
        }
        else if (strcmp(av[0], "SEARCH") == 0 && n >= 2)
        {
            cmd_search(&store, av[1]);
        }
        else if (strcmp(av[0], "LOWSTOCK") == 0 && n >= 2)
        {
            cmd_lowstock(&store, (int)strtol(av[1], NULL, 10));
        }
        else if (strcmp(av[0], "REMOVE") == 0 && n >= 3)
        {
            cmd_remove(&store, av[1], av[2]);
        }
        else if (strcmp(av[0], "CANCEL") == 0 && n >= 2)
        {
            cmd_cancel(&store, av[1]);
        }
        else if (strcmp(av[0], "QUIT") == 0)
        {
            break;
        }
        else if (strcmp(av[0], "CHECKOUT") == 0 && n >= 2)
        {
            cmd_checkout(&store, av[1]);
        }
    else if (strcmp(av[0], "SAVE") == 0 && n >= 2)
    {
        cmd_save(&store, av[1]);
    }
    else if (strcmp(av[0], "LOAD") == 0 && n >= 2)
    {
       cmd_load(&store, av[1]);
    }else if (strcmp(av[0], "RESTOCK") == 0 && n >= 3)
{
    int safe_stock = (int)strtol(av[1], NULL, 10);
    int target_stock = (int)strtol(av[2], NULL, 10);

    if (safe_stock >= 0 && target_stock >= safe_stock)
    {
        cmd_restock(&store, safe_stock, target_stock);
    }
    else
    {
        puts("ERR ARGUMENT");
    }

}

        
    }
    store_free(&store);

    printf("BYE\n");
    return 0;
}

