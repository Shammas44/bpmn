#include "dom.h"
#include "process.h"
#include "sxml.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MIN(a, b) (((a) < (b)) ? (a) : (b))
#define COUNT(arr) (sizeof(arr) / sizeof((arr)[0]))
#define BUFFER_MAXLEN 10024

static XmlElement *dom_stack[DOM_STACK_CAPACITY];
static int stack_ptr = 0;
extern ProcessDefinition *g_process_definition;

void push_element(XmlElement *elem) {
  /*#region*/
  if (stack_ptr < DOM_STACK_CAPACITY) {
    dom_stack[stack_ptr++] = elem;
  } else {
    fprintf(stderr, "DOM Stack Overflow! XML is too deep.\n");
    exit(EXIT_FAILURE);
  }
  /*#endregion*/
}

XmlElement *pop_element() {
  /*#region*/
  if (stack_ptr > 0) {
    return dom_stack[--stack_ptr];
  }
  return NULL;
  /*#endregion*/
}

XmlElement *peek_element() {
  /*#region*/
  return (stack_ptr > 0) ? dom_stack[stack_ptr - 1] : NULL;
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
XmlElement *create_element(const char *buffer, const sxmltok_t *token) {
  /*#region*/
  XmlElement *elem = (XmlElement *)calloc(1, sizeof(XmlElement));
  if (!elem) {
    perror("calloc failed for element");
    exit(EXIT_FAILURE);
  }

  elem->name = token_to_string(buffer, token);
  elem->num_attributes = 0;
  elem->num_children = 0;

  return elem;
  /*#endregion*/
}

/**
 * Adds a child element to the parent element.
 */
void add_child(XmlElement *parent, XmlElement *child) {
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
void add_attribute(XmlElement *elem, const char *buffer,
                   const sxmltok_t *name_tok, const sxmltok_t *value_tok) {
  /*#region*/
  if (elem->num_attributes < MAX_ATTRIBUTES_PER_ELEMENT) {
    elem->attributes[elem->num_attributes].name =
        token_to_string(buffer, name_tok);
    elem->attributes[elem->num_attributes].value =
        token_to_string(buffer, value_tok);
    elem->num_attributes++;
  } else {
    fprintf(stderr, "Attribute array overflow for element: %s\n", elem->name);
  }
  /*#endregion*/
}

/**
 * Frees all allocated memory for the DOM tree (recursive).
 */
void free_dom_tree(XmlElement *elem) {
  /*#region*/
  if (!elem)
    return;

  // Free attributes
  for (UINT i = 0; i < elem->num_attributes; i++) {
    free(elem->attributes[i].name);
    free(elem->attributes[i].value);
  }

  // Free children recursively
  for (UINT i = 0; i < elem->num_children; i++) {
    free_dom_tree(elem->children[i]);
  }

  // Free element name and content
  free(elem->name);
  free(elem->content);

  // Free the element itself
  free(elem);
  /*#endregion*/
}

/**
 * Processes tokens to build the DOM tree.
 */
static void build_dom_tree(const char *buffer, const sxmltok_t tokens[],
                           UINT num_tokens, XmlElement **root) {
  /*#region*/
  UINT i;
  for (i = 0; i < num_tokens; i++) {
    const sxmltok_t *token = tokens + i;
    XmlElement *current_parent = peek_element();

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
        *root = new_elem;
      }

      // 4. Push the new element onto the stack to become the current parent
      push_element(new_elem);
      break;
    }

    case SXML_ENDTAG: {
      // The current element is closed. Pop it from the stack.
      pop_element();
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

void print_dom_recursive(XmlElement *elem, UINT indent) {
  /*#region*/
  if (!elem)
    return;

  // Print indentation
  for (UINT i = 0; i < indent; i++)
    printf("  ");

  // Print element name and attributes
  printf("<%s", elem->name);
  for (UINT i = 0; i < elem->num_attributes; i++) {
    printf(" %s='%s'", elem->attributes[i].name, elem->attributes[i].value);
  }
  printf(">");

  // Check for text content
  if (elem->content && strlen(elem->content) > 0) {
    printf("%s", elem->content);
  }

  // Check for children
  if (elem->num_children > 0) {
    printf("\n"); // Newline before children start
    // Print children recursively
    for (UINT i = 0; i < elem->num_children; i++) {
      print_dom_recursive(elem->children[i], indent + 1);
    }
    // Print closing tag indentation
    for (UINT i = 0; i < indent; i++)
      printf("  ");
  }

  // Print closing tag (only if children were printed or no content was present)
  if (!elem->content || elem->num_children > 0) {
    printf("</%s>\n", elem->name);
  } else {
    printf("</%s>\n",
           elem->name); // Close on the same line if only text content
  }
  /*#endregion*/
}

XmlElement *xmlToDom(char *filePath) {
  /*#region*/
  /* Use the sample XML string as the input buffer */
  FILE *stream = fopen(filePath, "r");
  char buffer[BUFFER_MAXLEN];
  fread(&buffer, sizeof(char), BUFFER_MAXLEN, stream);
  fclose(stream);
  buffer[BUFFER_MAXLEN - 1] = '\0'; // Ensure termination
  UINT bufferlen = (UINT)strlen(buffer);

  fclose(stream);

  /* Output token table */
  sxmltok_t tokens[128];

  /* Parser object stores all data required for SXML to be reentrant */
  sxml_t parser;
  sxml_init(&parser);

  XmlElement *root_element = NULL;

  printf("--- Starting BPMN XML Parsing and DOM Construction ---\n");

  /* 1. DOM Parsing */
  for (;;) {
    sxmlerr_t err =
        sxml_parse(&parser, buffer, bufferlen, tokens, COUNT(tokens));

    if (err == SXML_SUCCESS) {
      if (parser.ntokens > 0) {
        build_dom_tree(buffer, tokens, parser.ntokens, &root_element);
      }
      break;
    }

    switch (err) {
    case SXML_ERROR_TOKENSFULL: {
      build_dom_tree(buffer, tokens, parser.ntokens, &root_element);
      parser.ntokens = 0;
      break;
    }

    case SXML_ERROR_BUFFERDRY: {
      fprintf(stderr,
              "Error: SXML_ERROR_BUFFERDRY. Buffer size %u might be too small "
              "for XML element/data near byte %d.\n",
              bufferlen, parser.bufferpos);
      if (parser.ntokens > 0) {
        build_dom_tree(buffer, tokens, parser.ntokens, &root_element);
      }
      goto parsing_error;
    }

    case SXML_ERROR_XMLINVALID: {
      fprintf(stderr,
              "Fatal Error: Invalid XML detected near byte %d. Aborting.\n",
              parser.bufferpos);
      if (parser.ntokens > 0) {
        build_dom_tree(buffer, tokens, parser.ntokens, &root_element);
      }
      goto parsing_error;
    }

    default:
      fprintf(stderr, "Fatal Error: Unknown sxml error code %d.\n", err);
      goto parsing_error;
    }
  }

  printf("--- DOM Construction Complete ---\n");
  return root_element;
parsing_error:
  fprintf(stderr,
          "\nParsing terminated due to error. Cleaning up partial DOM.\n");
  free_dom_tree(root_element);
  return NULL;
  /*#endregion*/
}
