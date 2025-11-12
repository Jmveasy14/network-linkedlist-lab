#ifndef LIST_H
#define LIST_H

#include <stdlib.h>
#include <stdio.h>

// Define the Node structure
typedef struct node {
    int value;
    struct node *next;
} node_t;

// Define the List structure
typedef struct list {
    node_t *head;
    node_t *tail; // Keeping track of tail makes add_back O(1)
    unsigned int length;
} list_t;


// Function Prototypes
list_t *list_alloc();
void list_free(list_t *l);

void list_add_to_front(list_t *l, int value);
void list_add_to_back(list_t *l, int value);
void list_add_at_index(list_t *l, int value, int index);

int list_remove_from_back(list_t *l);
int list_remove_from_front(list_t *l);
int list_remove_at_index(list_t *l, int index);

unsigned int list_length(list_t *l);
int list_get_elem_at(list_t *l, int index);
char *listToString(list_t *l);

#endif