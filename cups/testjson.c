//
// JSON API unit tests for CUPS.
//
// Copyright © 2022-2026 by OpenPrinting.
//
// Licensed under Apache License v2.0.  See the file "LICENSE" for more
// information.
//

#include "cups.h"
#include "json.h"
#include "test-internal.h"
#include <math.h>


//
// 'main()' - Main entry.
//

int					// O - Exit status
main(int  argc,				// I - Number of command-line arguments
     char *argv[])			// I - Command-line arguments
{
  int		i;			// Looping var
  cups_json_t	*json;			// JSON root object


  if (argc == 1)
  {
    // Do unit tests...
    cups_json_t	*current,		// Current node
		*parent;		// Current parent node
    cups_jtype_t type;			// Node type
    size_t	count;			// Number of children
    char	*s;			// JSON string
    time_t	last_modified = 0;	// Last-Modified value
    double	number;			// Number value
    static const char * const types[] =	// Node types
    {
      "CUPS_JTYPE_NULL",		// Null value
      "CUPS_JTYPE_FALSE",		// Boolean false value
      "CUPS_JTYPE_TRUE",		// Boolean true value
      "CUPS_JTYPE_NUMBER",		// Number value
      "CUPS_JTYPE_STRING",		// String value
      "CUPS_JTYPE_ARRAY",		// Array value
      "CUPS_JTYPE_OBJECT",		// Object value
      "CUPS_JTYPE_KEY"			// Object key (string)
    };
    static const struct			// JSON syntax parsing tests
    {
      bool	valid;			// Should this be valid?
      const char *data;			// JSON data
    } syntax_tests[] =
    {
      { true,  "{}" },
      { true,  " { \"a\" : 1, \"b\" : [2, 3] } \n\t" },
      { true,  "{\"a\":[],\"b\":{},\"c\":[{},[],[1,2],3]}" },
      { true,  "{\"a\":[true,false,null,\"text\",1.5e2]}" },
      { true,  "{\"a\":{\"b\":1},\"c\":2}" },
      { false, "{\"a\":1 \"b\":2}" },
      { false, "{\"a\":[1 2]}" },
      { false, "{\"a\":[{} {}]}" },
      { false, "{\"a\":{} \"b\":[]}" },
      { false, "{\"a\":1,}" },
      { false, "{\"a\":[1,]}" },
      { false, "{\"a\":[{},]}" },
      { false, "{\"a\":}" },
      { false, "{\"a\":{\"b\":}}" },
      { false, "{\"a\" 1}" },
      { false, "{,\"a\":1}" },
      { false, "{\"a\":[,1]}" },
      { false, "{\"a\":1,,\"b\":2}" },
      { false, "{}{}" },
      { false, "{} trailing text" },
      { false, "{\"a\":[1,2]" },
      { true,  "{\"a\":[-1,-0.5,1e308,1e-999]}" },
      { false, "{\"a\":-}" },
      { false, "{\"a\":[-]}" },
      { false, "{\"a\":1e999}" },
      { false, "{\"a\":[-1e999]}" }
    };

    for (i = 0; i < (int)(sizeof(syntax_tests) / sizeof(syntax_tests[0])); i ++)
    {
      testBegin("cupsJSONImportString(%s '%s')", syntax_tests[i].valid ? "good" : "bad", syntax_tests[i].data);

      json = cupsJSONImportString(syntax_tests[i].data);

      if ((json != NULL) == syntax_tests[i].valid)
        testEndMessage(true, syntax_tests[i].valid ? "loaded" : "rejected");
      else
        testEndMessage(false, syntax_tests[i].valid ? "rejected" : "loaded");

      cupsJSONDelete(json);
    }

    testBegin("cupsJSONNew(root object)");
    json = cupsJSONNew(NULL, NULL, CUPS_JTYPE_OBJECT);
    testEnd(json != NULL);

    testBegin("cupsJSONGetCount(root)");
    count = cupsJSONGetCount(json);
    testEndMessage(count == 0, "%u", (unsigned)count);

    testBegin("cupsJSONGetType(root)");
    type = cupsJSONGetType(json);
    testEndMessage(type == CUPS_JTYPE_OBJECT, "%s", types[type]);

    testBegin("cupsJSONNewKey('string')");
    current = cupsJSONNewKey(json, NULL, "string");
    testEnd(current != NULL);

    testBegin("cupsJSONGetType(key)");
    type = cupsJSONGetType(current);
    testEndMessage(type == CUPS_JTYPE_KEY, "%s", types[type]);

    testBegin("cupsJSONNewString('value')");
    current = cupsJSONNewString(json, current, "value");
    testEnd(current != NULL);

    testBegin("cupsJSONGetType(string)");
    type = cupsJSONGetType(current);
    testEndMessage(type == CUPS_JTYPE_STRING, "%s", types[type]);

    testBegin("cupsJSONNewKey('number')");
    current = cupsJSONNewKey(json, NULL, "number");
    testEnd(current != NULL);

    testBegin("cupsJSONNewNumber(42)");
    current = cupsJSONNewNumber(json, current, 42);
    testEnd(current != NULL);

    testBegin("cupsJSONGetType(number)");
    type = cupsJSONGetType(current);
    testEndMessage(type == CUPS_JTYPE_NUMBER, "%s", types[type]);

    testBegin("cupsJSONNewKey('null')");
    current = cupsJSONNewKey(json, NULL, "null");
    testEnd(current != NULL);

    testBegin("cupsJSONNew(null)");
    current = cupsJSONNew(json, current, CUPS_JTYPE_NULL);
    testEnd(current != NULL);

    testBegin("cupsJSONGetType(null)");
    type = cupsJSONGetType(current);
    testEndMessage(type == CUPS_JTYPE_NULL, "%s", types[type]);

    testBegin("cupsJSONNewKey('false')");
    current = cupsJSONNewKey(json, NULL, "false");
    testEnd(current != NULL);

    testBegin("cupsJSONNew(false)");
    current = cupsJSONNew(json, current, CUPS_JTYPE_FALSE);
    testEnd(current != NULL);

    testBegin("cupsJSONGetType(false)");
    type = cupsJSONGetType(current);
    testEndMessage(type == CUPS_JTYPE_FALSE, "%s", types[type]);

    testBegin("cupsJSONNewKey('true')");
    current = cupsJSONNewKey(json, NULL, "true");
    testEnd(current != NULL);

    testBegin("cupsJSONNew(true)");
    current = cupsJSONNew(json, current, CUPS_JTYPE_TRUE);
    testEnd(current != NULL);

    testBegin("cupsJSONGetType(true)");
    type = cupsJSONGetType(current);
    testEndMessage(type == CUPS_JTYPE_TRUE, "%s", types[type]);

    testBegin("cupsJSONNewKey('array')");
    current = cupsJSONNewKey(json, NULL, "array");
    testEnd(current != NULL);

    testBegin("cupsJSONNew(array)");
    parent = cupsJSONNew(json, current, CUPS_JTYPE_ARRAY);
    testEnd(parent != NULL);

    testBegin("cupsJSONGetType(array)");
    type = cupsJSONGetType(parent);
    testEndMessage(type == CUPS_JTYPE_ARRAY, "%s", types[type]);

    testBegin("cupsJSONNewString(array, 'foo')");
    current = cupsJSONNewString(parent, NULL, "foo");
    testEnd(current != NULL);

    testBegin("cupsJSONNewString(array, 'bar')");
    current = cupsJSONNewString(parent, current, "bar");
    testEnd(current != NULL);

    testBegin("cupsJSONNewNumber(array, 0.5)");
    current = cupsJSONNewNumber(parent, current, 0.5);
    testEnd(current != NULL);

    testBegin("cupsJSONNewNumber(array, 123456789123456789.0)");
    current = cupsJSONNewNumber(parent, current, 123456789123456789.0);
    testEnd(current != NULL);

    testBegin("cupsJSONNew(array, null)");
    current = cupsJSONNew(parent, current, CUPS_JTYPE_NULL);
    testEnd(current != NULL);

    testBegin("cupsJSONNewKey('object')");
    current = cupsJSONNewKey(json, NULL, "object");
    testEnd(current != NULL);

    testBegin("cupsJSONNew(object)");
    parent = cupsJSONNew(json, current, CUPS_JTYPE_OBJECT);
    testEnd(parent != NULL);

    testBegin("cupsJSONNewKey(object, 'a')");
    current = cupsJSONNewKey(parent, NULL, "a");
    testEnd(current != NULL);

    testBegin("cupsJSONNewString(object, 'one')");
    current = cupsJSONNewString(parent, current, "one");
    testEnd(current != NULL);

    testBegin("cupsJSONNewKey(object, 'b')");
    current = cupsJSONNewKey(parent, current, "b");
    testEnd(current != NULL);

    testBegin("cupsJSONNewNumber(object, 2)");
    current = cupsJSONNewNumber(parent, current, 2);
    testEnd(current != NULL);

    testBegin("cupsJSONNewKey('emptyArray')");
    current = cupsJSONNewKey(json, NULL, "emptyArray");
    testEnd(current != NULL);

    testBegin("cupsJSONNew(array)");
    parent = cupsJSONNew(json, current, CUPS_JTYPE_ARRAY);
    testEnd(parent != NULL);

    testBegin("cupsJSONNewKey('emptyObject')");
    current = cupsJSONNewKey(json, NULL, "emptyObject");
    testEnd(current != NULL);

    testBegin("cupsJSONNew(object)");
    parent = cupsJSONNew(json, current, CUPS_JTYPE_OBJECT);
    testEnd(parent != NULL);

    testBegin("cupsJSONGetCount(root)");
    count = cupsJSONGetCount(json);
    testEndMessage(count == 18, "%u", (unsigned)count);

    testBegin("cupsJSONFind('number')");
    number = cupsJSONGetNumber(cupsJSONFind(json, "number"));
    testEndMessage(fabs(number-42.0) < 0.01, "%g", number);

    testBegin("cupsJSONExportFile(root, 'test.json')");
    if (cupsJSONExportFile(json, "test.json"))
    {
      testEnd(true);

      testBegin("cupsJSONImportFile('test.json')");
      parent = cupsJSONImportFile("test.json");
      testEnd(parent != NULL);

      cupsJSONDelete(parent);
    }
    else
    {
      testEndMessage(false, "%s", cupsGetErrorString());
    }

    testBegin("cupsJSONExportString(root)");
    if ((s = cupsJSONExportString(json)) != NULL)
    {
      testEnd(true);

      testBegin("cupsJSONImportString('%s')", s);
      parent = cupsJSONImportString(s);
      testEnd(parent != NULL);

      testBegin("cupsJSONGetCount(imported)");
      count = cupsJSONGetCount(parent);
      testEndMessage(count == 18, "%u", (unsigned)count);

      cupsJSONDelete(parent);
      free(s);
    }
    else
    {
      testEndMessage(false, "%s", cupsGetErrorString());
    }

    testBegin("cupsJSONDelete(root)");
    cupsJSONDelete(json);
    testEnd(true);

    testBegin("cupsJSONImportString('{\"a\":\"\\uD834\\uDD1E\"}')");
    if ((json = cupsJSONImportString("{\"a\":\"\\uD834\\uDD1E\"}")) != NULL)
    {
      if ((s = (char *)cupsJSONGetString(cupsJSONFind(json, "a"))) == NULL)
      {
        testEndMessage(false, "no string imported");
      }
      else if (strcmp(s, "\xf0\x9d\x84\x9e"))
      {
        testEndMessage(false, "wrong string imported");
      }
      else
      {
        testEndMessage(true, "got treble chef");
      }

      cupsJSONDelete(json);
    }
    else
    {
      testEndMessage(false, "unable to load Unicode surrogate escapes");
    }

    testBegin("cupsJSONExportString(child object)");
    if ((json = cupsJSONImportString("{\"a\":{\"b\":[1,2],\"c\":{\"d\":true}},\"e\":null}")) != NULL)
    {
      if ((s = cupsJSONExportString(cupsJSONFind(json, "a"))) == NULL)
        testEndMessage(false, "%s", cupsGetErrorString());
      else if (strcmp(s, "{\"b\":[1,2],\"c\":{\"d\":true}}"))
        testEndMessage(false, "got '%s'", s);
      else
        testEndMessage(true, "%s", s);

      free(s);
      cupsJSONDelete(json);
    }
    else
    {
      testEndMessage(false, "%s", cupsGetErrorString());
    }

    testBegin("cupsJSONImportURL('https://accounts.google.com/.well-known/openid-configuration', no last modified)");
    json = cupsJSONImportURL("https://accounts.google.com/.well-known/openid-configuration", &last_modified);

    if (json)
    {
      char	last_modified_date[256];// Last-Modified string value
      const char *jwks_uri;		// jwks_uri value

      testEnd(true);

      testBegin("cupsJSONFind('jwks_uri')");
      if ((jwks_uri = cupsJSONGetString(cupsJSONFind(json, "jwks_uri"))) != NULL)
        testEndMessage(true, "%s", jwks_uri);
      else
        testEnd(false);

      cupsJSONDelete(json);

      testBegin("cupsJSONImportURL('https://accounts.google.com/.well-known/openid-configuration', since %s)", httpGetDateString2(last_modified, last_modified_date, sizeof(last_modified_date)));
      json = cupsJSONImportURL("https://accounts.google.com/.well-known/openid-configuration", &last_modified);

      if (json)
        testEnd(true);
      else if (cupsGetError() == IPP_STATUS_OK_EVENTS_COMPLETE)
        testEndMessage(true, "no change from last request");
      else
        testEndMessage(false, cupsGetErrorString());

      cupsJSONDelete(json);
    }
    else if (cupsGetError() == IPP_STATUS_ERROR_SERVICE_UNAVAILABLE)
    {
      testEndMessage(true, "%s", cupsGetErrorString());
    }
    else
    {
      testEndMessage(false, "%s", cupsGetErrorString());
    }

    if (!testsPassed)
      return (1);
  }
  else
  {
    // Try loading JSON files/strings on the command-line...
    for (i = 1; i < argc; i ++)
    {
      if (argv[i][0] == '{')
      {
        // Load JSON string...
        if ((json = cupsJSONImportString(argv[i])) != NULL)
          printf("string%d: OK, %u key/value pairs in root object.\n", i, (unsigned)(cupsJSONGetCount(json) / 2));
        else
          fprintf(stderr, "string%d: %s\n", i, cupsGetErrorString());
      }
      else if ((json = cupsJSONImportFile(argv[i])) != NULL)
	printf("%s: OK, %u key/value pairs in root object.\n", argv[i], (unsigned)(cupsJSONGetCount(json) / 2));
      else
	fprintf(stderr, "%s: %s\n", argv[i], cupsGetErrorString());

      cupsJSONDelete(json);
    }
  }

  return (0);
}
