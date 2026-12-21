
#ifdef __cplusplus
extern "C"{
#endif

#include "llist.h"


#define LIST_NULL ((void *)0)


/*!
 * add_to_list
 *
 * Places new element at the start of the list.
 *
 * @param head - list head
 * @param node - new element to add
 *
 */
void add_to_list(struct llist **head, struct llist *node)
{
    if (node == LIST_NULL)
    {
        return; /* coco validated: line never reached, add_to_list() is called from rpmsg_lite_create_ept() only and the
                   node parameter not being null check is done before passing the parameter */
    }

    if (*head != LIST_NULL)
    {
        /* Place the new element at the start of list. */
        node->next    = *head;
        node->prev    = LIST_NULL;
        (*head)->prev = node;
        *head         = node;
    }
    else
    {
        /* List is empty - assign new element to list head. */
        *head         = node;
        (*head)->next = LIST_NULL;
        (*head)->prev = LIST_NULL;
    }
}

/*!
 * remove_from_list
 *
 * Removes the given element from the list.
 *
 * @param head    - list head
 * @param element - element to remove from list
 *
 */
void remove_from_list(struct llist **head, struct llist *node)
{
    if ((*head == LIST_NULL) || (node == LIST_NULL))
    {
        return; /* coco validated: line never reached, remove_from_list() is called from rpmsg_lite_destroy_ept() only,
                   the head and node parameters not being null check is done before passing these parameters */
    }

    if (node == *head)
    {
        /* First element has to be removed. */
        *head = (*head)->next;
    }
    else if (node->next == LIST_NULL)
    {
        /* Last element has to be removed. */
        node->prev->next = node->next;
    }
    else
    {
        /* Intermediate element has to be removed. */
        node->prev->next = node->next;
        node->next->prev = node->prev;
    }
}


#ifdef __cplusplus
}
#endif
