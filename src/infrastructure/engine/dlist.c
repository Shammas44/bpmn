#include "dlist.h"
#include <stdio.h>
#include <stdlib.h>
#define T Dlist

// Holds the user data and the linkage pointers.
typedef struct Dlist_node {
  struct Dlist_node *prev;
  struct Dlist_node *next;
  void *data;
} Dlist_node;

// Holds the head, tail, and size metadata, plus the cleanup function pointer.
typedef struct T {
  struct Dlist_node *head;
  struct Dlist_node *tail;
  size_t size;
  DlistFreeFunc free_func;
} T;

Dlist_node *dlist_node_new(void *data) {
  /*#region*/
  Dlist_node *node = (Dlist_node *)malloc(sizeof(Dlist_node));
  if (node == NULL) {
    perror("Failed to allocate new list node");
    exit(EXIT_FAILURE);
  }
  node->data = data;
  node->prev = NULL;
  node->next = NULL;
  return node;
  /*#endregion*/
}

void dlist_node_free(T *list, Dlist_node *node) {
  /*#region*/
  if (node == NULL)
    return;

  // Call the user-defined cleanup function on the data payload
  if (list->free_func != NULL && node->data != NULL) {
    list->free_func(node->data);
  }

  // Free the node structure itself
  free(node);
  /*#endregion*/
}
// Constructor Implementation
T *dlist_new(DlistFreeFunc free_func) {
  /*#region*/
  T *list = (T *)calloc(1, sizeof(T));
  if (list == NULL) {
    perror("Failed to allocate new list");
    exit(EXIT_FAILURE);
  }
  list->free_func = free_func;
  return list;
  /*#endregion*/
}

// Destructor Implementation
void dlist_free(T *self) {
  /*#region*/
  if (self == NULL)
    return;

  Dlist_node *current = self->head;
  Dlist_node *next;

  // Traverse and free all nodes and their contained data
  while (current != NULL) {
    next = current->next;
    dlist_node_free(self, current);
    current = next;
  }

  // Free the list structure itself
  free(self);
  /*#endregion*/
}

// Mutators Implementation
void dlist_push_front(T *self, void *data) {
  /*#region*/
  if (self == NULL)
    return;

  Dlist_node *new_node = dlist_node_new(data);

  if (self->head == NULL) {
    // List is empty
    self->head = new_node;
    self->tail = new_node;
  } else {
    // List has elements
    new_node->next = self->head;
    self->head->prev = new_node;
    self->head = new_node;
  }
  self->size++;
  /*#endregion*/
}

void dlist_push_back(T *self, void *data) {
  /*#region*/
  if (self == NULL)
    return;

  Dlist_node *new_node = dlist_node_new(data);

  if (self->tail == NULL) {
    // List is empty
    self->head = new_node;
    self->tail = new_node;
  } else {
    // List has elements
    new_node->prev = self->tail;
    self->tail->next = new_node;
    self->tail = new_node;
  }

  self->size++;
  /*#endregion*/
}

void *dlist_pop_front(T *self) {
  /*#region*/
  if (self == NULL || self->head == NULL) {
    return NULL;
  }

  Dlist_node *old_head = self->head;
  void *data = old_head->data;

  self->head = old_head->next;

  if (self->head != NULL) {
    self->head->prev = NULL;
  } else {
    // List is now empty
    self->tail = NULL;
  }

  // Free the node structure (but not the data, which is returned)
  free(old_head);
  self->size--;

  return data;
  /*#endregion*/
}

void dlist_remove_at(T *self, size_t index) {
  /*#region*/
  void *data = NULL;
  if (self == NULL || index >= self->size) {
    return;
  }

  // Optimization: If removing the head or tail, reuse pop functions
  if (index == 0) {
    data = dlist_pop_front(self);
    goto free_data;
  }
  if (index == self->size - 1) {
    data = dlist_pop_back(self);
    goto free_data;
  }

  // 1. Find the node using optimized traversal
  Dlist_node *current;
  if (index < self->size / 2) {
    current = self->head;
    for (size_t i = 0; i < index; i++)
      current = current->next;
  } else {
    current = self->tail;
    for (size_t i = self->size - 1; i > index; i--)
      current = current->prev;
  }

  data = current->data;

  // 2. Unlink the node (it's guaranteed to be a middle node here)
  current->prev->next = current->next;
  current->next->prev = current->prev;

  // 3. Cleanup
  free(current);
  self->size--;
free_data:
  self->free_func(data);
  return;
  /*#endregion*/
}

void *dlist_pop_back(T *self) {
  /*#region*/
  if (self == NULL || self->tail == NULL) {
    return NULL;
  }

  Dlist_node *old_tail = self->tail;
  void *data = old_tail->data;

  self->tail = old_tail->prev;

  if (self->tail != NULL) {
    self->tail->next = NULL;
  } else {
    // List is now empty
    self->head = NULL;
  }

  // Free the node structure (but not the data, which is returned)
  free(old_tail);
  self->size--;

  return data;
  /*#endregion*/
}

// Accessors Implementation
size_t dlist_get_size(const T *self) {
  /*#region*/
  if (self == NULL)
    return 0;
  return self->size;
  /*#endregion*/
}

void *dlist_get_data_at(const T *self, size_t index) {
  /*#region*/
  if (self == NULL || index >= self->size) {
    return NULL;
  }

  Dlist_node *current;

  // Optimization: Traverse from head or tail, whichever is closer
  if (index < self->size / 2) {
    current = self->head;
    for (size_t i = 0; i < index; i++) {
      current = current->next;
    }
  } else {
    current = self->tail;
    for (size_t i = self->size - 1; i > index; i--) {
      current = current->prev;
    }
  }

  return current->data;
  /*#endregion*/
}
