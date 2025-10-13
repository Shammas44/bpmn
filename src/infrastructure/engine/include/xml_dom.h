#ifndef _XML_DOM_H_INCLUDED
#define _XML_DOM_H_INCLUDED
#include "sxml.h"
#include <stdbool.h>
typedef unsigned UINT;

// Maximum hardcoded array sizes for simplicity and C constraint environments
#define MAX_ATTRIBUTES_PER_ELEMENT 16
#define MAX_CHILDREN_PER_ELEMENT 32

// Structure for an XML Attribute (Name=Value pair)
typedef struct {
  char *name;
  char *value;
} XmlAttribute;

// Structure for an XML Element (a Node in the DOM Tree)
typedef struct XmlElement {
  char *name;
  char *content; // Text content (character data)

  XmlAttribute attributes[MAX_ATTRIBUTES_PER_ELEMENT];
  UINT num_attributes;

  struct XmlElement *children[MAX_CHILDREN_PER_ELEMENT];
  UINT num_children;
} XmlElement;

// TODO: consider tranforming this into an opaque type
typedef struct Xdom Xdom;

/**
 * Push an XmlElement into the DOM internal stack
 */
void xdom_push(Xdom *self, XmlElement *elem);
/**
 * Pop an XmlElement from the DOM internal stack
 */
XmlElement *xdom_pop(Xdom *self);
/**
 * Peek an XmlElement from the DOM internal stack
 */
XmlElement *xdom_peek(Xdom *self);
/**
 * Parse an XML buffer into an XML DOM
 */
Xdom *xdom_parse(char *buff);
/**
 * Print recursively an XML DOM
 */
void xdom_print(Xdom *self, UINT indent, bool color);
/**
 * Free an XML DOM
 */
void xdom_free(Xdom *self);
/**
 * Get an XML DOM root element
 */
XmlElement *xdom_get_root(Xdom *self);
#endif
