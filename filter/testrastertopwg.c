//
// rastertopwg unit test program for CUPS.
//
// Copyright © 2026 by OpenPrinting.
//
// Licensed under Apache License v2.0.  See the file "LICENSE" for more
// information.
//

#include <cups/cups-private.h>
#include <cups/raster.h>
#include <cups/test-internal.h>


//
// Constants...
//

#define TEST_WIDTH	612		// Page width in pixels (US Letter @ 72dpi)
#define TEST_HEIGHT	792		// Page height in pixels


//
// Local types...
//

typedef struct _test_back_s		// Back side test data
{
  const char	*back_side;		// cupsBackSide value
  unsigned	tumble;			// Tumble value
  int		cross_feed,		// Expected CrossFeedTransform value
		feed;			// Expected FeedTransform value
} _test_back_t;


//
// Local functions...
//

static bool	read_page(cups_raster_t *ras, int cross_feed, int feed);
static bool	write_ppd(char *filename, size_t filesize, const char *back_side);
static bool	write_raster(char *filename, size_t filesize, unsigned tumble);


//
// 'main()' - Test the back side transforms from the rastertopwg filter.
//

int					// O - Exit status
main(void)
{
  size_t	i;			// Looping var
  char		ppdfile[1024],		// PPD filename
		rasfile[1024],		// Raster filename
		command[3072];		// Filter command
  FILE		*fp;			// Pipe from filter
  cups_raster_t	*ras;			// Raster stream from filter
  bool		pass;			// Did the test pass?
  static const _test_back_t tests[] =	// Back side values, see PWG 5102.4 table 9
  {
    { "Normal",       0,  1,  1 },
    { "Normal",       1,  1,  1 },
    { "Flipped",      0,  1, -1 },
    { "Flipped",      1, -1,  1 },
    { "ManualTumble", 0,  1,  1 },
    { "ManualTumble", 1, -1, -1 },
    { "Rotated",      0, -1, -1 },
    { "Rotated",      1,  1,  1 },
    { "Unsupported",  0,  1,  1 },
    { "Unsupported",  1,  1,  1 }
  };


  for (i = 0; i < (sizeof(tests) / sizeof(tests[0])); i ++)
  {
    testBegin("rastertopwg(cupsBackSide=%s, Tumble=%u)", tests[i].back_side, tests[i].tumble);

    if (!write_ppd(ppdfile, sizeof(ppdfile), tests[i].back_side))
    {
      testEndMessage(false, "unable to create PPD file: %s", strerror(errno));
      continue;
    }

    if (!write_raster(rasfile, sizeof(rasfile), tests[i].tumble))
    {
      testEndMessage(false, "unable to create raster file: %s", strerror(errno));
      unlink(ppdfile);
      continue;
    }

    snprintf(command, sizeof(command), "PPD='%s' FINAL_CONTENT_TYPE=image/pwg-raster ./rastertopwg-static 1 user title 1 '' '%s' 2>/dev/null", ppdfile, rasfile);

    if ((fp = popen(command, "r")) == NULL)
    {
      testEndMessage(false, "unable to run filter: %s", strerror(errno));
    }
    else
    {
      ras  = cupsRasterOpen(fileno(fp), CUPS_RASTER_READ);
      pass = ras && read_page(ras, 1, 1) && read_page(ras, tests[i].cross_feed, tests[i].feed);

      cupsRasterClose(ras);

      if (pclose(fp) && pass)
      {
        testError("filter failed");
        pass = false;
      }

      testEnd(pass);
    }

    unlink(ppdfile);
    unlink(rasfile);
  }

  return (testsPassed ? 0 : 1);
}


//
// 'read_page()' - Read a page and compare the transform values.
//

static bool				// O - `true` on success, `false` on failure
read_page(cups_raster_t *ras,		// I - Raster stream
          int           cross_feed,	// I - Expected CrossFeedTransform value
          int           feed)		// I - Expected FeedTransform value
{
  unsigned		y;		// Current line
  cups_page_header2_t	header;		// Page header
  unsigned char		line[TEST_WIDTH];
					// Line from page
  int			actual_cross_feed,
					// Actual CrossFeedTransform value
			actual_feed;	// Actual FeedTransform value


  if (!cupsRasterReadHeader2(ras, &header))
  {
    testError("unable to read page header");
    return (false);
  }

  if (header.cupsWidth != TEST_WIDTH || header.cupsHeight != TEST_HEIGHT || header.cupsBytesPerLine != TEST_WIDTH)
  {
    testError("got %ux%u page, expected %ux%u", header.cupsWidth, header.cupsHeight, TEST_WIDTH, TEST_HEIGHT);
    return (false);
  }

  for (y = 0; y < TEST_HEIGHT; y ++)
  {
    if (cupsRasterReadPixels(ras, line, sizeof(line)) != sizeof(line))
    {
      testError("unable to read line %u", y);
      return (false);
    }
  }

  actual_cross_feed = (int)header.cupsInteger[CUPS_RASTER_PWG_CrossFeedTransform];
  actual_feed       = (int)header.cupsInteger[CUPS_RASTER_PWG_FeedTransform];

  if (actual_cross_feed != cross_feed || actual_feed != feed)
  {
    testError("got transform %d,%d, expected %d,%d", actual_cross_feed, actual_feed, cross_feed, feed);
    return (false);
  }

  return (true);
}


//
// 'write_ppd()' - Write a temporary PPD file with a cupsBackSide value.
//

static bool				// O - `true` on success, `false` on failure
write_ppd(char       *filename,		// I - Filename buffer
          size_t     filesize,		// I - Size of filename buffer
          const char *back_side)	// I - cupsBackSide value
{
  cups_file_t	*fp;			// PPD file


  if ((fp = cupsCreateTempFile("testpwg", ".ppd", filename, filesize)) == NULL)
    return (false);

  cupsFilePrintf(fp, "*PPD-Adobe: \"4.3\"\n*cupsBackSide: %s\n", back_side);

  return (cupsFileClose(fp) == 0);
}


//
// 'write_raster()' - Write a temporary two page duplex raster file.
//

static bool				// O - `true` on success, `false` on failure
write_raster(char     *filename,	// I - Filename buffer
             size_t   filesize,		// I - Size of filename buffer
             unsigned tumble)		// I - Tumble value
{
  int			fd;		// Raster file
  cups_raster_t		*ras;		// Raster stream
  cups_page_header2_t	header;		// Page header
  unsigned char		line[TEST_WIDTH];
					// Blank line
  unsigned		page,		// Current page
			y;		// Current line
  bool			ret = true;	// Return value


  if ((fd = cupsCreateTempFd("testpwg", ".ras", filename, filesize)) < 0)
    return (false);

  memset(line, 0, sizeof(line));
  memset(&header, 0, sizeof(header));

  header.Duplex             = 1;
  header.Tumble             = tumble;
  header.HWResolution[0]    = 72;
  header.HWResolution[1]    = 72;
  header.PageSize[0]        = TEST_WIDTH;
  header.PageSize[1]        = TEST_HEIGHT;
  header.cupsPageSize[0]    = TEST_WIDTH;
  header.cupsPageSize[1]    = TEST_HEIGHT;
  header.cupsImagingBBox[2] = TEST_WIDTH;
  header.cupsImagingBBox[3] = TEST_HEIGHT;
  header.cupsWidth          = TEST_WIDTH;
  header.cupsHeight         = TEST_HEIGHT;
  header.cupsBitsPerColor   = 8;
  header.cupsBitsPerPixel   = 8;
  header.cupsBytesPerLine   = header.cupsWidth;
  header.cupsColorOrder     = CUPS_ORDER_CHUNKED;
  header.cupsColorSpace     = CUPS_CSPACE_K;
  header.cupsNumColors      = 1;

  if ((ras = cupsRasterOpen(fd, CUPS_RASTER_WRITE)) == NULL)
    ret = false;

  for (page = 0; ret && page < 2; page ++)
  {
    ret = cupsRasterWriteHeader2(ras, &header) != 0;

    for (y = 0; ret && y < header.cupsHeight; y ++)
      ret = cupsRasterWritePixels(ras, line, header.cupsBytesPerLine) != 0;
  }

  cupsRasterClose(ras);
  close(fd);

  if (!ret)
    unlink(filename);

  return (ret);
}
