#include <stdio.h>
#include "loteo.h"
int main(void)
{
    if (loteo_init() == -1)
    {
        return 1;
    }
    printf("ljson v0.0.1");
    return 0;
}