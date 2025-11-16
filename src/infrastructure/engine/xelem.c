#include "xelem.h"
#include "common.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define T Xelem
// Structure for an XML Element (a Node in the DOM Tree)
typedef struct T {
  char name[XELEM_NAME_LENGTH];
  char *content; // Text content (character data)

  Xattr attributes[XELEM_MAX_ATTRIBUTES_PER_ELEMENT];
  UINT num_attributes;

  struct T *children[XELEM_MAX_CHILDREN_PER_ELEMENT];
  UINT num_children;
} T;

T *xelem_new(const char *name) {
  /*#region*/
  T *self = (T *)calloc(1, sizeof(T));
  if (!self) {
    perror("calloc failed for element");
    exit(EXIT_FAILURE);
  }
  common_string_setter(self, self->name, name, XELEM_NAME_LENGTH);
  self->num_attributes = 0;
  self->num_children = 0;
  return self;
  /*#endregion*/
}

void xelem_add_child(T *self, T *child) {
  /*#region*/
  if (self->num_children < XELEM_MAX_CHILDREN_PER_ELEMENT) {
    self->children[self->num_children++] = child;
  } else {
    fprintf(stderr, "Child array overflow for element: %s\n", self->name);
    // In a real engine, you would use realloc here.
  }
  /*#endregion*/
}

const char *xelem_get_name(T *self) {
  /*#region*/
  if (!self)
    return NULL;
  return self->name;
  /*#endregion*/
}

UINT xelem_get_num_attributes(T *self) {
  /*#region*/
  if (!self)
    return 0;
  return self->num_attributes;
  /*#endregion*/
}

UINT xelem_get_num_children(T *self) {
  /*#region*/
  if (!self)
    return 0;
  return self->num_children;
  /*#endregion*/
}

const char *xelem_get_content(T *self) {
  /*#region*/
  if (!self)
    return NULL;
  return self->content;
  /*#endregion*/
}

T *xelem_get_children(T *self, UINT index) {
  /*#region*/
  if (!self)
    return NULL;
  if (index < 0 || index >= self->num_children)
    return NULL;
  return self->children[index];
  /*#endregion*/
}

void xelem_add_attribute(T *self, const char *name, const char *value) {
  /*#region*/
  if (self->num_attributes < XELEM_MAX_ATTRIBUTES_PER_ELEMENT) {
    common_string_setter(self, self->attributes[self->num_attributes].name,
                         name, XATTR_NAME_LENGTH);
    common_string_setter(self, self->attributes[self->num_attributes].value,
                         value, XATTR_VALUE_LENGTH);
    self->num_attributes++;
  } else {
    fprintf(stderr, "Attribute array overflow for element: %s\n", self->name);
  }
  /*#endregion*/
}

const Xattr *xelem_get_attribute(const T *self, const char *name) {
  /*#region*/
  if (self == NULL || name == NULL) {
    return NULL;
  }

  for (size_t i = 0; i < self->num_attributes; i++) {
    if (strcmp(self->attributes[i].name, name) == 0) {
      return &(self->attributes[i]);
    }
  }
  return NULL;
  /*#endregion*/
}

void xelem_free(T *self) {
  /*#region*/
  if (!self)
    return;
  for (UINT i = 0; i < self->num_children; i++) {
    xelem_free(self->children[i]);
  }
  free(self->content);
  free(self);
  /*#endregion*/
}
