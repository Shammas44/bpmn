#include "xml_dom.h"
#include <criterion/criterion.h>

#define T xml_dom
#define BUFFER_MAXLEN 10024

static void setup(void) {
  /*#region*/
  return;
  /*#endregion*/
}

static void teardown(void) {
  /*#region*/
  return;
  /*#endregion*/
}

static void checkAttribute(XmlElement *elem,
                           XmlAttribute attributes[MAX_ATTRIBUTES_PER_ELEMENT],
                           int length) {
  /*#region*/
  for (int i = 0; i < length; i++) {
    cr_expect_eq(strcmp(elem->attributes[i].name, attributes[i].name), 0);
    cr_expect_eq(strcmp(elem->attributes[i].value, attributes[i].value), 0);
  }
  /*#endregion*/
}

Test(T, sample, .fini = teardown, .init = setup) {
  /*#region*/
  char *b = "<bpmn:definitions id='def_1'"
            "targetNamespace='http://bpmn.io/schema/bpmn'>"
            "  <bpmn:process id='test' isExecutable='true'>"
            "    <bpmn:startEvent id='1' name='1'>"
            "       <bpmn:outgoing>Flow_1</bpmn:outgoing>"
            "    </bpmn:startEvent>"
            "    <bpmn:task id='2' name='2'>"
            "       <bpmn:incoming>Flow_1</bpmn:incoming>"
            "       <bpmn:outgoing>Flow_2_End</bpmn:outgoing>"
            "    </bpmn:task>"
            "    <bpmn:endEvent id='3' name='3'>"
            "       <bpmn:incoming>Flow_2_End</bpmn:incoming>"
            "    </bpmn:endEvent>"
            "    <bpmn:sequenceFlow id='Flow_1'sourceRef='1' "
            "targetRef='2'>NONE</bpmn:sequenceFlow>"
            "    <bpmn:sequenceFlow id='Flow_2'sourceRef='2' "
            "targetRef='3'>NONE</bpmn:sequenceFlow>"
            "  </bpmn:process>"
            "</bpmn:definitions>";

  Xdom *dom = xdom_parse(b);
  XmlElement *root = xdom_get_root(dom);
  XmlElement *node = root->children[0];

  XmlAttribute attributes[] = {{.name = "id", .value = "test"},
                               {.name = "isExecutable", .value = "true"}};
  checkAttribute(node, attributes, sizeof(attributes) / sizeof(XmlAttribute));
  cr_expect_eq(strcmp(node->attributes[0].name, "id"), 0);
  cr_expect_eq(strcmp(node->attributes[0].value, "test"), 0);
  xdom_print(dom, 2, true);
  return;
  /*#endregion*/
}
