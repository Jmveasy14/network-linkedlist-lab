#include "list.h"
#include <string.h> // For string functions like sprintf, strlen

// --- Helper Functions ---

// Allocates a new node with the given value
node_t *node_alloc(int value) {
    node_t *node = (node_t *)malloc(sizeof(node_t));
    if (node == NULL) {
        perror("Failed to allocate node");
        exit(EXIT_FAILURE);
    }
    node->value = value;
    node->next = NULL;
    return node;
}

// Deallocates a single node
void node_free(node_t *node) {
    free(node);
}

// --- List Management ---

list_t *list_alloc() {
    list_t *l = (list_t *)malloc(sizeof(list_t));
    if (l == NULL) {
        perror("Failed to allocate list");
        exit(EXIT_FAILURE);
    }
    l->head = NULL;
    l->tail = NULL;
    l->length = 0;
    return l;
}

void list_free(list_t *l) {
    if (l == NULL) return;

    node_t *current = l->head;
    node_t *next_node;

    while (current != NULL) {
        next_node = current->next;
        node_free(current);
        current = next_node;
    }
    free(l);
}

unsigned int list_length(list_t *l) {
    if (l == NULL) return 0;
    return l->length;
}

// --- Add Operations ---

void list_add_to_front(list_t *l, int value) {
    if (l == NULL) return;
    
    node_t *new_node = node_alloc(value);

    new_node->next = l->head;
    l->head = new_node;
    
    if (l->tail == NULL) { // Handle empty list case
        l->tail = new_node;
    }
    l->length++;
}

void list_add_to_back(list_t *l, int value) {
    if (l == NULL) return;

    node_t *new_node = node_alloc(value);
    
    if (l->tail == NULL) { // List is empty
        l->head = new_node;
        l->tail = new_node;
    } else {
        l->tail->next = new_node;
        l->tail = new_node;
    }
    l->length++;
}

void list_add_at_index(list_t *l, int value, int index) {
    if (l == NULL) return;
    if (index > l->length || index < 0) {
        return; // Invalid index
    }

    if (index == 0) {
        list_add_to_front(l, value);
    } else if (index == l->length) {
        list_add_to_back(l, value);
    } else {
        node_t *current = l->head;
        for (int i = 0; i < index - 1; i++) {
            current = current->next;
        }
        node_t *new_node = node_alloc(value);
        new_node->next = current->next;
        current->next = new_node;
        l->length++;
    }
}

// --- Remove Operations ---

int list_remove_from_front(list_t *l) {
    if (l == NULL || l->head == NULL) {
        return -1; // List is empty
    }
    
    node_t *temp = l->head;
    int value = temp->value;
    l->head = l->head->next;
    
    if (l->head == NULL) { // Last element removed
        l->tail = NULL;
    }
    
    node_free(temp);
    l->length--;
    return value;
}

int list_remove_from_back(list_t *l) {
    if (l == NULL || l->head == NULL) {
        return -1; // List is empty
    }
    
    int value = l->tail->value;

    if (l->head == l->tail) { // Only one element
        node_free(l->head);
        l->head = NULL;
        l->tail = NULL;
    } else {
        node_t *current = l->head;
        while (current->next != l->tail) {
            current = current->next;
        }
        node_free(l->tail);
        l->tail = current;
        l->tail->next = NULL;
    }
    
    l->length--;
    return value;
}

int list_remove_at_index(list_t *l, int index) {
    if (l == NULL || l->head == NULL || index >= l->length || index < 0) {
        return -1; // List is empty or invalid index
    }

    if (index == 0) {
        return list_remove_from_front(l);
    } else if (index == l->length - 1) {
        return list_remove_from_back(l);
    } else {
        node_t *current = l->head;
        for (int i = 0; i < index - 1; i++) {
            current = current->next;
        }
        node_t *temp = current->next;
        int value = temp->value;
        current->next = temp->next;
        
        node_free(temp);
        l->length--;
        return value;
    }
}

// --- Get/Print Operations ---

int list_get_elem_at(list_t *l, int index) {
    if (l == NULL || index >= l->length || index < 0) {
        return -1; // List is empty or invalid index
    }

    node_t *current = l->head;
    for (int i = 0; i < index; i++) {
        current = current->next;
    }
    return current->value;
}

char *listToString(list_t *l) {
    if (l == NULL || l->head == NULL) {
        char *s = (char *)malloc(10);
        if (s) strcpy(s, "NULL");
        return s;
    }
    
    // Allocate space for the string (estimated: 10 chars per node + "->")
    // Note: Max list length is not known, 1024 bytes (from server buffer) is a safe limit for now.
    // A production version would dynamically grow this buffer.
    size_t size = l->length * 12 + 10;
    char *s = (char *)malloc(size);
    if (s == NULL) return NULL;
    s[0] = '\0'; // Start with an empty string

    node_t *current = l->head;
    char temp_buffer[20];
    
    while (current != NULL) {
        // Concatenate the value
        sprintf(temp_buffer, "%d", current->value);
        strcat(s, temp_buffer);
        
        // Concatenate the arrow
        if (current->next != NULL) {
            strcat(s, "->");
        } else {
            strcat(s, "->NULL");
        }
        
        current = current->next;
    }
    
    return s;
}