#ifndef _XML_ELEMENT_H_INCLUDED
#define _XML_ELEMENT_H_INCLUDED
#include "common.h"
#include <stdbool.h>

#define T Xelem

typedef struct T T;

#define XATTR_NAME_LENGTH 64
#define XATTR_VALUE_LENGTH 64
#define XELEM_NAME_LENGTH 64
#define XELEM_MAX_ATTRIBUTES_PER_ELEMENT 16
#define XELEM_MAX_CHILDREN_PER_ELEMENT 32

// Structure for an XML Attribute (Name=Value pair)
typedef struct {
  char name[XATTR_NAME_LENGTH];
  char value[XATTR_VALUE_LENGTH];
} Xattr;

T *xelem_new(const char *name);

const char *xelem_get_name(T *self);

T *xelem_get_children(T *self, UINT index);

UINT xelem_get_num_attributes(T *self);

UINT xelem_get_num_children(T *self);

const char *xelem_get_content(T *self);

void xelem_add_child(T *self, T *child);

const Xattr *xelem_get_attribute(const T *self, const char *name);

void xelem_add_attribute(T *self, const char *name, const char *value);

void xelem_free(T *self);

#undef T
#endif
