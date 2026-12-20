//
// IPP unit test program for libcups.
//
// Copyright © 2021-2026 by OpenPrinting.
// Copyright © 2007-2019 by Apple Inc.
// Copyright © 1997-2005 by Easy Software Products.
//
// Licensed under Apache License v2.0.  See the file "LICENSE" for more
// information.
//

#include "file.h"
#include "string-private.h"
#include "ipp-private.h"
#include "test-internal.h"
#ifdef _WIN32
#  include <io.h>
#else
#  include <unistd.h>
#  include <fcntl.h>
#endif // _WIN32


//
// Local types...
//

typedef struct _ippdata_t
{
  size_t	rpos,			// Read position
		wused,			// Bytes used
		wsize;			// Max size of buffer
  ipp_uchar_t	*wbuffer;		// Buffer
} _ippdata_t;


//
// Local globals...
//

static ipp_uchar_t collection[] =	// Collection buffer
		{
		  0x01, 0x01,		// IPP version
		  0x00, 0x02,		// Print-Job operation
		  0x00, 0x00, 0x00, 0x01,
					// Request ID

		  IPP_TAG_OPERATION,

		  IPP_TAG_CHARSET,
		  0x00, 0x12,		// Name length + name
		  'a','t','t','r','i','b','u','t','e','s','-',
		  'c','h','a','r','s','e','t',
		  0x00, 0x05,		// Value length + value
		  'u','t','f','-','8',

		  IPP_TAG_LANGUAGE,
		  0x00, 0x1b,		// Name length + name
		  'a','t','t','r','i','b','u','t','e','s','-',
		  'n','a','t','u','r','a','l','-','l','a','n',
		  'g','u','a','g','e',
		  0x00, 0x02,		// Value length + value
		  'e','n',

		  IPP_TAG_URI,
		  0x00, 0x0b,		// Name length + name
		  'p','r','i','n','t','e','r','-','u','r','i',
		  0x00, 0x1c,			// Value length + value
		  'i','p','p',':','/','/','l','o','c','a','l',
		  'h','o','s','t','/','p','r','i','n','t','e',
		  'r','s','/','f','o','o',

		  IPP_TAG_JOB,		// job group tag

		  IPP_TAG_BEGIN_COLLECTION,
					// begCollection tag
		  0x00, 0x09,		// Name length + name
		  'm', 'e', 'd', 'i', 'a', '-', 'c', 'o', 'l',
		  0x00, 0x00,		// No value
		    IPP_TAG_MEMBERNAME,	// memberAttrName tag
		    0x00, 0x00,		// No name
		    0x00, 0x0a,		// Value length + value
		    'm', 'e', 'd', 'i', 'a', '-', 's', 'i', 'z', 'e',
		    IPP_TAG_BEGIN_COLLECTION,
					// begCollection tag
		    0x00, 0x00,		// Name length + name
		    0x00, 0x00,		// No value
		      IPP_TAG_MEMBERNAME,
					// memberAttrName tag
		      0x00, 0x00,	// No name
		      0x00, 0x0b,	// Value length + value
		      'x', '-', 'd', 'i', 'm', 'e', 'n', 's', 'i', 'o', 'n',
		      IPP_TAG_INTEGER,	// integer tag
		      0x00, 0x00,	// No name
		      0x00, 0x04,	// Value length + value
		      0x00, 0x00, 0x54, 0x56,
		      IPP_TAG_MEMBERNAME,
					// memberAttrName tag
		      0x00, 0x00,	// No name
		      0x00, 0x0b,	// Value length + value
		      'y', '-', 'd', 'i', 'm', 'e', 'n', 's', 'i', 'o', 'n',
		      IPP_TAG_INTEGER,	// integer tag
		      0x00, 0x00,	// No name
		      0x00, 0x04,	// Value length + value
		      0x00, 0x00, 0x6d, 0x24,
		    IPP_TAG_END_COLLECTION,
					// endCollection tag
		    0x00, 0x00,		// No name
		    0x00, 0x00,		// No value
		    IPP_TAG_MEMBERNAME,	// memberAttrName tag
		    0x00, 0x00,		// No name
		    0x00, 0x0b,		// Value length + value
		    'm', 'e', 'd', 'i', 'a', '-', 'c', 'o', 'l', 'o', 'r',
		    IPP_TAG_KEYWORD,	// keyword tag
		    0x00, 0x00,		// No name
		    0x00, 0x04,		// Value length + value
		    'b', 'l', 'u', 'e',

		    IPP_TAG_MEMBERNAME,	// memberAttrName tag
		    0x00, 0x00,		// No name
		    0x00, 0x0a,		// Value length + value
		    'm', 'e', 'd', 'i', 'a', '-', 't', 'y', 'p', 'e',
		    IPP_TAG_KEYWORD,	// keyword tag
		    0x00, 0x00,		// No name
		    0x00, 0x05,		// Value length + value
		    'p', 'l', 'a', 'i', 'n',
		  IPP_TAG_END_COLLECTION,
					// endCollection tag
		  0x00, 0x00,		// No name
		  0x00, 0x00,		// No value

		  IPP_TAG_BEGIN_COLLECTION,
					// begCollection tag
		  0x00, 0x00,		// No name
		  0x00, 0x00,		// No value
		    IPP_TAG_MEMBERNAME,	// memberAttrName tag
		    0x00, 0x00,		// No name
		    0x00, 0x0a,		// Value length + value
		    'm', 'e', 'd', 'i', 'a', '-', 's', 'i', 'z', 'e',
		    IPP_TAG_BEGIN_COLLECTION,
					// begCollection tag
		    0x00, 0x00,		// Name length + name
		    0x00, 0x00,		// No value
		      IPP_TAG_MEMBERNAME,
					// memberAttrName tag
		      0x00, 0x00,	// No name
		      0x00, 0x0b,	// Value length + value
		      'x', '-', 'd', 'i', 'm', 'e', 'n', 's', 'i', 'o', 'n',
		      IPP_TAG_INTEGER,	// integer tag
		      0x00, 0x00,	// No name
		      0x00, 0x04,	// Value length + value
		      0x00, 0x00, 0x52, 0x08,
		      IPP_TAG_MEMBERNAME,
					// memberAttrName tag
		      0x00, 0x00,	// No name
		      0x00, 0x0b,	// Value length + value
		      'y', '-', 'd', 'i', 'm', 'e', 'n', 's', 'i', 'o', 'n',
		      IPP_TAG_INTEGER,	// integer tag
		      0x00, 0x00,	// No name
		      0x00, 0x04,	// Value length + value
		      0x00, 0x00, 0x74, 0x04,
		    IPP_TAG_END_COLLECTION,
					// endCollection tag
		    0x00, 0x00,		// No name
		    0x00, 0x00,		// No value
		    IPP_TAG_MEMBERNAME,	// memberAttrName tag
		    0x00, 0x00,		// No name
		    0x00, 0x0b,		// Value length + value
		    'm', 'e', 'd', 'i', 'a', '-', 'c', 'o', 'l', 'o', 'r',
		    IPP_TAG_KEYWORD,	// keyword tag
		    0x00, 0x00,		// No name
		    0x00, 0x05,		// Value length + value
		    'p', 'l', 'a', 'i', 'd',

		    IPP_TAG_MEMBERNAME,	// memberAttrName tag
		    0x00, 0x00,		// No name
		    0x00, 0x0a,		// Value length + value
		    'm', 'e', 'd', 'i', 'a', '-', 't', 'y', 'p', 'e',
		    IPP_TAG_KEYWORD,	// keyword tag
		    0x00, 0x00,		// No name
		    0x00, 0x06,		// Value length + value
		    'g', 'l', 'o', 's', 's', 'y',
		  IPP_TAG_END_COLLECTION,
					// endCollection tag
		  0x00, 0x00,		// No name
		  0x00, 0x00,		// No value

		  IPP_TAG_END		// end tag
		};
static ipp_uchar_t bad_collection[] =	// Collection buffer (bad encoding)
		{
		  0x01, 0x01,		// IPP version
		  0x00, 0x02,		// Print-Job operation
		  0x00, 0x00, 0x00, 0x01,
					// Request ID

		  IPP_TAG_OPERATION,

		  IPP_TAG_CHARSET,
		  0x00, 0x12,		// Name length + name
		  'a','t','t','r','i','b','u','t','e','s','-',
		  'c','h','a','r','s','e','t',
		  0x00, 0x05,		// Value length + value
		  'u','t','f','-','8',

		  IPP_TAG_LANGUAGE,
		  0x00, 0x1b,		// Name length + name
		  'a','t','t','r','i','b','u','t','e','s','-',
		  'n','a','t','u','r','a','l','-','l','a','n',
		  'g','u','a','g','e',
		  0x00, 0x02,		// Value length + value
		  'e','n',

		  IPP_TAG_URI,
		  0x00, 0x0b,		// Name length + name
		  'p','r','i','n','t','e','r','-','u','r','i',
		  0x00, 0x1c,			// Value length + value
		  'i','p','p',':','/','/','l','o','c','a','l',
		  'h','o','s','t','/','p','r','i','n','t','e',
		  'r','s','/','f','o','o',

		  IPP_TAG_JOB,		// job group tag

		  IPP_TAG_BEGIN_COLLECTION,
					// begCollection tag
		  0x00, 0x09,		// Name length + name
		  'm', 'e', 'd', 'i', 'a', '-', 'c', 'o', 'l',
		  0x00, 0x00,		// No value
		    IPP_TAG_BEGIN_COLLECTION,
					// begCollection tag
		    0x00, 0x0a,		// Name length + name
		    'm', 'e', 'd', 'i', 'a', '-', 's', 'i', 'z', 'e',
		    0x00, 0x00,		// No value
		      IPP_TAG_INTEGER,	// integer tag
		      0x00, 0x0b,	// Name length + name
		      'x', '-', 'd', 'i', 'm', 'e', 'n', 's', 'i', 'o', 'n',
		      0x00, 0x04,	// Value length + value
		      0x00, 0x00, 0x54, 0x56,
		      IPP_TAG_INTEGER,	// integer tag
		      0x00, 0x0b,	// Name length + name
		      'y', '-', 'd', 'i', 'm', 'e', 'n', 's', 'i', 'o', 'n',
		      0x00, 0x04,	// Value length + value
		      0x00, 0x00, 0x6d, 0x24,
		    IPP_TAG_END_COLLECTION,
					// endCollection tag
		    0x00, 0x00,		// No name
		    0x00, 0x00,		// No value
		  IPP_TAG_END_COLLECTION,
					// endCollection tag
		  0x00, 0x00,		// No name
		  0x00, 0x00,		// No value

		  IPP_TAG_END		// end tag
		};

static ipp_uchar_t mixed[] =		// Mixed value buffer
		{
		  0x01, 0x01,		// IPP version
		  0x00, 0x02,		// Print-Job operation
		  0x00, 0x00, 0x00, 0x01,
					// Request ID

		  IPP_TAG_OPERATION,

		  IPP_TAG_INTEGER,	// integer tag
		  0x00, 0x1f,		// Name length + name
		  'n', 'o', 't', 'i', 'f', 'y', '-', 'l', 'e', 'a', 's', 'e',
		  '-', 'd', 'u', 'r', 'a', 't', 'i', 'o', 'n', '-', 's', 'u',
		  'p', 'p', 'o', 'r', 't', 'e', 'd',
		  0x00, 0x04,		// Value length + value
		  0x00, 0x00, 0x00, 0x01,

		  IPP_TAG_RANGE,	// rangeOfInteger tag
		  0x00, 0x00,		// No name
		  0x00, 0x08,		// Value length + value
		  0x00, 0x00, 0x00, 0x10,
		  0x00, 0x00, 0x00, 0x20,

		  IPP_TAG_END		// end tag
		};

static ipp_uchar_t bad_out_of_band[] =	// Bad out-of-band values
		{
		  0x01, 0x01,		// IPP version
		  0x00, 0x00,		// successful-ok
		  0x00, 0x00, 0x00, 0x01,
					// Request ID
		  IPP_TAG_OPERATION,
		  IPP_TAG_NOVALUE,	// no-value tag
		  0x00, 0x01,		// Name length + name
		  'x',
		  0x00, 0x00,		// Value length 0 (no value)

		  IPP_TAG_NOVALUE,	// no-value tag
		  0x00, 0x00,		// Name length 0 for continuation
		  0x00, 0x01,		// Value length + value
		  'a',

		  IPP_TAG_END		// end tag
		};

static ipp_uchar_t extension[] =	// Extension value buffer
		{
		  0x02, 0x00,		// IPP version
		  0x00, 0x0b,		// Get-Printer-Attributes operation
		  0x00, 0x00, 0x00, 0x01,
					// Request ID

		  IPP_TAG_OPERATION,

		  IPP_TAG_EXTENSION,	// extension tag
		  0x00, 0x05,		// Name length + name
		  'x', '-', 'e', 'x', 't',
		  0x00, 0x06,		// Value length + value
		  0x40, 0x00, 0x00, 0x01,
					// Extension tag identifier
		  'h', 'i',		// Extension tag value

		  IPP_TAG_END		// end tag
		};

static ipp_uchar_t with_language[] =	// textWithLanguage/nameWithLanguage buffer
		{
		  0x02, 0x00,		// IPP version
		  0x00, 0x02,		// Print-Job operation
		  0x00, 0x00, 0x00, 0x01,
					// Request ID

		  IPP_TAG_OPERATION,

		  IPP_TAG_NAMELANG,	// nameWithLanguage tag
		  0x00, 0x06,		// Name length + name
		  'x', '-', 'n', 'a', 'm', 'e',
		  0x00, 0x0d,		// Value length
		  0x00, 0x02,		// Language length + language
		  'f', 'r',
		  0x00, 0x07,		// Text length + text
		  'R', 'a', 'p', 'p', 'o', 'r', 't',

		  IPP_TAG_NAMELANG,	// nameWithLanguage tag
		  0x00, 0x00,		// Name length 0 (1setOf)
		  0x00, 0x0c,		// Value length
		  0x00, 0x02,		// Language length + language
		  'e', 'n',
		  0x00, 0x06,		// Text length + text
		  'R', 'e', 'p', 'o', 'r', 't',

		  IPP_TAG_TEXTLANG,	// textWithLanguage tag
		  0x00, 0x06,		// Name length + name
		  'x', '-', 't', 'e', 'x', 't',
		  0x00, 0x0b,		// Value length
		  0x00, 0x02,		// Language length + language
		  'e', 'n',
		  0x00, 0x05,		// Text length + text
		  'h', 'e', 'l', 'l', 'o',

		  IPP_TAG_TEXTLANG,	// textWithLanguage tag
		  0x00, 0x00,		// Name length 0 (1setOf)
		  0x00, 0x0a,		// Value length
		  0x00, 0x02,		// Language length + language
		  'i', 't',
		  0x00, 0x04,		// Text length + text
		  'c', 'i', 'a', 'o',

		  IPP_TAG_END		// end tag
		};

static ipp_uchar_t keyword_with_language[] =
					// nameWithLanguage + keyword buffer
		{
		  0x02, 0x00,		// IPP version
		  0x00, 0x02,		// Print-Job operation
		  0x00, 0x00, 0x00, 0x01,
					// Request ID

		  IPP_TAG_OPERATION,

		  IPP_TAG_NAMELANG,	// nameWithLanguage tag
		  0x00, 0x06,		// Name length + name
		  'x', '-', 'n', 'a', 'm', 'e',
		  0x00, 0x0d,		// Value length
		  0x00, 0x02,		// Language length + language
		  'f', 'r',
		  0x00, 0x07,		// Text length + text
		  'R', 'a', 'p', 'p', 'o', 'r', 't',

		  IPP_TAG_KEYWORD,	// keyword tag
		  0x00, 0x00,		// Name length 0 (1setOf)
		  0x00, 0x04,		// Value length + value
		  'n', 'o', 'n', 'e',

		  IPP_TAG_END		// end tag
		};


//
// Local functions...
//

void	print_attributes(ipp_t *ipp, int indent);
ssize_t	read_cb(_ippdata_t *data, ipp_uchar_t *buffer, size_t bytes);
ssize_t	read_hex(cups_file_t *fp, ipp_uchar_t *buffer, size_t bytes);
int	test_file(const char *color);
bool	token_cb(ipp_file_t *f, void *user_data, const char *token);
ssize_t	write_cb(_ippdata_t *data, ipp_uchar_t *buffer, size_t bytes);


//
// 'main()' - Main entry.
//

int					// O - Exit status
main(int  argc,				// I - Number of command-line arguments
     char *argv[])			// I - Command-line arguments
{
  ipp_file_t	*file;			// IPP data file
  _ippdata_t	data;			// IPP buffer
  ipp_uchar_t	buffer[8192];		// Write buffer data
  ipp_t		*cols[3],		// Collections
		*size;			// media-size collection
  ipp_t		*request;		// Request
  ipp_attribute_t *media_col,		// media-col attribute
		*media_size,		// media-size attribute
		*attr,			// Other attribute
		*next;			// Next attribute
  ipp_state_t	state;			// State
  size_t	length;			// Length of data
  cups_file_t	*fp;			// File pointer
  size_t	i, j;			// Looping vars
  int		status = 0;		// Status of tests (0 = success, 1 = fail)
  time_t	tv;			// Time value
  const ipp_uchar_t *dv;		// Date value
#ifdef DEBUG
  const char	*name;			// Option name
#endif // DEBUG


  if (argc == 1)
  {
    // Test request generation code...
    testBegin("Create Sample Request");

    request = ippNew();
    request->request.version[0] = 0x01;
    request->request.version[1] = 0x01;
    request->request.op_status  = IPP_OP_PRINT_JOB;
    request->request.request_id = 1;

    ippAddString(request, IPP_TAG_OPERATION, IPP_TAG_CHARSET, "attributes-charset", NULL, "utf-8");
    ippAddString(request, IPP_TAG_OPERATION, IPP_TAG_LANGUAGE, "attributes-natural-language", NULL, "en");
    ippAddString(request, IPP_TAG_OPERATION, IPP_TAG_URI, "printer-uri", NULL, "ipp://localhost/printers/foo");

    cols[0] = ippNew();
    size    = ippNew();
    ippAddInteger(size, IPP_TAG_ZERO, IPP_TAG_INTEGER, "x-dimension", 21590);
    ippAddInteger(size, IPP_TAG_ZERO, IPP_TAG_INTEGER, "y-dimension", 27940);
    ippAddCollection(cols[0], IPP_TAG_JOB, "media-size", size);
    ippDelete(size);
    ippAddString(cols[0], IPP_TAG_JOB, IPP_TAG_KEYWORD, "media-color", NULL, "blue");
    ippAddString(cols[0], IPP_TAG_JOB, IPP_TAG_KEYWORD, "media-type", NULL, "plain");

    cols[1] = ippNew();
    size    = ippNew();
    ippAddInteger(size, IPP_TAG_ZERO, IPP_TAG_INTEGER, "x-dimension", 21000);
    ippAddInteger(size, IPP_TAG_ZERO, IPP_TAG_INTEGER, "y-dimension", 29700);
    ippAddCollection(cols[1], IPP_TAG_JOB, "media-size", size);
    ippDelete(size);
    ippAddString(cols[1], IPP_TAG_JOB, IPP_TAG_KEYWORD, "media-color", NULL, "plaid");
    ippAddString(cols[1], IPP_TAG_JOB, IPP_TAG_KEYWORD, "media-type", NULL, "glossy");

    ippAddCollections(request, IPP_TAG_JOB, "media-col", 2, (const ipp_t **)cols);
    ippDelete(cols[0]);
    ippDelete(cols[1]);

    length = ippGetLength(request);
    if (length != sizeof(collection))
    {
      testEndMessage(false, "wrong ippGetLength(), %u instead of %u bytes", (unsigned)length, (unsigned)sizeof(collection));
      status = 1;
    }
    else
      testEnd(true);

    // Write test #1...
    testBegin("Write Sample to Memory");

    data.wused   = 0;
    data.wsize   = sizeof(buffer);
    data.wbuffer = buffer;

    while ((state = ippWriteIO(&data, (ipp_io_cb_t)write_cb, 1, NULL, request)) != IPP_STATE_DATA)
      if (state == IPP_STATE_ERROR)
	break;

    if (state != IPP_STATE_DATA)
    {
      testEndMessage(false, "%u bytes written of %u", (unsigned)data.wused, (unsigned)sizeof(collection));
      status = 1;
    }
    else if (data.wused != sizeof(collection))
    {
      testEndMessage(false, "wrote %u bytes, expected %u bytes", (unsigned)data.wused, (unsigned)sizeof(collection));
      testError("Bytes Written");
      testHexDump(data.wbuffer, data.wused);
      testError("Baseline");
      testHexDump(collection, sizeof(collection));
      status = 1;
    }
    else if (memcmp(data.wbuffer, collection, data.wused))
    {
      for (i = 0; i < data.wused; i ++)
      {
        if (data.wbuffer[i] != collection[i])
	  break;
      }

      testEndMessage(false, "output does not match baseline at 0x%04x", (unsigned)i);
      testError("Bytes Written");
      testHexDump(data.wbuffer, data.wused);
      testError("Baseline");
      testHexDump(collection, sizeof(collection));
      status = 1;
    }
    else
    {
      testEnd(true);
    }

    ippDelete(request);

    // Read the data back in and confirm...
    testBegin("Read Sample from Memory");

    request   = ippNew();
    data.rpos = 0;

    while ((state = ippReadIO(&data, (ipp_io_cb_t)read_cb, 1, NULL, request)) != IPP_STATE_DATA)
    {
      if (state == IPP_STATE_ERROR)
	break;
    }

    length = ippGetLength(request);

    if (state != IPP_STATE_DATA)
    {
      testEndMessage(false, "%u bytes read of %u", (unsigned)data.rpos, (unsigned)data.wused);
      status = 1;
    }
    else if (data.rpos != data.wused)
    {
      testEndMessage(false, "read %u bytes, expected %u bytes", (unsigned)data.rpos, (unsigned)data.wused);
      print_attributes(request, 8);
      status = 1;
    }
    else if (length != sizeof(collection))
    {
      testEndMessage(false, "wrong ippLength(), %u instead of %u bytes", (unsigned)length, (unsigned)sizeof(collection));
      print_attributes(request, 8);
      status = 1;
    }
    else
    {
      testEnd(true);
    }

    testBegin("ippFindAttribute(media-col)");
    if ((media_col = ippFindAttribute(request, "media-col", IPP_TAG_BEGIN_COLLECTION)) == NULL)
    {
      if ((media_col = ippFindAttribute(request, "media-col", IPP_TAG_ZERO)) == NULL)
        testEndMessage(false, "not found");
      else
        testEndMessage(false, "wrong type - %s", ippTagString(media_col->value_tag));

      status = 1;
    }
    else if (media_col->num_values != 2)
    {
      testEndMessage(false, "wrong count - %d", media_col->num_values);
      status = 1;
    }
    else
    {
      testEnd(true);
    }

    if (media_col)
    {
      testBegin("ippFindAttribute(media-size 1)");
      if ((media_size = ippFindAttribute(media_col->values[0].collection, "media-size", IPP_TAG_BEGIN_COLLECTION)) == NULL)
      {
	if ((media_size = ippFindAttribute(media_col->values[0].collection, "media-col", IPP_TAG_ZERO)) == NULL)
	  testEndMessage(false, "not found");
	else
	  testEndMessage(false, "wrong type - %s", ippTagString(media_size->value_tag));

	status = 1;
      }
      else
      {
	if ((attr = ippFindAttribute(media_size->values[0].collection, "x-dimension", IPP_TAG_INTEGER)) == NULL)
	{
	  if ((attr = ippFindAttribute(media_size->values[0].collection, "x-dimension", IPP_TAG_ZERO)) == NULL)
	    testEndMessage(false, "missing x-dimension");
	  else
	    testEndMessage(false, "wrong type for x-dimension - %s",  ippTagString(attr->value_tag));

	  status = 1;
	}
	else if (attr->values[0].integer != 21590)
	{
	  testEndMessage(false, "wrong value for x-dimension - %d", attr->values[0].integer);
	  status = 1;
	}
	else if ((attr = ippFindAttribute(media_size->values[0].collection, "y-dimension", IPP_TAG_INTEGER)) == NULL)
	{
	  if ((attr = ippFindAttribute(media_size->values[0].collection, "y-dimension", IPP_TAG_ZERO)) == NULL)
	    testEndMessage(false, "missing y-dimension");
	  else
	    testEndMessage(false, "wrong type for y-dimension - %s", ippTagString(attr->value_tag));

	  status = 1;
	}
	else if (attr->values[0].integer != 27940)
	{
	  testEndMessage(false, "wrong value for y-dimension - %d", attr->values[0].integer);
	  status = 1;
	}
	else
	{
	  testEnd(true);
	}
      }

      testBegin("ippFindAttribute(media-size 2)");
      if ((media_size = ippFindAttribute(media_col->values[1].collection, "media-size", IPP_TAG_BEGIN_COLLECTION)) == NULL)
      {
	if ((media_size = ippFindAttribute(media_col->values[1].collection, "media-col", IPP_TAG_ZERO)) == NULL)
	  testEndMessage(false, "not found");
	else
	  testEndMessage(false, "wrong type - %s", ippTagString(media_size->value_tag));

	status = 1;
      }
      else
      {
	if ((attr = ippFindAttribute(media_size->values[0].collection, "x-dimension", IPP_TAG_INTEGER)) == NULL)
	{
	  if ((attr = ippFindAttribute(media_size->values[0].collection, "x-dimension", IPP_TAG_ZERO)) == NULL)
	    testEndMessage(false, "missing x-dimension");
	  else
	    testEndMessage(false, "wrong type for x-dimension - %s", ippTagString(attr->value_tag));

	  status = 1;
	}
	else if (attr->values[0].integer != 21000)
	{
	  testEndMessage(false, "wrong value for x-dimension - %d", attr->values[0].integer);
	  status = 1;
	}
	else if ((attr = ippFindAttribute(media_size->values[0].collection, "y-dimension",  IPP_TAG_INTEGER)) == NULL)
	{
	  if ((attr = ippFindAttribute(media_size->values[0].collection, "y-dimension", IPP_TAG_ZERO)) == NULL)
	    testEndMessage(false, "missing y-dimension");
	  else
	    testEndMessage(false, "wrong type for y-dimension - %s", ippTagString(attr->value_tag));

	  status = 1;
	}
	else if (attr->values[0].integer != 29700)
	{
	  testEndMessage(false, "wrong value for y-dimension - %d",
		 attr->values[0].integer);
	  status = 1;
	}
	else
	{
	  testEnd(true);
	}
      }
    }

    // Test hierarchical find...
    testBegin("ippFindAttribute(media-col/media-size/x-dimension)");
    if ((attr = ippFindAttribute(request, "media-col/media-size/x-dimension", IPP_TAG_INTEGER)) != NULL)
    {
      if (ippGetInteger(attr, 0) != 21590)
      {
        testEndMessage(false, "wrong value for x-dimension - %d", ippGetInteger(attr, 0));
        status = 1;
      }
      else
      {
        testEnd(true);
      }
    }
    else
    {
      testEndMessage(false, "not found");
      status = 1;
    }

    testBegin("ippFindNextAttribute(media-col/media-size/x-dimension)");
    if ((attr = ippFindNextAttribute(request, "media-col/media-size/x-dimension", IPP_TAG_INTEGER)) != NULL)
    {
      if (ippGetInteger(attr, 0) != 21000)
      {
        testEndMessage(false, "wrong value for x-dimension - %d", ippGetInteger(attr, 0));
        status = 1;
      }
      else
      {
        testEnd(true);
      }
    }
    else
    {
      testEndMessage(false, "not found");
      status = 1;
    }

    testBegin("ippFindNextAttribute(media-col/media-size/x-dimension) again");
    if ((attr = ippFindNextAttribute(request, "media-col/media-size/x-dimension", IPP_TAG_INTEGER)) != NULL)
    {
      testEndMessage(false, "got %d, expected nothing", ippGetInteger(attr, 0));
      status = 1;
    }
    else
    {
      testEnd(true);
    }

    ippDelete(request);

    // Test repeated hierarchical finds, including a collection value that does
    // not have the member attribute...
    request = ippNew();
    for (i = 0; i < 3; i ++)
    {
      cols[i] = ippNew();
      ippAddInteger(cols[i], IPP_TAG_ZERO, IPP_TAG_INTEGER, i == 0 ? "other" : "member", i);
    }
    ippAddCollections(request, IPP_TAG_JOB, "test-col", 3, (const ipp_t **)cols);
    for (i = 0; i < 3; i ++)
      ippDelete(cols[i]);

    for (i = 0; i < 2; i ++)
    {
      int count = 0;			// Number of member attributes

      testBegin("ippFindNextAttribute(test-col/member) pass %d", (int)i + 1);
      for (attr = ippFindAttribute(request, "test-col/member", IPP_TAG_INTEGER); attr; attr = ippFindNextAttribute(request, "test-col/member", IPP_TAG_INTEGER))
        count ++;

      if (count != 2)
      {
        testEndMessage(false, "got %d attributes, expected 2", count);
        status = 1;
      }
      else
      {
        testEnd(true);
      }
    }

    ippDelete(request);

    // Read the bad collection data and confirm we get an error...
    testBegin("Read Bad Collection from Memory");

    request = ippNew();
    data.rpos    = 0;
    data.wused   = sizeof(bad_collection);
    data.wsize   = sizeof(bad_collection);
    data.wbuffer = bad_collection;

    while ((state = ippReadIO(&data, (ipp_io_cb_t)read_cb, 1, NULL, request)) != IPP_STATE_DATA)
    {
      if (state == IPP_STATE_ERROR)
	break;
    }

    ippDelete(request);

    if (state != IPP_STATE_ERROR)
      testEndMessage(false, "read successful");
    else
      testEnd(true);

    // Read the mixed data and confirm we converted everything to rangeOfInteger
    // values...
    testBegin("Read Mixed integer/rangeOfInteger from Memory");

    request = ippNew();
    data.rpos    = 0;
    data.wused   = sizeof(mixed);
    data.wsize   = sizeof(mixed);
    data.wbuffer = mixed;

    while ((state = ippReadIO(&data, (ipp_io_cb_t)read_cb, 1, NULL, request)) != IPP_STATE_DATA)
    {
      if (state == IPP_STATE_ERROR)
	break;
    }

    length = ippGetLength(request);

    if (state != IPP_STATE_DATA)
    {
      testEndMessage(false, "%u bytes read of %u", (unsigned)data.rpos, (unsigned)data.wused);
      status = 1;
    }
    else if (data.rpos != sizeof(mixed))
    {
      testEndMessage(false, "read %u bytes, expected %u bytes", (unsigned)data.rpos, (unsigned)sizeof(mixed));
      print_attributes(request, 8);
      status = 1;
    }
    else if (length != (sizeof(mixed) + 4))
    {
      testEndMessage(false, "wrong ippLength(), %u instead of %u bytes", (unsigned)length, (unsigned)sizeof(mixed) + 4);
      print_attributes(request, 8);
      status = 1;
    }
    else
    {
      testEnd(true);
    }
    testBegin("ippFindAttribute(notify-lease-duration-supported)");
    if ((attr = ippFindAttribute(request, "notify-lease-duration-supported", IPP_TAG_ZERO)) == NULL)
    {
      testEndMessage(false, "not found");
      status = 1;
    }
    else if (attr->value_tag != IPP_TAG_RANGE)
    {
      testEndMessage(false, "wrong type - %s", ippTagString(attr->value_tag));
      status = 1;
    }
    else if (attr->num_values != 2)
    {
      testEndMessage(false, "wrong count - %d", attr->num_values);
      status = 1;
    }
    else if (attr->values[0].range.lower != 1 || attr->values[0].range.upper != 1 || attr->values[1].range.lower != 16 || attr->values[1].range.upper != 32)
    {
      testEndMessage(false, "wrong values - %d,%d and %d,%d", attr->values[0].range.lower, attr->values[0].range.upper, attr->values[1].range.lower, attr->values[1].range.upper);
      status = 1;
    }
    else
    {
      testEnd(true);
    }

    ippDelete(request);

    // Read the extension data and confirm ippGetLength() matches...
    testBegin("Read Bad Out-of-Band Values from Memory");

    request = ippNew();
    data.rpos    = 0;
    data.wused   = sizeof(bad_out_of_band);
    data.wsize   = sizeof(bad_out_of_band);
    data.wbuffer = bad_out_of_band;

    while ((state = ippReadIO(&data, (ipp_io_cb_t)read_cb, 1, NULL, request)) != IPP_STATE_DATA)
    {
      if (state == IPP_STATE_ERROR)
	break;
    }

    length = ippGetLength(request);

    if (state != IPP_STATE_DATA)
    {
      testEndMessage(false, "%u bytes read of %u", (unsigned)data.rpos, (unsigned)data.wused);
      status = 1;
    }
    else if (length != (sizeof(bad_out_of_band) - 1))
    {
      testEndMessage(false, "wrong ippGetLength(), %u instead of %u bytes", (unsigned)length, (unsigned)sizeof(bad_out_of_band) - 1);
      print_attributes(request, 8);
      status = 1;
    }
    else
    {
      testEnd(true);
    }

    testBegin("ippValidateAtrributes");
    testEnd(ippValidateAttributes(request));

    testBegin("ippFind(x, IPP_TAG_ZERO)");
    testEnd(ippFindAttribute(request, "x", IPP_TAG_ZERO) != NULL);

    testBegin("ippFind(x, IPP_TAG_NOVALUE)");
    attr = ippFindAttribute(request, "x", IPP_TAG_NOVALUE);
    if (attr)
    {
      if (ippGetCount(attr) != 2)
        testEndMessage(false, "got %d values, expected 2", ippGetCount(attr));
      else
        testEnd(true);
    }
    else
    {
      testEnd(false);
    }

    ippDelete(request);

    // Make sure deleting the attribute returned during iteration doesn't leave
    // a dangling "find" pointer that causes a use-after-free on the next call...
    request = ippNew();
    ippAddString(request, IPP_TAG_OPERATION, IPP_TAG_CHARSET, "attributes-charset", NULL, "utf-8");
    ippAddString(request, IPP_TAG_OPERATION, IPP_TAG_LANGUAGE, "attributes-natural-language", NULL, "en");
    ippAddString(request, IPP_TAG_OPERATION, IPP_TAG_KEYWORD, "victim", NULL, "v");
    ippAddString(request, IPP_TAG_OPERATION, IPP_TAG_KEYWORD, "sentinel", NULL, "s");

    testBegin("ippDeleteAttribute() during iteration");
    ippGetFirstAttribute(request);		// attributes-charset
    ippGetNextAttribute(request);		// attributes-natural-language
    attr = ippGetNextAttribute(request);		// victim
    ippDeleteAttribute(request, attr);		// free victim; must not dangle
    next = ippGetNextAttribute(request);	// reads the find pointer

    if (!next || !ippGetName(next) || strcmp(ippGetName(next), "sentinel"))
    {
      testEndMessage(false, "got '%s', expected 'sentinel'", next ? ippGetName(next) : "(null)");
      status = 1;
    }
    else if (ippGetNextAttribute(request) != NULL)
    {
      testEndMessage(false, "expected end of attributes after 'sentinel'");
      status = 1;
    }
    else
    {
      testEnd(true);
    }

    ippDelete(request);

    // Read textWithLanguage/nameWithLanguage values and copy them...
    ipp_t		*copy;		// Copy of request
    ipp_attribute_t	*copyattr;	// Copied attribute
    const char		*text,		// Copied text
			*language;	// Copied language
    static const char * const names[] =	// Attribute names
    {
      "x-name",
      "x-text"
    };
    static const char * const texts[][2] =
    {					// Attribute string values
      { "Rapport", "Report" },
      { "hello", "ciao" }
    };
    static const char * const languages[][2] =
    {					// Attribute language values
      { "fr", "en" },
      { "en", "it" }
    };

    testBegin("Read textWithLanguage/nameWithLanguage from Memory");

    request = ippNew();
    data.rpos    = 0;
    data.wused   = sizeof(with_language);
    data.wsize   = sizeof(with_language);
    data.wbuffer = with_language;

    while ((state = ippReadIO(&data, (ipp_io_cb_t)read_cb, 1, NULL, request)) != IPP_STATE_DATA)
    {
      if (state == IPP_STATE_ERROR)
	break;
    }

    if (state != IPP_STATE_DATA)
    {
      testEndMessage(false, "%u bytes read of %u", (unsigned)data.rpos, (unsigned)data.wused);
      status = 1;
    }
    else if (data.rpos != data.wused)
    {
      testEndMessage(false, "read %u bytes, expected %u bytes", (unsigned)data.rpos, (unsigned)data.wused);
      print_attributes(request, 8);
      status = 1;
    }
    else
    {
      testEnd(true);
    }

    for (i = 0; i < 2; i ++)
    {
      testBegin("ippFindAttribute(%s)", names[i]);
      testEnd((attr = ippFindAttribute(request, names[i], IPP_TAG_ZERO)) != NULL);

      for (j = 0; j < 2; j ++)
      {
        testBegin("ippGetString(%s, %u)", names[i], (unsigned)j);
        text = ippGetString(attr, j, &language);

        if (text && !strcmp(text, texts[i][j]) && language && !strcmp(language, languages[i][j]))
          testEndMessage(true, "'%s'(%s)", text, language);
        else
          testEndMessage(false, "got '%s'(%s), expected '%s'(%s)", text, language, texts[i][j], languages[i][j]);
      }

      testBegin("ippCopyAttribute(%s)", names[i]);
      copy = ippNew();
      testEnd((copyattr = ippCopyAttribute(copy, attr, /*quickcopy*/false)) != NULL);

      for (j = 0; j < 2; j ++)
      {
        testBegin("ippGetString(copy of %s, %u)", names[i], (unsigned)j);
        text = ippGetString(copyattr, j, &language);

        if (text && !strcmp(text, texts[i][j]) && language && !strcmp(language, languages[i][j]))
          testEndMessage(true, "'%s'(%s)", text, language);
        else
          testEndMessage(false, "got '%s'(%s), expected '%s'(%s)", text, language, texts[i][j], languages[i][j]);
      }

      ippDelete(copy);
    }

    ippDelete(request);

    // Read a nameWithLanguage value followed by a keyword value...
    testBegin("Read nameWithLanguage/keyword from Memory");

    request = ippNew();
    data.rpos    = 0;
    data.wused   = sizeof(keyword_with_language);
    data.wsize   = sizeof(keyword_with_language);
    data.wbuffer = keyword_with_language;

    while ((state = ippReadIO(&data, (ipp_io_cb_t)read_cb, 1, NULL, request)) != IPP_STATE_DATA)
    {
      if (state == IPP_STATE_ERROR)
	break;
    }

    if (state != IPP_STATE_DATA)
    {
      testEndMessage(false, "%u bytes read of %u", (unsigned)data.rpos, (unsigned)data.wused);
      status = 1;
    }
    else
    {
      testEnd(true);
    }

    testBegin("ippGetString(x-name, 1)");
    text = ippGetString(ippFindAttribute(request, "x-name", IPP_TAG_NAMELANG), 1, &language);
    if (text && !strcmp(text, "none") && language && !strcmp(language, "en-us"))
    {
      testEndMessage(true, "'%s'(%s)", text, language);
    }
    else
    {
      testEndMessage(false, "got '%s'(%s), expected 'none'(en-us)", text, language);
      status = 1;
    }

    testBegin("ippValidateAttributes");
    if (ippValidateAttributes(request))
    {
      testEnd(true);
    }
    else
    {
      testEndMessage(false, "%s", cupsGetErrorString());
      status = 1;
    }

    ippDelete(request);

    // Read the extension data and confirm ippGetLength() matches...
    testBegin("Read Extension Value from Memory");

    request = ippNew();
    data.rpos    = 0;
    data.wused   = sizeof(extension);
    data.wsize   = sizeof(extension);
    data.wbuffer = extension;

    while ((state = ippReadIO(&data, (ipp_io_cb_t)read_cb, 1, NULL, request)) != IPP_STATE_DATA)
    {
      if (state == IPP_STATE_ERROR)
	break;
    }

    length = ippGetLength(request);

    if (state != IPP_STATE_DATA)
    {
      testEndMessage(false, "%d bytes read", (int)data.rpos);
      status = 1;
    }
    else if (length != sizeof(extension))
    {
      testEndMessage(false, "wrong ippGetLength(), %d instead of %d bytes", (int)length, (int)sizeof(extension));
      print_attributes(request, 8);
      status = 1;
    }
    else
    {
      testEnd(true);
    }

    testBegin("ippFind(x-ext, IPP_TAG_ZERO)");
    testEnd(ippFindAttribute(request, "x-ext", IPP_TAG_ZERO) != NULL);

    testBegin("ippFind(x-ext, IPP_TAG_EXTENSION)");
    if ((attr = ippFindAttribute(request, "x-ext", IPP_TAG_EXTENSION)) != NULL)
    {
      unsigned char	*data;		// Value
      int		datalen;	// Length of value

      if (ippGetCount(attr) != 1)
      {
        testEndMessage(false, "got %u values, expected 1)", (unsigned)ippGetCount(attr));
      }
      else if ((data = ippGetOctetString(attr, 0, &datalen)) != NULL && datalen == 6)
      {
        unsigned exttag = (unsigned)(data[0] << 24) | (unsigned)(data[1] << 16) | (unsigned)(data[2] << 8) | data[3];

	if (exttag != 0x40000001)
	  testEndMessage(false, "got extension 0x%08x, expected 0x40000001", exttag);
	else if (data[4] != 'h' || data[5] != 'i')
	  testEndMessage(false, "got '%c%c', expected 'hi'", data[4], data[5]);
	else
	  testEnd(true);
      }
      else if (data == NULL)
      {
        testEndMessage(false, "no data");
      }
      else
      {
        testEndMessage(false, "got %u bytes of data, expected 6", (unsigned)datalen);
      }
    }
    else
    {
      testEnd(false);
    }

    // Attribute validation tests...
    testBegin("ippValidateAttribute(integer w/invalid name)");
    attr = ippAddInteger(request, IPP_TAG_OPERATION, IPP_TAG_INTEGER, "bad attr name", 0);
    if (attr)
    {
      testEndMessage(false, "Able to create integer attribute with bad name");
      status = 1;
    }
    else
    {
      testEnd(true);
    }

    testBegin("ippValidateAttribute(keyword)");
    attr = ippAddString(request, IPP_TAG_OPERATION, IPP_TAG_KEYWORD, "keyword-attr-1", /*lang*/NULL, "my-keyword");
    if (!attr)
    {
      testEndMessage(false, "Unable to create keyword attribute");
      status = 1;
    }
    else if (!ippValidateAttribute(attr))
    {
      testEndMessage(false, "%s", cupsGetErrorString());
      status = 1;
    }
    else
    {
      testEnd(true);
    }

    testBegin("ippValidateAttribute(keyword w/invalid keyword)");
    attr = ippAddString(request, IPP_TAG_OPERATION, IPP_TAG_KEYWORD, "keyword-attr-2", /*lang*/NULL, "my keyword");
    if (!attr)
    {
      testEndMessage(false, "Unable to create keyword attribute");
      status = 1;
    }
    else if (ippValidateAttribute(attr))
    {
      testEndMessage(false, "accepted bad keyword");
      status = 1;
    }
    else
    {
      testEnd(true);
    }

    testBegin("ippValidateAttribute(mimeMediaType)");
    attr = ippAddString(request, IPP_TAG_OPERATION, IPP_TAG_MIMETYPE, "mime-attr-1", /*lang*/NULL, "application/octet-stream");
    if (!attr)
    {
      testEndMessage(false, "Unable to create mimeMediaType attribute");
      status = 1;
    }
    else if (!ippValidateAttribute(attr))
    {
      testEndMessage(false, "%s", cupsGetErrorString());
      status = 1;
    }
    else
    {
      testEnd(true);
    }

    testBegin("ippValidateAttribute(mimeMediaType w/invalid mimeMediaType)");
    attr = ippAddString(request, IPP_TAG_OPERATION, IPP_TAG_MIMETYPE, "mime-attr-2", /*lang*/NULL, "my mime type");
    if (!attr)
    {
      testEndMessage(false, "Unable to create mimeMediaType attribute");
      status = 1;
    }
    else if (ippValidateAttribute(attr))
    {
      testEndMessage(false, "accepted bad mimeMediaType");
      status = 1;
    }
    else
    {
      testEnd(true);
    }

    testBegin("ippValidateAttribute(nameWithLanguage)");
    attr = ippAddString(request, IPP_TAG_OPERATION, IPP_TAG_NAMELANG, "name-attr-1", /*lang*/"en-US", "My Name");
    if (!attr)
    {
      testEndMessage(false, "Unable to create nameWithLanguage attribute");
      status = 1;
    }
    else if (!ippValidateAttribute(attr))
    {
      testEndMessage(false, "%s", cupsGetErrorString());
      status = 1;
    }
    else
    {
      testEnd(true);
    }

    testBegin("ippValidateAttribute(nameWithLanguage w/invalid name)");
    attr = ippAddString(request, IPP_TAG_OPERATION, IPP_TAG_NAMELANG, "name-attr-2", /*lang*/"en-US", "My Name\nLine 2");
    if (!attr)
    {
      testEndMessage(false, "Unable to create nameWithLanguage attribute");
      status = 1;
    }
    else if (ippValidateAttribute(attr))
    {
      testEndMessage(false, "accepted bad name");
      status = 1;
    }
    else
    {
      testEnd(true);
    }

    testBegin("ippValidateAttribute(nameWithLanguage w/invalid naturalLanguage)");
    attr = ippAddString(request, IPP_TAG_OPERATION, IPP_TAG_NAMELANG, "name-attr-3", /*lang*/"en\"\n*cupsFilter:", "My Name");
    if (!attr)
    {
      testEndMessage(false, "Unable to create nameWithLanguage attribute");
      status = 1;
    }
    else if (ippValidateAttribute(attr))
    {
      testEndMessage(false, "accepted bad naturalLanguage");
      status = 1;
    }
    else
    {
      testEnd(true);
    }

    testBegin("ippValidateAttribute(textWithLanguage)");
    attr = ippAddString(request, IPP_TAG_OPERATION, IPP_TAG_TEXTLANG, "text-attr-1", /*lang*/"en-US", "My Text\nLine 2");
    if (!attr)
    {
      testEndMessage(false, "Unable to create textWithLanguage attribute");
      status = 1;
    }
    else if (!ippValidateAttribute(attr))
    {
      testEndMessage(false, "%s", cupsGetErrorString());
      status = 1;
    }
    else
    {
      testEnd(true);
    }

    testBegin("ippValidateAttribute(textWithLanguage w/invalid text)");
    attr = ippAddString(request, IPP_TAG_OPERATION, IPP_TAG_TEXTLANG, "text-attr-2", /*lang*/"en-US", "My Text\nLine \002");
    if (!attr)
    {
      testEndMessage(false, "Unable to create textWithLanguage attribute");
      status = 1;
    }
    else if (ippValidateAttribute(attr))
    {
      testEndMessage(false, "accepted bad text");
      status = 1;
    }
    else
    {
      testEnd(true);
    }

    testBegin("ippValidateAttribute(textWithLanguage w/invalid naturalLanguage)");
    attr = ippAddString(request, IPP_TAG_OPERATION, IPP_TAG_TEXTLANG, "text-attr-3", /*lang*/"en\"\n*cupsFilter:", "My Text\nLine 2");
    if (!attr)
    {
      testEndMessage(false, "Unable to create textWithLanguage attribute");
      status = 1;
    }
    else if (ippValidateAttribute(attr))
    {
      testEndMessage(false, "accepted bad naturalLanguage");
      status = 1;
    }
    else
    {
      testEnd(true);
    }

    // Long name values are truncated to IPP_MAX_NAME - 1 bytes, UTF-8 ones at a character boundary...
    for (i = 0; i < 2; i ++)
    {
      const char *label = i ? "UTF-8" : "ASCII";	// Kind of value
      char	value[IPP_MAX_NAME + 32],	// Long name value
		expected[IPP_MAX_NAME];	// Expected (truncated) value
      const char *s;			// Value of the attribute

      if (i == 0)
      {
        // IPP_MAX_NAME + 31 ASCII characters...
        memset(value, 'a', sizeof(value) - 1);
        value[sizeof(value) - 1] = '\0';
        memset(expected, 'a', IPP_MAX_NAME - 1);
        expected[IPP_MAX_NAME - 1] = '\0';
      }
      else
      {
        // IPP_MAX_NAME - 6 ASCII characters and two emoji (4 bytes each): the limit falls inside the second
        // emoji, which is dropped as a whole...
        memset(value, 'a', IPP_MAX_NAME - 6);
        cupsCopyString(value + IPP_MAX_NAME - 6, "\360\237\230\200\360\237\230\200", sizeof(value) - IPP_MAX_NAME + 6);
        memset(expected, 'a', IPP_MAX_NAME - 6);
        cupsCopyString(expected + IPP_MAX_NAME - 6, "\360\237\230\200", sizeof(expected) - IPP_MAX_NAME + 6);
      }

      testBegin("ippAddStringf(long %s name)", label);
      if ((attr = ippAddStringf(request, IPP_TAG_OPERATION, IPP_TAG_NAME, "name-attr-4", /*lang*/NULL, "%s", value)) != NULL)
      {
        testEnd(true);
      }
      else
      {
        testEndMessage(false, "Unable to create name attribute");
        status = 1;
        break;
      }

      testBegin("ippValidateAttribute(long %s name)", label);
      if (ippValidateAttribute(attr))
      {
        testEnd(true);
      }
      else
      {
        testEndMessage(false, "%s", cupsGetErrorString());
        status = 1;
      }

      testBegin("ippGetString(long %s name)", label);
      if ((s = ippGetString(attr, 0, NULL)) != NULL && !strcmp(s, expected))
      {
        testEnd(true);
      }
      else
      {
        testEndMessage(false, "got %d bytes, expected %d", s ? (int)strlen(s) : -1, (int)strlen(expected));
        status = 1;
      }

      testBegin("ippSetStringf(long %s name)", label);
      if (ippSetStringf(request, &attr, 0, "%s", value))
      {
        testEnd(true);
      }
      else
      {
        testEndMessage(false, "%s", cupsGetErrorString());
        status = 1;
      }

      testBegin("ippGetString(long %s name after ippSetStringf)", label);
      if ((s = ippGetString(attr, 0, NULL)) != NULL && !strcmp(s, expected))
      {
        testEnd(true);
      }
      else
      {
        testEndMessage(false, "got %d bytes, expected %d", s ? (int)strlen(s) : -1, (int)strlen(expected));
        status = 1;
      }

      ippDeleteAttribute(request, attr);
    }

    ippDelete(request);

#ifdef DEBUG
    // Test that private option array is sorted...
    testBegin("_ippCheckOptions");
    if ((name = _ippCheckOptions()) == NULL)
    {
      testEnd(true);
    }
    else
    {
      testEndMessage(false, "\"%s\" out of order", name);
      status = 1;
    }
#endif // DEBUG

    // Test _ippFindOption() private API...
    testBegin("_ippFindOption(\"printer-type\")");
    if (_ippFindOption("printer-type"))
    {
      testEnd(true);
    }
    else
    {
      testEnd(false);
      status = 1;
    }

    // Test ippFile API...
    status |= test_file(/*color*/NULL);
    status |= test_file("blue");

    // Test ippDateToTime and ippTimeToDate
    testBegin("ippDateToTime(1970/01/02T00:00:00Z)");
    buffer[0]  = 1970 >> 8;		// Year MSB
    buffer[1]  = 1970 & 255;		// Year LSB
    buffer[2]  = 1;			// Month
    buffer[3]  = 2;			// Day
    buffer[4]  = 0;			// Hour
    buffer[5]  = 0;			// Minute
    buffer[6]  = 0;			// Second
    buffer[7]  = 0;			// Deci-second
    buffer[8]  = '+';			// Timezone +/-
    buffer[9]  = 0;			// Timezone hours
    buffer[10] = 0;			// Timezone minutes

    if ((tv = ippDateToTime(buffer)) == 86400)
    {
      testEnd(true);
    }
    else
    {
      testEndMessage(false, "got %ld, expected 86400", (long)tv);
      status = 1;
    }

    testBegin("ippTimeToDate(86400)");

    if ((dv = ippTimeToDate(86400)) != NULL && !memcmp(dv, buffer, 11))
    {
      testEnd(true);
    }
    else if (!dv)
    {
      testEndMessage(false, "got NULL");
      status = 1;
    }
    else
    {
      testEndMessage(false, "got %02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X, expected %02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X", dv[0], dv[1], dv[2], dv[3], dv[4], dv[5], dv[6], dv[7], dv[8], dv[9], dv[10], buffer[0], buffer[1], buffer[2], buffer[3], buffer[4], buffer[5], buffer[6], buffer[7], buffer[8], buffer[9], buffer[10]);
      status = 1;
    }
  }
  else
  {
    // Read/write IPP files...
    for (i = 1; i < (size_t)argc; i ++)
    {
      char	outname[1024];		// Output filename

      if (strlen(argv[i]) > 5 && !strcmp(argv[i] + strlen(argv[i]) - 5, ".test"))
      {
        // Read an ASCII IPP message...
        file    = ippFileNew(/*parent*/NULL, /*attr_cb*/NULL, /*error_cb*/NULL, /*cb_data*/NULL);
        request = ippNew();

        ippFileSetAttributes(file, request);
        ippFileOpen(file, argv[i], "r");
        ippFileRead(file, token_cb, true);
        ippFileDelete(file);
      }
      else if (strlen(argv[i]) > 4 && !strcmp(argv[i] + strlen(argv[i]) - 4, ".hex"))
      {
        // Read a hex-encoded IPP message...
	if ((fp = cupsFileOpen(argv[i], "r")) == NULL)
	{
	  printf("Unable to open \"%s\" - %s\n", argv[i], strerror(errno));
	  status = 1;
	  continue;
	}

	request = ippNew();
	while ((state = ippReadIO(fp, (ipp_io_cb_t)read_hex, 1, NULL, request)) == IPP_STATE_ATTRIBUTE);

	if (state != IPP_STATE_DATA)
	{
	  printf("Error reading IPP message from \"%s\": %s\n", argv[i], cupsGetErrorString());
	  status = 1;

	  ippDelete(request);
	  request = NULL;
	}

        cupsFileClose(fp);
      }
      else
      {
        // Read a raw (binary) IPP message...
	if ((fp = cupsFileOpen(argv[i], "r")) == NULL)
	{
	  printf("Unable to open \"%s\": %s\n", argv[i], strerror(errno));
	  status = 1;
	  continue;
	}

	request = ippNew();
	while ((state = ippReadIO(fp, (ipp_io_cb_t)cupsFileRead, 1, NULL, request)) == IPP_STATE_ATTRIBUTE);

	if (state != IPP_STATE_DATA)
	{
	  printf("Error reading IPP message from \"%s\": %s\n", argv[i], cupsGetErrorString());
	  status = 1;
	}

        cupsFileClose(fp);
      }

      if (request)
      {
        // Print message to stdout...
	printf("\n%s: %s\n", argv[i], ippValidateAttributes(request) ? "OK" : cupsGetErrorString());
	print_attributes(request, 4);

        // Write to FILENAME.out
        snprintf(outname, sizeof(outname), "%s.out", argv[i]);

        if ((fp = cupsFileOpen(outname, "w")) == NULL)
        {
          printf("Unable to create \"%s\": %s\n", outname, strerror(errno));
          status = 1;
        }
        else
        {
          ippSetState(request, IPP_STATE_IDLE);
          while ((state = ippWriteIO(fp, (ipp_io_cb_t)cupsFileWrite, 1, NULL, request)) == IPP_STATE_ATTRIBUTE);
          cupsFileClose(fp);

          if (state != IPP_STATE_DATA)
	  {
	    printf("Error writing IPP message to \"%s\": %s\n", outname, cupsGetErrorString());
	    status = 1;
	  }
        }

	ippDelete(request);
      }
    }
  }

  return (status);
}


//
// 'print_attributes()' - Print the attributes in a request...
//

void
print_attributes(ipp_t *ipp,		// I - IPP request
                 int   indent)		// I - Indentation
{
  ipp_tag_t		group;		// Current group
  ipp_attribute_t	*attr;		// Current attribute
  char                  buffer[2048];   // Value string


  for (group = IPP_TAG_ZERO, attr = ipp->attrs; attr; attr = attr->next)
  {
    if (!attr->name && indent == 4)
    {
      group = IPP_TAG_ZERO;
      testError("");
      continue;
    }

    if (group != attr->group_tag)
    {
      group = attr->group_tag;

      testError("\n%*s%s:", indent - 4, "", ippTagString(group));
    }

    ippAttributeString(attr, buffer, sizeof(buffer));

    testError("%*s%s (%s%s): %s", indent, "", attr->name ? attr->name : "(null)", attr->num_values > 1 ? "1setOf " : "", ippTagString(attr->value_tag), buffer);
  }
}


//
// 'read_cb()' - Read data from a buffer.
//

ssize_t					// O - Number of bytes read
read_cb(_ippdata_t   *data,		// I - Data
        ipp_uchar_t *buffer,		// O - Buffer to read
	size_t      bytes)		// I - Number of bytes to read
{
  size_t	count;			// Number of bytes


  // Copy bytes from the data buffer to the read buffer...
  if ((count = data->wsize - data->rpos) > bytes)
    count = bytes;

  memcpy(buffer, data->wbuffer + data->rpos, count);
  data->rpos += count;

  // Return the number of bytes read...
  return ((ssize_t)count);
}


//
// 'read_hex()' - Read a hex dump of an IPP request.
//

ssize_t					// O - Number of bytes read
read_hex(cups_file_t *fp,		// I - File to read from
         ipp_uchar_t *buffer,		// I - Buffer to read
         size_t      bytes)		// I - Number of bytes to read
{
  size_t	total = 0;		// Total bytes read
  static char	hex[256] = "";		// Line from file
  static char	*hexptr = NULL;		// Pointer in line


  while (total < bytes)
  {
    if (!hexptr || (_cups_isspace(hexptr[0]) && _cups_isspace(hexptr[1])))
    {
      if (!cupsFileGets(fp, hex, sizeof(hex)))
        break;

      hexptr = hex;
      while (_cups_isxdigit(*hexptr))
        hexptr ++;
      while (_cups_isspace(*hexptr))
        hexptr ++;

      if (!_cups_isxdigit(*hexptr))
      {
        hexptr = NULL;
        continue;
      }
    }

    *buffer++ = (ipp_uchar_t)((_cups_xdigit(hexptr[0]) << 4) | _cups_xdigit(hexptr[1]));
    hexptr += 2;
    total ++;
  }

  return (total == 0 ? -1 : (ssize_t)total);
}


//
// 'test_file()' - Test ippFile APIs.
//

int					// O - Status
test_file(const char *color)		// I - Media color or `NULL` for default
{
  int		status = 0;		// Status
  ipp_file_t	*file;			// IPP file
  ipp_t		*attrs;			// IPP attributes
  ipp_attribute_t *attr;		// Other attribute
  int		ivalue;			// Integer value
  const char	*svalue;		// String value


  testBegin("ippNew()");
  if ((attrs = ippNew()) != NULL)
  {
    testEndMessage(true, "%p", attrs);
  }
  else
  {
    testEnd(false);
    status = 1;
  }

  testBegin("ippFileNew()");
  if ((file = ippFileNew(/*parent*/NULL, /*attr_cb*/NULL, /*error_cb*/NULL, /*cb_data*/NULL)) != NULL)
  {
    testEnd(true);
  }
  else
  {
    testEnd(false);
    status = 1;
  }

  testBegin("ippFileSetAttributes()");
  if (ippFileSetAttributes(file, attrs))
  {
    testEnd(true);
  }
  else
  {
    testEnd(false);
    status = 1;
  }

  if (color)
  {
    testBegin("ippFileSetVar(\"color\", \"%s\")", color);
    testEnd(ippFileSetVar(file, "color", color));
  }
  else
  {
    color = "white";
  }

  testBegin("ippFileOpen(\"testipp.test\", \"r\")");
  if (ippFileOpen(file, "testipp.test", "r"))
  {
    testEnd(true);
  }
  else
  {
    testEnd(false);
    status = 1;
  }

  testBegin("ippFileRead(token_cb, true)");
  if (ippFileRead(file, token_cb, true))
  {
    testEnd(true);
  }
  else
  {
    testEnd(false);
    status = 1;
  }

  testBegin("ippFileGetAttribute(\"job-name\")");
  if ((attr = ippFileGetAttribute(file, "job-name", IPP_TAG_NAME)) == NULL)
  {
    testEndMessage(false, "missing");
    status = 1;
  }
  else if (strcmp(svalue = ippGetString(attr, 0, NULL), "Test Job"))
  {
    testEndMessage(false, "Got '%s', expected 'Test Job'", svalue);
    status = 1;
  }
  else if (ippGetCount(attr) != 1)
  {
    testEndMessage(false, "Got %d values, expected 1", (int)ippGetCount(attr));
    status = 1;
  }
  else if (ippGetGroupTag(attr) != IPP_TAG_OPERATION)
  {
    testEndMessage(false, "Got group %s, expected operation-attributes-tag", ippTagString(ippGetGroupTag(attr)));
    status = 1;
  }
  else
  {
    testEndMessage(true, "'%s'", svalue);
  }

  testBegin("ippFileGetAttribute(\"page-ranges\")");
  if ((attr = ippFileGetAttribute(file, "page-ranges", IPP_TAG_RANGE)) == NULL)
  {
    testEndMessage(false, "missing");
    status = 1;
  }
  else if (ippGetCount(attr) != 2)
  {
    testEndMessage(false, "Got %d values, expected 2", (int)ippGetCount(attr));
    status = 1;
  }
  else if (ippGetGroupTag(attr) != IPP_TAG_JOB)
  {
    testEndMessage(false, "Got group %s, expected job-attributes-tag", ippTagString(ippGetGroupTag(attr)));
    status = 1;
  }
  else
  {
    int	upper, lower;		// Range values

    if ((lower = ippGetRange(attr, 0, &upper)) != 1 || upper != 4)
    {
      testEndMessage(false, "Got %d-%d, expected 1-4", lower, upper);
      status = 1;
    }
    else if ((lower = ippGetRange(attr, 1, &upper)) != 11 || upper != 12)
    {
      testEndMessage(false, "Got %d-%d, expected 11-12", lower, upper);
      status = 1;
    }
    else
    {
      testEnd(true);
    }
  }

  testBegin("ippFileGetAttribute(\"media-col/media-color\")");
  if ((attr = ippFileGetAttribute(file, "media-col/media-color", IPP_TAG_KEYWORD)) == NULL)
  {
    testEndMessage(false, "missing");
    status = 1;
  }
  else if (ippGetCount(attr) != 1)
  {
    testEndMessage(false, "Got %d values, expected 1", (int)ippGetCount(attr));
    status = 1;
  }
  else if (strcmp(svalue = ippGetString(attr, 0, NULL), color))
  {
    testEndMessage(false, "Got '%s', expected '%s'", svalue, color);
    status = 1;
  }
  else
  {
    testEndMessage(true, "'%s'", svalue);
  }

  testBegin("ippFileGetAttribute(\"media-col/media-size/x-dimension\")");
  if ((attr = ippFileGetAttribute(file, "media-col/media-size/x-dimension", IPP_TAG_INTEGER)) == NULL)
  {
    testEndMessage(false, "missing");
    status = 1;
  }
  else if ((ivalue = ippGetInteger(attr, 0)) != 21000)
  {
    testEndMessage(false, "Got %d, expected 21000", ivalue);
    status = 1;
  }
  else if (ippGetCount(attr) != 1)
  {
    testEndMessage(false, "Got %d values, expected 1", (int)ippGetCount(attr));
    status = 1;
  }
  else
  {
    testEndMessage(true, "%d", ivalue);
  }

  testBegin("ippFileGetAttribute(\"if-defined-added\")");
  if ((attr = ippFileGetAttribute(file, "if-defined-added", IPP_TAG_INTEGER)) == NULL)
  {
    testEndMessage(false, "missing");
    status = 1;
  }
  else if ((ivalue = ippGetInteger(attr, 0)) != 21000)
  {
    testEndMessage(false, "Got %d, expected 21000", ivalue);
    status = 1;
  }
  else
  {
    testEndMessage(true, "%d", ivalue);
  }

  testBegin("ippFileGetAttribute(\"if-not-defined-added\")");
  if ((attr = ippFileGetAttribute(file, "if-not-defined-added", IPP_TAG_KEYWORD)) == NULL)
  {
    testEndMessage(false, "missing");
    status = 1;
  }
  else
  {
    testEndMessage(true, "'%s'", ippGetString(attr, 0, NULL));
  }

  testBegin("ippFileGetAttribute(\"if-defined-skipped\")");
  if ((attr = ippFileGetAttribute(file, "if-defined-skipped", IPP_TAG_ZERO)) != NULL)
  {
    testEndMessage(false, "unexpectedly present");
    status = 1;
  }
  else
  {
    testEnd(true);
  }

  testBegin("ippFileGetAttribute(\"if-not-defined-skipped\")");
  if ((attr = ippFileGetAttribute(file, "if-not-defined-skipped", IPP_TAG_ZERO)) != NULL)
  {
    testEndMessage(false, "unexpectedly present");
    status = 1;
  }
  else
  {
    testEnd(true);
  }

  testBegin("ippFileGetAttributes()");
  if (ippFileGetAttributes(file) == attrs)
  {
    testEndMessage(true, "%p", attrs);
  }
  else if (ippFileGetAttributes(file))
  {
    testEndMessage(false, "Got %p, expected %p", ippFileGetAttributes(file), attrs);
    status = 1;
  }
  else
  {
    testEnd(false);
    status = 1;
  }

  ippFileDelete(file);
  ippDelete(attrs);

  return (status);
}


//
// 'token_cb()' - Token callback for ASCII IPP data file parser.
//

bool					// O - `true` on success, `false` on failure
token_cb(ipp_file_t *f,			// I - IPP file data
         void       *user_data,		// I - User data pointer
         const char *token)		// I - Token string
{
  (void)user_data;

  if (strcasecmp(token, "TEST"))
  {
    fprintf(stderr, "Unknown directive '%s' on line %d of '%s'.\n", token, ippFileGetLineNumber(f), ippFileGetFilename(f));
    return (false);
  }

  return (true);
}


//
// 'write_cb()' - Write data into a buffer.
//

ssize_t					// O - Number of bytes written
write_cb(_ippdata_t   *data,		// I - Data
         ipp_uchar_t *buffer,		// I - Buffer to write
	 size_t      bytes)		// I - Number of bytes to write
{
  size_t	count;			// Number of bytes


  // Loop until all bytes are written...
  if ((count = data->wsize - data->wused) > bytes)
    count = bytes;

  memcpy(data->wbuffer + data->wused, buffer, count);
  data->wused += count;

  // Return the number of bytes written...
  return ((ssize_t)count);
}
