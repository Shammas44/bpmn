#ifndef _XMLDOM_H_INCLUDED
#define _XMLDOM_H_INCLUDED

typedef unsigned UINT;

// Maximum hardcoded array sizes for simplicity and C constraint environments
#define MAX_ATTRIBUTES_PER_ELEMENT 16
#define MAX_CHILDREN_PER_ELEMENT 32
#define DOM_STACK_CAPACITY 64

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

XmlElement *xmlToDom(char *filePath);
void print_dom_recursive(XmlElement *elem, UINT indent);
void free_dom_tree(XmlElement *elem);
#endif
