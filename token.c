#include "token.h"
#include <string.h>
int is_whitespace(char x) {
    //Consider removing \n
    return (x == ' ' || x == '\t' || x == '\r' || x == '\n' || x == '\v' || x == '\f') ?  1 : 0;
}

struct string_list * string_list_create(void) {
    struct string_list * list = malloc(sizeof(struct string_list));
    if (list == NULL) return NULL;
    list->length = 0;
    list->size = 4;
    if ((list->list = malloc(4 * sizeof(char *))) == NULL) {
        free(list);
        return NULL;
    }
    return list;
}

void string_list_free(struct string_list *list) {
    if (list == NULL) return;
    for (size_t i = 0; i < list->length; i++) free(list->list[i]);
    free(list->list);
    free(list);
}

int string_list_add(struct string_list *list, char *token) {
    //Returns 0 on success. -1 on fail
    if (list->length >= list->size) {
        char **new_list = realloc(list->list, 2*list->size*sizeof(char *));
        if (new_list == NULL) return -1;
        list->list = new_list;
        list->size *= 2;
    }
    list->list[list->length++] = token;
    return 0;
}

struct string_list *tokenize(char *str) {
    //Returns an ordered list of all tokens in str.
    //On error, NULL.

    struct string_list *list = string_list_create();
    if (list == NULL) return NULL;

    size_t len = strcspn(str, "\n");
    size_t curr_pos = 0, number_valid_chars = 0;


    while (curr_pos < len) {
        /* Redirection tokens */
        if (str[curr_pos] == '<' || str[curr_pos] == '>' || str[curr_pos] == '|') { //We can assume that these tokens are separated from others by whitespace.
            char *symbol_token = malloc(2*sizeof(char));
            if (symbol_token == NULL) {
                string_list_free(list);
                return NULL;
            }
            symbol_token[0] = str[curr_pos++];
            symbol_token[1] = '\0';
            string_list_add(list, symbol_token);
            continue;
        }

        /* Other tokens */
        if (!is_whitespace(str[curr_pos])) {
            number_valid_chars = strcspn(str+curr_pos, " \n\t\r\v\f");
            char *new_token = malloc((number_valid_chars+1)*sizeof(char));
            if (new_token == NULL) {
                string_list_free(list);
                return NULL;
            }
            memcpy(new_token, str+curr_pos, number_valid_chars);
            new_token[number_valid_chars] = '\0';
            string_list_add(list, new_token);
            curr_pos += (number_valid_chars + 1);
        }
        else curr_pos++;
    }

    return list;
}
