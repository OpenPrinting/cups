/*
 * IPP variable expansion test program for CUPS.
 *
 * Licensed under Apache License v2.0.  See the file "LICENSE" for more
 * information.
 */

/*
 * Include necessary headers...
 */

#include "file.h"
#include "string-private.h"
#include "ipp-private.h"
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#  include <io.h>
#else
#  include <unistd.h>
#endif /* _WIN32 */


/*
 * Local globals...
 */

static char	failure[256];		/* Failure description */


/*
 * Local functions...
 */

static int	control_bare_name(void);
static int	control_closed_255_byte_brace(void);
static int	control_closed_brace(void);
static int	control_dollar_escape(void);
static int	control_env_bracket(void);
static int	control_plain_text(void);
static int	long_brace_name(void);
static int	long_env_and_bare_name(void);
static int	null_attr_cb(_ipp_file_t *f, void *user_data, const char *attr);
static int	null_error_cb(_ipp_file_t *f, void *user_data, const char *error);
static int	null_token_cb(_ipp_file_t *f, _ipp_vars_t *v, void *user_data,
		              const char *token);
static int	oob_unterminated_brace_at_buffer_end(void);
static int	oob_unterminated_brace_define_token(void);
static int	oob_unterminated_brace_defined_name_at_buffer_end(void);
static int	oob_unterminated_brace_name_at_buffer_end(void);
static int	oob_unterminated_brace_reads_adjacent_member(void);
static int	record_failure(const char *expected, const char *got);


/*
 * 'main()' - Main entry.
 */

int					/* O - Exit status */
main(void)
{
  int		i,			/* Looping var */
		status = 0;		/* Exit status */
  static const struct			/* Test */
  {
    const char	*name;			/* Test name */
    int		(*run)(void);		/* Test function */
  } tests[] =				/* Tests */
  {
    { "plain text (control)", control_plain_text },
    { "closed \"${name}\" (control)", control_closed_brace },
    { "closed 255-byte \"${name}tail\" (control)",
      control_closed_255_byte_brace },
    { "\"$$\" escape (control)", control_dollar_escape },
    { "bare \"$name\" (control)", control_bare_name },
    { "\"$ENV[name]\" (control)", control_env_bracket },
    { "unterminated \"${\" at the end of a stack buffer "
      "(out of bounds read)", oob_unterminated_brace_at_buffer_end },
    { "unterminated undefined \"${name\" at the end of a stack buffer "
      "(out of bounds read)", oob_unterminated_brace_name_at_buffer_end },
    { "unterminated defined \"${name\" at the end of a stack buffer "
      "(out of bounds read)",
      oob_unterminated_brace_defined_name_at_buffer_end },
    { "unterminated \"${\" must not copy adjacent memory",
      oob_unterminated_brace_reads_adjacent_member },
    { "long \"${name}\" closed and unterminated names (>255 bytes)",
      long_brace_name },
    { "long \"$ENV[name]\" and bare \"$name\" names (>=255 bytes)",
      long_env_and_bare_name },
    { "unterminated \"${\" at the end of a 1023-byte DEFINE token "
      "(out of bounds read)", oob_unterminated_brace_define_token }
  };


  for (i = 0; i < (int)(sizeof(tests) / sizeof(tests[0])); i ++)
  {
    if ((*tests[i].run)())
    {
      printf("%s: FAIL (%s)\n", tests[i].name, failure);
      status ++;
    }
    else
      printf("%s: PASS\n", tests[i].name);

    fflush(stdout);
  }

  printf("%d tests, %d failures.\n", (int)(sizeof(tests) / sizeof(tests[0])),
         status);

  return (status);
}


/*
 * 'control_plain_text()' - Text without "$" is copied verbatim.
 */

static int				/* O - 0 on success, 1 on failure */
control_plain_text(void)
{
  _ipp_vars_t	v;			/* IPP variables */
  char		dst[64];		/* Destination buffer */


  _ippVarsInit(&v, NULL, NULL, NULL);

  _ippVarsExpand(&v, dst, "Hello, world", sizeof(dst));
  if (strcmp(dst, "Hello, world") != 0)
  {
    _ippVarsDeinit(&v);
    return (record_failure("Hello, world", dst));
  }

  _ippVarsExpand(&v, dst, "", sizeof(dst));
  if (strcmp(dst, "") != 0)
  {
    _ippVarsDeinit(&v);
    return (record_failure("", dst));
  }

  dst[0] = 'Z';
  _ippVarsExpand(&v, dst, "Hello", 1);
  _ippVarsDeinit(&v);

  if (dst[0] != '\0')
    return (record_failure("", dst));

  return (0);
}


/*
 * 'control_closed_brace()' - A closed "${name}" is substituted and the text
 *                            after the closing bracket is kept.
 */

static int				/* O - 0 on success, 1 on failure */
control_closed_brace(void)
{
  _ipp_vars_t	v;			/* IPP variables */
  char		dst[64];		/* Destination buffer */


  _ippVarsInit(&v, NULL, NULL, NULL);
  _ippVarsSet(&v, "name", "VALUE");

  _ippVarsExpand(&v, dst, "A${name}B", sizeof(dst));

  if (strcmp(dst, "AVALUEB") != 0)
  {
    _ippVarsDeinit(&v);
    return (record_failure("AVALUEB", dst));
  }

  _ippVarsExpand(&v, dst, "${}x", sizeof(dst));
  _ippVarsDeinit(&v);

  if (strcmp(dst, "x") != 0)
    return (record_failure("x", dst));

  return (0);
}


/*
 * 'control_closed_255_byte_brace()' - A closed 255-byte "${name}tail"
 *                                     substitutes the variable and consumes
 *                                     the closing brace without leaking "}".
 */

static int				/* O - 0 on success, 1 on failure */
control_closed_255_byte_brace(void)
{
  _ipp_vars_t	v;			/* IPP variables */
  char		name[256],		/* 255-byte variable name */
		src[264],		/* "${" + 255 'A's + "}tail" */
		dst[64];		/* Destination buffer */


  memset(name, 'A', 255);
  name[255] = '\0';

  src[0] = '$';
  src[1] = '{';
  memcpy(src + 2, name, 255);
  memcpy(src + 257, "}tail", 6);

  _ippVarsInit(&v, NULL, NULL, NULL);
  _ippVarsSet(&v, name, "LONGVAL");

  _ippVarsExpand(&v, dst, src, sizeof(dst));
  _ippVarsDeinit(&v);

  if (strcmp(dst, "LONGVALtail") != 0)
    return (record_failure("LONGVALtail", dst));

  return (0);
}


/*
 * 'control_dollar_escape()' - "$$" produces a literal "$".
 */

static int				/* O - 0 on success, 1 on failure */
control_dollar_escape(void)
{
  _ipp_vars_t	v;			/* IPP variables */
  char		dst[64];		/* Destination buffer */


  _ippVarsInit(&v, NULL, NULL, NULL);

  _ippVarsExpand(&v, dst, "$$", sizeof(dst));
  if (strcmp(dst, "$") != 0)
  {
    _ippVarsDeinit(&v);
    return (record_failure("$", dst));
  }

  _ippVarsExpand(&v, dst, "$$x", sizeof(dst));
  _ippVarsDeinit(&v);

  if (strcmp(dst, "$x") != 0)
    return (record_failure("$x", dst));

  return (0);
}


/*
 * 'control_bare_name()' - "$name" is substituted and an unterminated or empty
 *                         reference stops at the end of the source string.
 */

static int				/* O - 0 on success, 1 on failure */
control_bare_name(void)
{
  _ipp_vars_t	v;			/* IPP variables */
  char		src[2],			/* Bare "$" + terminator */
		dst[64];		/* Destination buffer */


  _ippVarsInit(&v, NULL, NULL, NULL);
  _ippVarsSet(&v, "name", "VALUE");

  _ippVarsExpand(&v, dst, "$name/$name", sizeof(dst));

  if (strcmp(dst, "VALUE/VALUE") != 0)
  {
    _ippVarsDeinit(&v);
    return (record_failure("VALUE/VALUE", dst));
  }

  _ippVarsExpand(&v, dst, "x$name", sizeof(dst));

  if (strcmp(dst, "xVALUE") != 0)
  {
    _ippVarsDeinit(&v);
    return (record_failure("xVALUE", dst));
  }

  memcpy(src, "$", sizeof(src));
  _ippVarsExpand(&v, dst, src, sizeof(dst));
  _ippVarsDeinit(&v);

  if (strcmp(dst, "") != 0)
    return (record_failure("", dst));

  return (0);
}


/*
 * 'control_env_bracket()' - "$ENV[name]" is substituted and an unterminated
 *                           reference stops at the end of the source string.
 */

static int				/* O - 0 on success, 1 on failure */
control_env_bracket(void)
{
  _ipp_vars_t	v;			/* IPP variables */
  char		src[6],			/* "$ENV[" + terminator */
		dst[64];		/* Destination buffer */


#ifdef _WIN32
  _putenv("IPPVARS_TEST_ENV=ENVVALUE");
#else
  setenv("IPPVARS_TEST_ENV", "ENVVALUE", 1);
#endif /* _WIN32 */

  _ippVarsInit(&v, NULL, NULL, NULL);

  _ippVarsExpand(&v, dst, "A$ENV[IPPVARS_TEST_ENV]B", sizeof(dst));

  if (strcmp(dst, "AENVVALUEB") != 0)
  {
    _ippVarsDeinit(&v);
#ifdef _WIN32
    _putenv("IPPVARS_TEST_ENV=");
#else
    unsetenv("IPPVARS_TEST_ENV");
#endif /* _WIN32 */
    return (record_failure("AENVVALUEB", dst));
  }

  _ippVarsExpand(&v, dst, "A$ENV[IPPVARS_TEST_ENV", sizeof(dst));

  if (strcmp(dst, "AENVVALUE") != 0)
  {
    _ippVarsDeinit(&v);
#ifdef _WIN32
    _putenv("IPPVARS_TEST_ENV=");
#else
    unsetenv("IPPVARS_TEST_ENV");
#endif /* _WIN32 */
    return (record_failure("AENVVALUE", dst));
  }

  memcpy(src, "$ENV[", sizeof(src));
  _ippVarsExpand(&v, dst, src, sizeof(dst));
  _ippVarsDeinit(&v);

#ifdef _WIN32
  _putenv("IPPVARS_TEST_ENV=");
#else
  unsetenv("IPPVARS_TEST_ENV");
#endif /* _WIN32 */

  if (strcmp(dst, "") != 0)
    return (record_failure("", dst));

  return (0);
}


/*
 * 'oob_unterminated_brace_at_buffer_end()' - An unterminated "${" whose
 *                                            terminator is the last byte of
 *                                            its buffer expands to nothing.
 *
 * Note: Prior to the fix in cups/ipp-vars.c the source pointer was advanced
 * one byte past the terminator, so the expansion loop at cups/ipp-vars.c:60
 * read the byte after the buffer.
 */

static int				/* O - 0 on success, 1 on failure */
oob_unterminated_brace_at_buffer_end(void)
{
  _ipp_vars_t	v;			/* IPP variables */
  char		src[3],			/* Source string, "${" + terminator */
		dst[64];		/* Destination buffer */


  memcpy(src, "${", sizeof(src));

  _ippVarsInit(&v, NULL, NULL, NULL);

  _ippVarsExpand(&v, dst, src, sizeof(dst));
  _ippVarsDeinit(&v);

  if (strcmp(dst, "") != 0)
    return (record_failure("", dst));

  return (0);
}


/*
 * 'oob_unterminated_brace_name_at_buffer_end()' - Same as above with an
 *    undefined variable name between "${" and the terminator.
 */

static int				/* O - 0 on success, 1 on failure */
oob_unterminated_brace_name_at_buffer_end(void)
{
  _ipp_vars_t	v;			/* IPP variables */
  char		src[7],			/* Source string, "${AAAA" + terminator */
		dst[64];		/* Destination buffer */


  memcpy(src, "${AAAA", sizeof(src));

  _ippVarsInit(&v, NULL, NULL, NULL);
  _ippVarsSet(&v, "name", "VALUE");

  _ippVarsExpand(&v, dst, src, sizeof(dst));
  _ippVarsDeinit(&v);

  if (strcmp(dst, "") != 0)
    return (record_failure("", dst));

  return (0);
}


/*
 * 'oob_unterminated_brace_defined_name_at_buffer_end()' - An unterminated
 *    "${name" whose name is defined expands to its value and stops at the
 *    terminator without reading past the buffer.
 */

static int				/* O - 0 on success, 1 on failure */
oob_unterminated_brace_defined_name_at_buffer_end(void)
{
  _ipp_vars_t	v;			/* IPP variables */
  char		src[7],			/* Source string, "${name" + terminator */
		dst[64];		/* Destination buffer */


  memcpy(src, "${name", sizeof(src));

  _ippVarsInit(&v, NULL, NULL, NULL);
  _ippVarsSet(&v, "name", "VALUE");

  _ippVarsExpand(&v, dst, src, sizeof(dst));
  _ippVarsDeinit(&v);

  if (strcmp(dst, "VALUE") != 0)
    return (record_failure("VALUE", dst));

  return (0);
}


/*
 * 'oob_unterminated_brace_reads_adjacent_member()' - An unterminated "${"
 *    must not copy the bytes that follow its terminator.  The byte after the
 *    terminator and a second array directly behind it hold non-zero data;
 *    with the old advance the expansion copied both into the destination.
 */

static int				/* O - 0 on success, 1 on failure */
oob_unterminated_brace_reads_adjacent_member(void)
{
  _ipp_vars_t	v;			/* IPP variables */
  struct
  {
    char	first[4],		/* Source string, "${" + terminator + 'Q' */
		second[18];		/* Adjacent member holding a sentinel */
  } src;				/* Two adjacent character arrays */
  char		dst[64];		/* Destination buffer */


  memset(&src, 0, sizeof(src));
  memcpy(src.first, "${", 2);
  src.first[3] = 'Q';
  memcpy(src.second, "ADJACENT-SENTINEL", 17);

  _ippVarsInit(&v, NULL, NULL, NULL);

  _ippVarsExpand(&v, dst, src.first, sizeof(dst));
  _ippVarsDeinit(&v);

  if (strcmp(dst, "") != 0)
    return (record_failure("", dst));

  return (0);
}


/*
 * 'long_brace_name()' - A "${name}" longer than 255 bytes truncates the
 *    lookup key to 255 bytes and skips the remaining name bytes up to the
 *    closing brace (consuming "}") or the NUL terminator, matching master
 *    commit 051f63d5.
 */

static int				/* O - 0 on success, 1 on failure */
long_brace_name(void)
{
  _ipp_vars_t	v;			/* IPP variables */
  char		name[256],		/* 255-byte defined variable name */
		src[312],		/* Source buffer */
		dst[512];		/* Destination buffer */


  memset(name, 'A', 255);
  name[255] = '\0';

  _ippVarsInit(&v, NULL, NULL, NULL);
  _ippVarsSet(&v, name, "LONGVAL");

  /* Closed 300-byte defined name: "${<300 A's>}tail" -> "LONGVALtail" */
  src[0] = '$';
  src[1] = '{';
  memset(src + 2, 'A', 300);
  memcpy(src + 302, "}tail", 6);
  _ippVarsExpand(&v, dst, src, sizeof(dst));
  if (strcmp(dst, "LONGVALtail") != 0)
  {
    _ippVarsDeinit(&v);
    return (record_failure("LONGVALtail", dst));
  }

  /* Closed 300-byte undefined name: "${<300 B's>}tail" -> "tail" */
  src[0] = '$';
  src[1] = '{';
  memset(src + 2, 'B', 300);
  memcpy(src + 302, "}tail", 6);
  _ippVarsExpand(&v, dst, src, sizeof(dst));
  if (strcmp(dst, "tail") != 0)
  {
    _ippVarsDeinit(&v);
    return (record_failure("tail", dst));
  }

  /* Unterminated 300-byte defined name: "${<300 A's>" -> "LONGVAL" */
  src[0] = '$';
  src[1] = '{';
  memset(src + 2, 'A', 300);
  src[302] = '\0';
  _ippVarsExpand(&v, dst, src, sizeof(dst));
  if (strcmp(dst, "LONGVAL") != 0)
  {
    _ippVarsDeinit(&v);
    return (record_failure("LONGVAL", dst));
  }

  /* Unterminated 300-byte undefined name: "${<300 B's>" -> "" */
  src[0] = '$';
  src[1] = '{';
  memset(src + 2, 'B', 300);
  src[302] = '\0';
  _ippVarsExpand(&v, dst, src, sizeof(dst));
  _ippVarsDeinit(&v);

  if (strcmp(dst, "") != 0)
    return (record_failure("", dst));

  return (0);
}


/*
 * 'long_env_and_bare_name()' - Verify direct-scan semantics for 255-byte and
 *    >255-byte "$ENV[name]" and bare "$name" references (matching 051f63d5).
 */

static int				/* O - 0 on success, 1 on failure */
long_env_and_bare_name(void)
{
  _ipp_vars_t	v;			/* IPP variables */
  char		envname[256],		/* 255-byte env variable name */
		varname[256],		/* 255-byte file variable name */
		src[320],		/* Source buffer */
		dst[512];		/* Destination buffer */
#ifdef _WIN32
  char		envbuf[280];		/* _putenv buffer */
#endif /* _WIN32 */


  memcpy(envname, "IPPVARS_LONG_", 13);
  memset(envname + 13, 'E', 242);
  envname[255] = '\0';

  memset(varname, 'A', 255);
  varname[255] = '\0';

#ifdef _WIN32
  snprintf(envbuf, sizeof(envbuf), "%s=LONGENV", envname);
  _putenv(envbuf);
#else
  setenv(envname, "LONGENV", 1);
#endif /* _WIN32 */

  _ippVarsInit(&v, NULL, NULL, NULL);
  _ippVarsSet(&v, varname, "LONGVAL");

  /* Closed 255-byte "$ENV[<255 chars>]tail" -> "LONGENVtail" (no stray ']') */
  memcpy(src, "$ENV[", 5);
  memcpy(src + 5, envname, 255);
  memcpy(src + 260, "]tail", 6);
  _ippVarsExpand(&v, dst, src, sizeof(dst));
  if (strcmp(dst, "LONGENVtail") != 0)
  {
    _ippVarsDeinit(&v);
#ifdef _WIN32
    snprintf(envbuf, sizeof(envbuf), "%s=", envname);
    _putenv(envbuf);
#else
    unsetenv(envname);
#endif /* _WIN32 */
    return (record_failure("LONGENVtail", dst));
  }

  /* Closed 300-byte "$ENV[<255 chars><45 Z's>]tail" -> "LONGENVtail" */
  memcpy(src, "$ENV[", 5);
  memcpy(src + 5, envname, 255);
  memset(src + 260, 'Z', 45);
  memcpy(src + 305, "]tail", 6);
  _ippVarsExpand(&v, dst, src, sizeof(dst));
  if (strcmp(dst, "LONGENVtail") != 0)
  {
    _ippVarsDeinit(&v);
#ifdef _WIN32
    snprintf(envbuf, sizeof(envbuf), "%s=", envname);
    _putenv(envbuf);
#else
    unsetenv(envname);
#endif /* _WIN32 */
    return (record_failure("LONGENVtail", dst));
  }

  /* Unterminated 300-byte "$ENV[<255 chars><45 Z's>" -> "LONGENV" */
  memcpy(src, "$ENV[", 5);
  memcpy(src + 5, envname, 255);
  memset(src + 260, 'Z', 45);
  src[305] = '\0';
  _ippVarsExpand(&v, dst, src, sizeof(dst));
  if (strcmp(dst, "LONGENV") != 0)
  {
    _ippVarsDeinit(&v);
#ifdef _WIN32
    snprintf(envbuf, sizeof(envbuf), "%s=", envname);
    _putenv(envbuf);
#else
    unsetenv(envname);
#endif /* _WIN32 */
    return (record_failure("LONGENV", dst));
  }

#ifdef _WIN32
  snprintf(envbuf, sizeof(envbuf), "%s=", envname);
  _putenv(envbuf);
#else
  unsetenv(envname);
#endif /* _WIN32 */

  /* 300-byte bare "$<300 A's>/tail" -> "LONGVAL/tail" */
  src[0] = '$';
  memset(src + 1, 'A', 300);
  memcpy(src + 301, "/tail", 6);
  _ippVarsExpand(&v, dst, src, sizeof(dst));
  _ippVarsDeinit(&v);

  if (strcmp(dst, "LONGVAL/tail") != 0)
    return (record_failure("LONGVAL/tail", dst));

  return (0);
}


/*
 * 'oob_unterminated_brace_define_token()' - The shipped caller in
 *    cups/ipp-file.c (_ippFileParse) reads a DEFINE value token into a
 *    1024-byte buffer and expands it.  A 1023-byte quoted token ending in
 *    "${" puts the terminator on the last byte of that buffer, which is the
 *    form an attacker-supplied IPP data file can produce.
 */

static int				/* O - 0 on success, 1 on failure */
oob_unterminated_brace_define_token(void)
{
  _ipp_vars_t	v;			/* IPP variables */
  cups_file_t	*fp;			/* Test file */
  ipp_t		*attrs;			/* Attributes from the test file */
  char		line[1042],		/* "DEFINE leak \"" + 1021 'A's + "${\"" */
		expected[1022];		/* Expected value of the "leak" variable */
  const char	*value;			/* Value of the "leak" variable */
  size_t	i;			/* Looping var */


  memcpy(line, "DEFINE leak \"", 13);
  for (i = 0; i < 1021; i ++)
    line[13 + i] = 'A';
  memcpy(line + 13 + 1021, "${\"\n", 5);

  memset(expected, 'A', 1021);
  expected[1021] = '\0';

  if ((fp = cupsFileOpen("testippvars.ipp", "w")) == NULL)
  {
    snprintf(failure, sizeof(failure), "unable to create testippvars.ipp");
    return (1);
  }

  cupsFilePuts(fp, line);
  cupsFileClose(fp);

  _ippVarsInit(&v, null_attr_cb, null_error_cb, null_token_cb);

  attrs = _ippFileParse(&v, "testippvars.ipp", NULL);
  if (attrs)
    ippDelete(attrs);

  value = cupsGetOption("leak", v.num_vars, v.vars);

#ifdef _WIN32
  _unlink("testippvars.ipp");
#else
  unlink("testippvars.ipp");
#endif /* _WIN32 */

  if (!value)
  {
    _ippVarsDeinit(&v);
    snprintf(failure, sizeof(failure), "\"leak\" was not defined");
    return (1);
  }

  if (strcmp(value, expected) != 0)
  {
    record_failure("1021 'A's", value);
    _ippVarsDeinit(&v);
    return (1);
  }

  _ippVarsDeinit(&v);

  return (0);
}


/*
 * 'record_failure()' - Record the expected and actual strings for a failed test.
 */

static int				/* O - 1 (failure) */
record_failure(const char *expected,	/* I - Expected string */
               const char *got)		/* I - Actual string */
{
  snprintf(failure, sizeof(failure), "expected \"%s\", got len=%zu \"%.*s\"",
           expected, strlen(got), 64, got);

  return (1);
}


/*
 * 'null_attr_cb()' - Ignore attribute callbacks.
 */

static int				/* O - 1 to continue */
null_attr_cb(_ipp_file_t *f,		/* I - IPP data file */
             void        *user_data,	/* I - User data (unused) */
             const char  *attr)		/* I - Attribute (unused) */
{
  (void)f;
  (void)user_data;
  (void)attr;

  return (1);
}


/*
 * 'null_error_cb()' - Ignore error callbacks.
 */

static int				/* O - 0 to continue */
null_error_cb(_ipp_file_t *f,		/* I - IPP data file */
              void        *user_data,	/* I - User data (unused) */
              const char  *error)	/* I - Error message (unused) */
{
  (void)f;
  (void)user_data;
  (void)error;

  return (0);
}


/*
 * 'null_token_cb()' - Ignore token callbacks.
 */

static int				/* O - 1 to continue */
null_token_cb(_ipp_file_t *f,		/* I - IPP data file */
              _ipp_vars_t *v,		/* I - IPP variables (unused) */
              void        *user_data,	/* I - User data (unused) */
              const char  *token)	/* I - Token (unused) */
{
  (void)f;
  (void)v;
  (void)user_data;
  (void)token;

  return (1);
}
