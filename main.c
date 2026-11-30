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
char *extract_word(const char *buffer, int *pos)
{
    int start;
    int len;
    char *word;
    while (isspace(buffer[*pos]) || buffer[*pos] == '\0')
    {
        (*pos)++;
    }

    start = *pos;

    while (buffer[*pos] && !isspace(buffer[*pos]))
    {
        (*pos)++;
    }

    len = *pos - start;
    word = malloc(len + 1);
    if (!word)
        return NULL;

    strncpy(word, buffer + start, len);
    word[len] = '\0';

    return word;
}

void clean(char **argv, int word_count)
{
    int argc = 0;
    while (argc < word_count)
    {
        free(argv[argc++]);
    }
    free(argv);
}

char **tokenizer(const char *buffer, int word_count)
{
    char **argv = malloc(sizeof(char *) * (word_count + 1));
    if (!argv)
        return NULL;
    int argc = 0;
    int pos = 0;
    while (argc < word_count)
    {
        argv[argc] = extract_word(buffer, &pos);
        if (!argv[argc])
        {
            clean(argv, argc);
            return NULL;
        }
        argc++;
    }
    argv[argc] = NULL;
    return argv;
}

bool read_input(char *buffer, size_t size)
{
    printf("mysh> ");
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
        const int wordcount = word_count_new(s);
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
            printf("argv[%d]: %s\n", i, argv[i]);
            i++;
        }
        clean(argv, wordcount);
    }
    return 0;
}