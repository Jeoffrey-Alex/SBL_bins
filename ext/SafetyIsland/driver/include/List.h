/**
*   @file    List.h
*   @version 1.0.0
*
*   @brief   AUTOSAR Base - BIP Memory and DMA mapping.
*   @details Memory mapping of the IP modules and DMA channels present on the M57H
*            hardware platform.
*
*   @addtogroup BASE_COMPONENT
*   @{
*/
/*==================================================================================================
*   Project              : AUTOSAR 4.4 MCAL
*   Platform             : M57H
*   Peripheral           : List
*   Dependencies         : none
*
*   Autosar Version      : 4.4.0
*   Autosar Revision     : ASR_REL_4_4_REV_0001
*   Autosar Conf.Variant :
*   SW Version           : 1.0.0
*   Build Version        : M57H_MCAL_1_0_0_RTM_ASR_REL_4_4_REV_0001_20240423
*
*   (c) Copyright (c) 2019-2024 Axera Semiconductor, Inc.
*       Copyright 2019-2024 AXERA.
*   All Rights Reserved.
==================================================================================================*/
/*==================================================================================================
==================================================================================================*/
/**
* @file        List.h
*
*/

/**
* @page misra_violations MISRA-C:2004 violations
*
* @section List_h_REF_1
* Violates MISRA 2004 Required Rule 19.15, Repeated include file
* This comes from the order of includes in the .c file and from include dependencies. As a safe
* approach, any file must include all its dependencies. Header files are already protected against
* double inclusions.
*
* @section [global]
* Violates MISRA 2004 Required Rule 5.1, Identifiers (internal and external) shall not rely on the
* significance of more than 31 characters.The used compilers use more than 31 chars for
* identifiers.
*
* @section [global]
* Violates MISRA 2004 Required Rule 20.2, The names of standard library macros, objects and functions
* shall not be reused. The driver needs to use defines starting with letter E.
*/

#ifndef LIST_H
#define LIST_H

#ifdef __cplusplus
extern "C"{
#endif

/*==================================================================================================
*                                         INCLUDE FILES
* 1) system and project includes
* 2) needed interfaces from external units
* 3) internal and external interfaces from this unit
==================================================================================================*/
/**
* @file        List.h
* @brief Include platform types
* @violates @ref List_h_REF_1 MISRA 2004 Required Rule 19.15, Repeated include file
*/
#include <stdint.h>
#include <stddef.h>
#include <cmn.h>


/*==================================================================================================
*                               SOURCE FILE VERSION INFORMATION
==================================================================================================*/

/*==================================================================================================
*                                      FILE VERSION CHECKS
==================================================================================================*/

/*==================================================================================================
*                                          CONSTANTS
==================================================================================================*/


/*==================================================================================================
*                                       DEFINES AND MACROS
==================================================================================================*/

/**
 * @brief Macro to iterate safely through the list entries.
 * @param head Pointer to the list head.
 * @param pos Variable to use as a loop cursor.
 * @param n Temporary variable to hold the next node.
 * @param type The type of the entry structure.
 * @param member The name of the ListHead member in the entry structure.
 */
#define LIST_FOR_EACH_ENTRY_SAFE(pos, n, head, type, member)               \
    for (pos = (type *)(((char *)((head)->next)) - offsetof(type, member)),  \
         n = (type *)(((char *)((pos)->member.next)) - offsetof(type, member)); \
         &((pos)->member) != (head);                                         \
         pos = n, n = (type *)(((char *)((n)->member.next)) - offsetof(type, member)))


/**
 * @brief Macro to get the first entry in the list.
 * @param head Pointer to the list head.
 * @param type The type of the entry structure.
 * @param member The name of the ListHead member in the entry structure.
 */
#define LIST_FIRST_ENTRY(head, type, member) \
    ((type *)((char *)((head)->next) - offsetof(type, member)))

/**
 * @brief Macro to get the first entry in the list or NULL if the list is empty.
 * @param head Pointer to the list head.
 * @param type The type of the entry structure.
 * @param member The name of the ListHead member in the entry structure.
 */
#define LIST_FIRST_ENTRY_OR_NULL(head, type, member) \
    (!List_Empty(head) ? LIST_FIRST_ENTRY(head, type, member) : NULL_PTR)

/*==================================================================================================
*                                             ENUMS
==================================================================================================*/

/*==================================================================================================
*                                 STRUCTURES AND OTHER TYPEDEFS
==================================================================================================*/

typedef struct ListHead ListHead;
/**
 * @brief Node structure for the doubly linked list.
 */
struct ListHead {
    ListHead *next;
    ListHead *prev;
};

/*==================================================================================================
*                                 GLOBAL VARIABLE DECLARATIONS
==================================================================================================*/


/*==================================================================================================
*                                     FUNCTION PROTOTYPES
==================================================================================================*/

/**
 * @brief Initializes a list head.
 * @param list Pointer to the list head structure.
 */
static inline void List_Init(ListHead *list)
{
    list->next = list;
    list->prev = list;
}

/**
 * @brief Adds a new node after the specified head.
 * @param new Pointer to the new node to add.
 * @param head Pointer to the head after which the new node will be added.
 */
static inline void List_Add(ListHead *new, ListHead *head)
{
    new->next = head->next;
    new->prev = head;
    head->next->prev = new;
    head->next = new;
}

/**
 * @brief Deletes a node from the list.
 * @param node Pointer to the node to delete.
 */
static inline void List_Del(ListHead *node)
{
    node->prev->next = node->next;
    node->next->prev = node->prev;
    node->next = node;
    node->prev = node;
}

/**
 * @brief Checks if the list is empty.
 * @param list Pointer to the list head.
 * @return true if the list is empty, false otherwise.
 */
static inline boolean List_Empty(const ListHead *list)
{
    return list->next == list;
}

#ifdef __cplusplus
}
#endif

#endif /* #ifndef LIST_H */

/** @} */

