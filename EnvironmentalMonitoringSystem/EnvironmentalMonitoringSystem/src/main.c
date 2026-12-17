
#include "app.h"
#include "menu.h"

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#ifndef DATA_DIR
#define DATA_DIR "data"
#endif

int main(int argc, char *argv[])
{
   
    static AppData app;
    const char *dataDirectory = (argc > 1) ? argv[1] : DATA_DIR;

   
    srand((unsigned int)time(NULL));

    if (!initializeApp(&app, dataDirectory)) {
        printf("Програмата не може да бъде стартирана.\n");
        return EXIT_FAILURE;
    }

    runMenu(&app);
    return EXIT_SUCCESS;
}
