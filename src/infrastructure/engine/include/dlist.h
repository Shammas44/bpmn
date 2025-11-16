#ifndef _DLIST_H_INCLUDED
#define _DLIST_H_INCLUDED
#include <stddef.h>

#define T Dlist
// Function pointer type for cleaning up the generic data stored in the list.
typedef void (*DlistFreeFunc)(void *data);

// Opaque types (incomplete declarations)
typedef struct T T;

// Constructor/Destructor
T *dlist_new(DlistFreeFunc free_func);
void dlist_free(T *self);

// Mutators
void dlist_push_front(T *self, void *data);
void dlist_push_back(T *self, void *data);
void *dlist_pop_front(T *self);
void *dlist_pop_back(T *self);
void dlist_remove_at(T *self, size_t index);

// Accessors
size_t dlist_get_size(const T *self);
void *dlist_get_data_at(const T *self, size_t index);

#undef T
#endif
