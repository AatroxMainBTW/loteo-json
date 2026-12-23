#include <stdio.h>
#include "loteo.h"
int main(int argc, char *argv[])
{
    if (argc == 1)
    {
        fprintf(stderr, "Usage: ljson <file.json>\n");
        return 1;
    }
    if (loteo_init() == -1)
    {
        return 1;
    }

    if (argc >= 2)
    {
        printf("First argument %s\n", argv[0]);
        printf("Second argument %s\n", argv[1]);
    }

    FILE *file = fopen(argv[1], "rb");

    if (file == NULL)
    {
        perror(argv[1]);
        return 1;
    }
    fseek(file, 0, SEEK_END);
    long file_size = ftell(file);
    printf("FileSize is %ld\n", file_size);
    rewind(file);

    char *buffer = loteo_alloc((file_size + 1));

    if (buffer == NULL)
    {
        fprintf(stderr, "Something went wrong when opening the file\n");
        return 1;
    }
    /*
        fread(where to put what i read, how much is 1 thing "1 char is 1 byte", how much things, where do we read the things);
    */
    size_t byte_read = fread(buffer, 1, file_size, file);

    if ((long)byte_read != file_size)
    {
        fprintf(stderr, "Something when wrong when opening the file\n");
        return 1;
    }
    buffer[byte_read] = '\0';
    printf("Buffer is %s\n", buffer);
    loteo_free(buffer);
    fclose(file);
    return 0;
}