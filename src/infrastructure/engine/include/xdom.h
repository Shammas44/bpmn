#ifndef _XML_DOM_H_INCLUDED
#define _XML_DOM_H_INCLUDED
#include <stdbool.h>
#include "common.h"

#define T Xdom

// Maximum hardcoded array sizes for simplicity and C constraint environments
#define MAX_ATTRIBUTES_PER_ELEMENT 16
#define MAX_CHILDREN_PER_ELEMENT 32
#define XDOM_ATTRIBUTE_NAME_LENGTH 32
#define XDOM_ATTRIBUTE_VALUE_LENGTH 32
#define XDOM_NAME_LENGTH 32

// Structure for an XML Attribute (Name=Value pair)
typedef struct {
  char name[XDOM_ATTRIBUTE_NAME_LENGTH];
  char value[XDOM_ATTRIBUTE_VALUE_LENGTH];
} XmlAttribute;

// Structure for an XML Element (a Node in the DOM Tree)
typedef struct XmlElement {
  char name[XDOM_NAME_LENGTH];
  char *content; // Text content (character data)

  XmlAttribute attributes[MAX_ATTRIBUTES_PER_ELEMENT];
  UINT num_attributes;

  struct XmlElement *children[MAX_CHILDREN_PER_ELEMENT];
  UINT num_children;
} XmlElement;

typedef struct T T;

/**
 * Parse an XML buffer into an XML DOM
 */
T *xdom_new(char *definition);
/**
 * Print recursively an XML DOM
 */
void xdom_print(T *self, UINT indent, bool color);
/**
 * Free an XML DOM
 */
void xdom_free(T *self);
/**
 * Get an XML DOM root element
 */
XmlElement *xdom_get_root(T *self);

#undef T
#endif
