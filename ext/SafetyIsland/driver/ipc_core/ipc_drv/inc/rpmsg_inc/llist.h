#ifndef LLIST_H_
#define LLIST_H_
#ifdef __cplusplus
extern "C"{
#endif

#include <stdint.h>

struct llist
{
    void *data;
    uint32_t attr;
    struct llist *next;
    struct llist *prev;
};


extern void add_to_list(struct llist **head, struct llist *node);
extern void remove_from_list(struct llist **head, struct llist *node);


#ifdef __cplusplus
}
#endif


#endif /* LLIST_H_ */
