#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include "loteo.h"
#define BLUE "\x1b[34m"
#define GREEN "\x1b[32m"
#define YELLOW "\x1b[33m"
#define PURPLE "\x1b[35m"
#define GREY "\x1b[90m"
#define RESET "\x1b[0m"

typedef enum
{
    JSON_NULL,   // 0
    JSON_BOOL,   // 1
    JSON_NUMBER, // 2
    JSON_STRING, // 3
    JSON_ARRAY,  // 4
    JSON_OBJECT  // 5
} json_type;

// one entry of an object: "name": value
typedef struct
{
    char *key;
    struct json_t *value;
} json_member;

typedef struct json_t
{
    json_type type;
    union
    {
        char *string;
        double number;
        bool boolean;
        struct
        {
            struct json_t **items;
            size_t count;
        } array;
        struct
        {
            json_member *members;
            size_t count;
        } object;
    } content;

} json_t;

typedef struct
{
    const char *text;
    size_t pos;
} parser_t;

char *read_file(const char *path);

void skip_spaces(parser_t *parser);
json_t *parse_null(parser_t *parser);
json_t *parse_bool(parser_t *parser);
json_t *parse_number(parser_t *parser);
json_t *parse_string(parser_t *parser);
json_t *parse_array(parser_t *parser);
bool array_add(json_t *array, json_t *item);
json_t *parse_object(parser_t *parser);
bool object_add(json_t *object, char *key, json_t *value);
json_t *parse_value(parser_t *parser);
json_t *new_value(json_type type);
void print_value(const json_t *value, int depth);
void free_value(json_t *value);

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
    char *result = read_file(argv[1]);
    if (result == NULL)
    {
        return 1;
    }
    parser_t parser;
    parser.text = result;
    parser.pos = 0;
    json_t *entity = parse_value(&parser);
    if (entity == NULL)
    {
        fprintf(stderr, "%s: invalid JSON\n", argv[1]);
        loteo_free(result);
        return 1;
    }
    print_value(entity, 0);
    printf("\n");
    loteo_free(result);
    free_value(entity);
    return 0;
}

char *read_file(const char *path)
{
    FILE *file = fopen(path, "rb");

    if (file == NULL)
    {
        perror(path);
        return NULL;
    }
    fseek(file, 0, SEEK_END);
    long file_size = ftell(file);
    if (file_size == -1)
    {
        fprintf(stderr, "%s: can't get the file size\n", path);
        fclose(file);
        return NULL;
    }
    // printf("FileSize is %ld\n", file_size);
    rewind(file);

    char *buffer = loteo_alloc((file_size + 1));

    if (buffer == NULL)
    {
        fprintf(stderr, "%s: not enough memory (%ld bytes)\n", path, file_size);
        fclose(file);
        return NULL;
    }
    /*
        fread(where to put what i read, how much is 1 thing "1 char is 1 byte", how much things, where do we read the things);
    */
    size_t byte_read = fread(buffer, 1, file_size, file);

    if ((long)byte_read != file_size)
    {
        fprintf(stderr, "%s: read only %zu of %ld bytes\n", path, byte_read, file_size);
        fclose(file);
        loteo_free(buffer);
        return NULL;
    }
    buffer[byte_read] = '\0';
    // printf("Buffer is %s\n", buffer);
    fclose(file);
    return buffer;
}

void skip_spaces(parser_t *parser)
{
    while (parser->pos < strlen(parser->text))
    {
        if (parser->text[parser->pos] == '\n' || parser->text[parser->pos] == '\r' || parser->text[parser->pos] == '\t' || parser->text[parser->pos] == ' ')
        {
            parser->pos++;
        }
        else
        {
            break;
        }
    }
}

json_t *parse_null(parser_t *parser)
{

    if (parser->text[parser->pos] == 'n')
    {
        if (parser->text[parser->pos + 1] == 'u')
        {
            if (parser->text[parser->pos + 2] == 'l')
            {
                if (parser->text[parser->pos + 3] == 'l')
                {
                    json_t *jsonTypeStruct = new_value(JSON_NULL);
                    parser->pos += 4;
                    return jsonTypeStruct;
                }
            }
        }
    }
    return NULL;
}

json_t *parse_bool(parser_t *parser)
{
    if (strncmp(parser->text + parser->pos, "true", 4) == 0)
    {
        json_t *jsonTypeStructTrue = new_value(JSON_BOOL);
        parser->pos += 4;
        jsonTypeStructTrue->content.boolean = true;
        return jsonTypeStructTrue;
    }
    else if (strncmp(parser->text + parser->pos, "false", 5) == 0)
    {
        json_t *jsonTypeStructFalse = new_value(JSON_BOOL);
        parser->pos += 5;
        jsonTypeStructFalse->content.boolean = false;
        return jsonTypeStructFalse;
    }
    return NULL;
}

json_t *parse_number(parser_t *parser)
{
    const char *begin = parser->text + parser->pos;
    char *end;
    double number = strtod(begin, &end);
    if (end == begin)
    {
        return NULL;
    }
    json_t *jsonTypeStructNumber = new_value(JSON_NUMBER);
    jsonTypeStructNumber->content.number = number;
    parser->pos += end - begin;
    return jsonTypeStructNumber;
}

json_t *parse_string(parser_t *parser)
{
    parser->pos++;
    size_t begin = parser->pos;
    while (parser->pos < strlen(parser->text))
    {
        if (parser->text[parser->pos] == '"')
        {
            break;
        }

        parser->pos++;
    }

    if (parser->text[parser->pos] != '"')
    {
        return NULL;
    }

    json_t *jsonTypeString = new_value(JSON_STRING);
    size_t length = parser->pos - begin;
    char *copy = loteo_alloc(length + 1);
    if (copy == NULL)
    {
        return NULL;
    }
    memcpy(copy, parser->text + begin, length);
    copy[length] = '\0';
    jsonTypeString->content.string = copy;
    parser->pos++;
    return jsonTypeString;
}

json_t *parse_array(parser_t *parser)
{
    parser->pos++;

    json_t *jsonTypeArray = new_value(JSON_ARRAY);
    if (jsonTypeArray == NULL)
    {
        return NULL;
    }
    jsonTypeArray->content.array.items = NULL;
    jsonTypeArray->content.array.count = 0;
    skip_spaces(parser);
    if (parser->text[parser->pos] == ']')
    {
        parser->pos++;
        return jsonTypeArray;
    }
    else
    {
        while (true)
        {
            json_t *item = parse_value(parser);
            if (item == NULL)
            {
                free_value(jsonTypeArray);
                return NULL;
            }

            if (!array_add(jsonTypeArray, item))
            {
                free_value(item);
                free_value(jsonTypeArray);
                return NULL;
            }

            skip_spaces(parser);

            if (parser->text[parser->pos] == ',')
            {
                parser->pos++; // more to come
            }
            else if (parser->text[parser->pos] == ']')
            {
                parser->pos++; // finished
                return jsonTypeArray;
            }
            else
            {
                free_value(jsonTypeArray);
                return NULL; // neither: broken JSON
            }
        }
    }
}

json_t *parse_object(parser_t *parser)
{
    parser->pos++; // skip the {

    json_t *object = new_value(JSON_OBJECT);
    if (object == NULL)
    {
        return NULL;
    }
    object->content.object.members = NULL;
    object->content.object.count = 0;

    skip_spaces(parser);
    if (parser->text[parser->pos] == '}')
    {
        parser->pos++;
        return object; // empty object
    }

    while (true)
    {
        // 1. the name: it has to be a string
        skip_spaces(parser);
        if (parser->text[parser->pos] != '"')
        {
            free_value(object);
            return NULL;
        }
        json_t *name = parse_string(parser);
        if (name == NULL)
        {
            free_value(object);
            return NULL;
        }
        // we only want the text: keep it, and give back the json_t around it
        char *key = name->content.string;
        loteo_free(name);

        // 2. the colon
        skip_spaces(parser);
        if (parser->text[parser->pos] != ':')
        {
            loteo_free(key);
            free_value(object);
            return NULL;
        }
        parser->pos++;

        // 3. the value: it can be anything, even another object
        json_t *value = parse_value(parser);
        if (value == NULL)
        {
            loteo_free(key);
            free_value(object);
            return NULL;
        }

        if (!object_add(object, key, value))
        {
            loteo_free(key);
            free_value(value);
            free_value(object);
            return NULL;
        }

        // 4. comma or closing brace, same as parse_array
        skip_spaces(parser);
        if (parser->text[parser->pos] == ',')
        {
            parser->pos++; // more to come
        }
        else if (parser->text[parser->pos] == '}')
        {
            parser->pos++; // finished
            return object;
        }
        else
        {
            free_value(object);
            return NULL;
        }
    }
}

json_t *new_value(json_type type)
{
    json_t *jsonType = loteo_alloc(sizeof(json_t));
    if (jsonType == NULL)
    {
        return NULL;
    }
    jsonType->type = type;
    return jsonType;
}
json_t *parse_value(parser_t *parser)
{
    skip_spaces(parser);

    char c = parser->text[parser->pos];

    switch (c)
    {
    case 'n':
        return parse_null(parser);
    case 't':
    case 'f':
        return parse_bool(parser);
    case '"':
        return parse_string(parser);
    case '[':
        return parse_array(parser);
    case '{':
        return parse_object(parser);
    default:
        if (c == '-' || (c >= '0' && c <= '9'))
        {
            return parse_number(parser);
        }
        return NULL;
    }
}

// starts a new line, two spaces to the right for each level
static void new_line(int depth)
{
    printf("\n");
    for (int i = 0; i < depth; i++)
    {
        printf("  ");
    }
}

void print_value(const json_t *value, int depth)
{
    switch (value->type)
    {
    case JSON_NULL:
        printf(GREY "null" RESET);
        break;
    case JSON_BOOL:
        printf(PURPLE "%s" RESET, value->content.boolean ? "true" : "false");
        break;
    case JSON_NUMBER:
        printf(YELLOW "%g" RESET, value->content.number);
        break;
    case JSON_STRING:
        printf(GREEN "\"%s\"" RESET, value->content.string);
        break;
    case JSON_ARRAY:
        printf("[");
        for (size_t i = 0; i < value->content.array.count; i++)
        {
            if (i > 0)
            {
                printf(",");
            }
            new_line(depth + 1);
            print_value(value->content.array.items[i], depth + 1);
        }
        if (value->content.array.count > 0)
        {
            new_line(depth);
        }
        printf("]");
        break;
    case JSON_OBJECT:
        printf("{");
        for (size_t i = 0; i < value->content.object.count; i++)
        {
            if (i > 0)
            {
                printf(",");
            }
            new_line(depth + 1);
            printf(BLUE "\"%s\"" RESET ": ", value->content.object.members[i].key);
            print_value(value->content.object.members[i].value, depth + 1);
        }
        if (value->content.object.count > 0)
        {
            new_line(depth);
        }
        printf("}");
        break;
    }
}

void free_value(json_t *value)
{
    if (value == NULL)
    {
        return;
    }
    if (value->type == JSON_STRING)
    {
        loteo_free(value->content.string);
    }
    if (value->type == JSON_ARRAY)
    {
        for (size_t i = 0; i < value->content.array.count; i++)
        {
            free_value(value->content.array.items[i]); // this one value
        }

        if (value->content.array.items != NULL)
        {
            loteo_free(value->content.array.items); // the array, once
        }
    }
    if (value->type == JSON_OBJECT)
    {
        for (size_t i = 0; i < value->content.object.count; i++)
        {
            loteo_free(value->content.object.members[i].key);
            free_value(value->content.object.members[i].value);
        }

        if (value->content.object.members != NULL)
        {
            loteo_free(value->content.object.members);
        }
    }
    loteo_free(value);
}

bool array_add(json_t *array, json_t *item)
{
    json_t **bigger = loteo_realloc(array->content.array.items, (array->content.array.count + 1) * sizeof(json_t *));
    if (bigger == NULL)
    {
        return false;
    }
    bigger[array->content.array.count] = item;
    array->content.array.items = bigger;
    array->content.array.count++;
    return true;
}

bool object_add(json_t *object, char *key, json_t *value)
{
    size_t count = object->content.object.count;
    json_member *bigger = loteo_realloc(object->content.object.members, (count + 1) * sizeof(json_member));
    if (bigger == NULL)
    {
        return false;
    }
    bigger[count].key = key;
    bigger[count].value = value;
    object->content.object.members = bigger;
    object->content.object.count++;
    return true;
}
