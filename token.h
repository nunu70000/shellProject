#ifndef __TOKEN_H
    #define __TOKEN_H
    #include <stdlib.h>
    struct string_list {
        char **list;
        size_t length; //Number of elements present
        size_t size; //Number of elements that can be stored
    };

    void string_list_free(struct string_list *list);
    int string_list_add(struct string_list *list, char *string);
    struct string_list * tokenize(char *str);
    struct string_list * string_list_create(void);
#endif
