#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>
#include <stdlib.h>

int word_count_new(const char *s)
{
    const unsigned char *news = (const unsigned char *)s;
    bool is_inside = false;
    int count = 0;
    while (*news != '\0')
    {
        if (!isspace(*news) && !is_inside)
        {
            count += 1;
            is_inside = true;
        }
        else if (isspace(*news))
        {
            is_inside = false;
        }
        news++;
    }
    return count;
}
char *extract_word(const char *buffer, size_t *pos)
{
    size_t start;
    size_t len;
    char *word;
    while (isspace((unsigned char)buffer[*pos]))
    {
        (*pos)++;
    }
    if (!buffer[*pos])
    {
        return NULL;
    }
    start = *pos;

    while (buffer[*pos] && !isspace((unsigned char)buffer[*pos]))
    {
        (*pos)++;
    }

    len = *pos - start;
    word = malloc(len + 1);
    if (!word)
        return NULL;

    memcpy(word, buffer + start, len);
    word[len] = '\0';

    return word;
}

void clean(char **argv)
{
    size_t argc = 0;
    while (argv[argc])
    {
        free(argv[argc++]);
    }
    free(argv);
}

char **tokenizer(const char *buffer, size_t word_count)
{
    char **argv = malloc(sizeof(char *) * (word_count + 1));
    if (!argv)
        return NULL;
    size_t argc = 0;
    size_t pos = 0;

    for (size_t i = 0; i <= word_count; i++)
        argv[i] = NULL;

    while (argc < word_count)
    {
        argv[argc] = extract_word(buffer, &pos);
        if (!argv[argc])
        {
            clean(argv);
            return NULL;
        }
        argc++;
    }
    return argv;
}

bool read_input(char *buffer, size_t size)
{
    printf("\t\t\tmysh> ");
    fflush(stdout);
    if (fgets(buffer, size, stdin) == NULL)
    {
        return false;
    }
    const size_t index = strcspn(buffer, "\n");

    if (buffer[index] == '\n')
    {
        buffer[index] = '\0';
        return true;
    }
    printf("\n");
    int c = getchar();
    if (c != EOF && c != '\n')
    {
        fprintf(stderr, " input is too long\n");
        while ((c = getchar()) != '\n' && c != EOF)
        {
            /* Loop runs till fully discarded */
        }
        return false;
    }

    return true;
}

int main(void)
{
    char buffer[1024];

    while (true)
    {

        if (!read_input(buffer, sizeof(buffer)))
        {
            if (feof(stdin))
            {
                printf("\n");
                break;
            }
            continue;
        }

        const char *s = &buffer[0];
        const size_t wordcount = word_count_new(s);
        if (wordcount == 0)
        {
            continue;
        }

        char **argv = tokenizer(buffer, wordcount);

        if (!argv)
        {
            fprintf(stderr, "Error: Failed to tokenize input\n");
            continue;
        }

        int i = 0;

        while (argv[i] != NULL)
        {
            printf("\t\t\targv[%d]: %s\n", i, argv[i]);
            i++;
        }
        clean(argv);
    }
    return 0;
}