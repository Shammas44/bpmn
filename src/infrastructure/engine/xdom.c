#include "xdom.h"
#include "sxml.h"
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define T Xdom
#define COUNT(arr) (sizeof(arr) / sizeof((arr)[0]))
#define BUFFER_MAXLEN 10024
#define DOM_STACK_CAPACITY 64

#define BLACK "\x1b[30m"
#define RED "\x1b[31m"
#define GREEN "\x1b[32m"
#define YELLOW "\x1b[33m"
#define BLUE "\x1b[34m"
#define MAGENTA "\x1b[35m"
#define CYAN "\x1b[36m"
#define WHITE "\x1b[37m"
#define RESET "\x1b[0m"

typedef struct T {
  XmlElement *root;
  XmlElement *dom_stack[DOM_STACK_CAPACITY];
  int stack_ptr;
} T;

static void stack_push(T *self, XmlElement *elem);
static XmlElement *stack_pop(T *self);
static XmlElement *stack_peek(T *self);
static XmlElement *create_element(const char *buffer, const sxmltok_t *token);
static void free_element(XmlElement *elem);
static void add_child(XmlElement *parent, XmlElement *child);
static void print_element(XmlElement *elem, UINT indent, bool color);
static void add_attribute(XmlElement *elem, const char *buffer,
                          const sxmltok_t *name_tok,
                          const sxmltok_t *value_tok);

static void stack_push(T *self, XmlElement *elem) {
  /*#region*/
  if (self->stack_ptr < DOM_STACK_CAPACITY) {
    self->dom_stack[self->stack_ptr++] = elem;
  } else {
    fprintf(stderr, "DOM Stack Overflow! XML is too deep.\n");
    exit(EXIT_FAILURE);
  }
  /*#endregion*/
}

static XmlElement *stack_pop(T *self) {
  /*#region*/
  if (self->stack_ptr > 0) {
    return self->dom_stack[--self->stack_ptr];
  }
  return NULL;
  /*#endregion*/
}

static XmlElement *stack_peek(T *self) {
  /*#region*/
  return (self->stack_ptr > 0) ? self->dom_stack[self->stack_ptr - 1] : NULL;
  /*#endregion*/
}

/**
 * Creates a heap-allocated, null-terminated string from a token span.
 */
static char *token_to_string(const char *buffer, const sxmltok_t *token) {
  /*#region*/
  int len = token->endpos - token->startpos;
  char *str = malloc(len + 1);
  if (!str) {
    perror("malloc failed for string");
    exit(EXIT_FAILURE);
  }
  memcpy(str, buffer + token->startpos, len);
  str[len] = '\0';
  return str;
  /*#endregion*/
}

/**
 * Allocates and initializes a new XmlElement node.
 */
static XmlElement *create_element(const char *buffer, const sxmltok_t *token) {
  /*#region*/
  XmlElement *elem = (XmlElement *)calloc(1, sizeof(XmlElement));
  if (!elem) {
    perror("calloc failed for element");
    exit(EXIT_FAILURE);
  }

  common_string_setter(elem, elem->name, token_to_string(buffer, token),
                       XDOM_NAME_LENGTH);
  elem->num_attributes = 0;
  elem->num_children = 0;

  return elem;
  /*#endregion*/
}

/**
 * Adds a child element to the parent element.
 */
static void add_child(XmlElement *parent, XmlElement *child) {
  /*#region*/
  if (parent->num_children < MAX_CHILDREN_PER_ELEMENT) {
    parent->children[parent->num_children++] = child;
  } else {
    fprintf(stderr, "Child array overflow for element: %s\n", parent->name);
    // In a real engine, you would use realloc here.
  }
  /*#endregion*/
}

/**
 * Adds attribute name/value pair to the current element.
 */
static void add_attribute(XmlElement *elem, const char *buffer,
                          const sxmltok_t *name_tok,
                          const sxmltok_t *value_tok) {
  /*#region*/
  if (elem->num_attributes < MAX_ATTRIBUTES_PER_ELEMENT) {

    common_string_setter(elem, elem->attributes[elem->num_attributes].name,
                         token_to_string(buffer, name_tok),
                         XDOM_ATTRIBUTE_NAME_LENGTH);
    common_string_setter(elem, elem->attributes[elem->num_attributes].value,
                         token_to_string(buffer, value_tok),
                         XDOM_ATTRIBUTE_VALUE_LENGTH);
    elem->num_attributes++;
  } else {
    fprintf(stderr, "Attribute array overflow for element: %s\n", elem->name);
  }
  /*#endregion*/
}

/**
 * Processes tokens to build the DOM tree.
 */
static void build_dom_tree(const char *buffer, const sxmltok_t tokens[],
                           UINT num_tokens, T *dom) {
  /*#region*/
  UINT i;
  for (i = 0; i < num_tokens; i++) {
    const sxmltok_t *token = tokens + i;
    XmlElement *current_parent = stack_peek(dom);

    switch (token->type) {
    case SXML_STARTTAG: {
      // 1. Create the new element
      XmlElement *new_elem = create_element(buffer, token);

      // 2. Process attributes (Name, Value)
      UINT j;
      for (j = 0; j < token->size; j += 2) {
        const sxmltok_t *name_tok = &token[j + 1];
        const sxmltok_t *value_tok = &token[j + 2];
        add_attribute(new_elem, buffer, name_tok, value_tok);
      }
      i += token->size; // Skip attribute tokens in the main loop

      // 3. Establish hierarchy
      if (current_parent) {
        add_child(current_parent, new_elem);
      } else {
        // This is the true root of the document
        dom->root = new_elem;
      }

      // 4. Push the new element onto the stack to become the current parent
      stack_push(dom, new_elem);
      break;
    }

    case SXML_ENDTAG: {
      // The current element is closed. Pop it from the stack.
      stack_pop(dom);
      // The new element on top of the stack becomes the active parent.
      break;
    }

    case SXML_CHARACTER: {
      // Add character data to the current element's content
      if (current_parent) {
        char *char_data = token_to_string(buffer, token);

        // Simple append logic for content (assuming simple text nodes)
        if (current_parent->content) {
          size_t old_len = strlen(current_parent->content);
          size_t new_len = strlen(char_data);
          current_parent->content =
              (char *)realloc(current_parent->content, old_len + new_len + 1);
          if (!current_parent->content) {
            perror("realloc failed");
            exit(EXIT_FAILURE);
          }
          strcat(current_parent->content, char_data);
          free(char_data);
        } else {
          current_parent->content = char_data;
        }
      }
      break;
    }

    // Other token types (comments, CDATA, DOCTYPE) are ignored for this simple
    // DOM.
    default:
      i += token->size; // Skip any extra tokens the parser might have
      break;
    }
  }
  /*#endregion*/
}

/**
 * Frees all allocated memory for the DOM tree (recursive).
 */
static void free_element(XmlElement *elem) {
  /*#region*/
  if (!elem)
    return;

  // Free children recursively
  for (UINT i = 0; i < elem->num_children; i++) {
    free_element(elem->children[i]);
  }
  // Free element name and content
  free(elem->content);

  // Free the element itself
  free(elem);
  /*#endregion*/
}

static void print_element(XmlElement *elem, UINT indent, bool color) {
  /*#region*/
  if (!elem)
    return;

  // Print indentation
  for (UINT i = 0; i < indent; i++)
    printf("  ");

  // Print element name and attributes
  color ? printf("%s<%s%s", RED, elem->name, RESET) : printf("<%s", elem->name);
  for (UINT i = 0; i < elem->num_attributes; i++) {
    color ? printf(" %s%s%s='%s%s%s'", BLUE, elem->attributes[i].name, RED,
                   GREEN, elem->attributes[i].value, RED)
          : printf(" %s='%s'", elem->attributes[i].name,
                   elem->attributes[i].value);
  }
  color ? printf("%s>%s", RED, RESET) : printf(">");

  // Check for text content
  if (elem->content && strlen(elem->content) > 0) {
    printf("%s", elem->content);
  }

  // Check for children
  if (elem->num_children > 0) {
    printf("\n"); // Newline before children start
    // Print children recursively
    for (UINT i = 0; i < elem->num_children; i++) {
      print_element(elem->children[i], indent + 1, color);
    }
    // Print closing tag indentation
    for (UINT i = 0; i < indent; i++)
      printf("  ");
  }

  // Print closing tag (only if children were printed or no content was present)
  if (!elem->content || elem->num_children > 0) {
    color ? printf("%s</%s>%s\n", RED, elem->name, RESET)
          : printf("</%s>\n", elem->name);
  } else {

    color ? printf("%s</%s>%s\n", RED, elem->name, RESET)
          : printf("</%s>\n", elem->name);
  }
  /*#endregion*/
}

void xdom_free(T *self) {
  /*#region*/
  if (!self)
    return free_element(self->root);
  free(self);
  /*#endregion*/
}

void xdom_print(T *self, UINT indent, bool color) {
  /*#region*/
  if (!self || !self->root) {
    printf("DOM is empty or invalid.\n");
    return;
  }
  print_element(self->root, indent, color);
  /*#endregion*/
}

T *xdom_new(char *definition) {
  /*#region*/
  UINT bufferlen = (UINT)strlen(definition);
  /* Output token table */
  sxmltok_t tokens[128];

  /* Parser object stores all data required for SXML to be reentrant */
  sxml_t parser;
  sxml_init(&parser);

  T *dom = (T *)calloc(1, sizeof(T));
  if (!dom) {
    perror("calloc failed for dom");
    exit(EXIT_FAILURE);
  }
  // dom->stack_ptr = 0;

  /* 1. DOM Parsing */
  for (;;) {
    sxmlerr_t err =
        sxml_parse(&parser, definition, bufferlen, tokens, COUNT(tokens));

    if (err == SXML_SUCCESS) {
      if (parser.ntokens > 0) {
        build_dom_tree(definition, tokens, parser.ntokens, dom);
      }
      break;
    }

    switch (err) {
    case SXML_ERROR_TOKENSFULL: {
      build_dom_tree(definition, tokens, parser.ntokens, dom);
      parser.ntokens = 0;
      break;
    }

    case SXML_ERROR_BUFFERDRY: {
      fprintf(stderr,
              "Error: SXML_ERROR_BUFFERDRY. Buffer size %u might be too small "
              "for XML element/data near byte %d.\n",
              bufferlen, parser.bufferpos);
      if (parser.ntokens > 0) {
        build_dom_tree(definition, tokens, parser.ntokens, dom);
      }
      goto parsing_error;
    }

    case SXML_ERROR_XMLINVALID: {
      fprintf(stderr,
              "Fatal Error: Invalid XML detected near byte %d. Aborting.\n",
              parser.bufferpos);
      if (parser.ntokens > 0) {
        build_dom_tree(definition, tokens, parser.ntokens, dom);
      }
      goto parsing_error;
    }

    default:
      fprintf(stderr, "Fatal Error: Unknown sxml error code %d.\n", err);
      goto parsing_error;
    }
  }

  return dom;
parsing_error:
  fprintf(stderr,
          "\nParsing terminated due to error. Cleaning up partial DOM.\n");
  xdom_free(dom);
  return NULL;
  /*#endregion*/
}

XmlElement *xdom_get_root(T *self) {
  /*#region*/
  return self->root;
  /*#endregion*/
}
