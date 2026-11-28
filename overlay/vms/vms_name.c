/* vms_name.c - names from outside (archives, servers) on OpenVMS.

   tar keeps such a name inside the working directory by the Unix rules: no
   leading "/", no "..".  On OpenVMS the C RTL also acts on the first
   component of a relative name when it is in VMS syntax ("DEV:[DIR]x",
   "[-]x") or is a logical name ("LOGICAL:x", "LOGICAL/x", "LOGICAL").  It
   takes everything after the first slash literally, also after "./", so
   a "./" in front makes such a name an ordinary one.  (Found in vms-patch.)

   Part of the OpenVMS port (github.com/issinoho/vms-tar); distributed under
   the GNU General Public License, version 3 or later.  */

#include <config.h>

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include <descrip.h>
#include <lnmdef.h>
#include <ssdef.h>
#include <starlet.h>

bool vms_name_is_safe (char const *);
char *vms_literal_name (char const *);

/* Whether the LEN bytes at S are a logical name, in either case.  Anything
   but a clear "no such name" counts as yes.  */
static bool
is_logical_name (char const *s, size_t len)
{
  $DESCRIPTOR (table, "LNM$FILE_DEV");
  struct dsc$descriptor_s name;
  unsigned int attr = LNM$M_CASE_BLIND;
  unsigned int status;

  if (len == 0 || len > LNM$C_NAMLENGTH)
    return false;               /* cannot be one */
  name.dsc$w_length = (unsigned short) len;
  name.dsc$b_dtype = DSC$K_DTYPE_T;
  name.dsc$b_class = DSC$K_CLASS_S;
  name.dsc$a_pointer = (char *) s;
  status = sys$trnlnm (&attr, &table, &name, 0, 0);
  return status != SS$_NOLOGNAM && status != SS$_IVLOGNAM;
}

bool
vms_name_is_safe (char const *name)
{
  size_t len = strcspn (name, "/");
  size_t base;

  /* "./" makes the RTL take the rest literally.  */
  if (len == 1 && name[0] == '.')
    return true;

  if (strcspn (name, ":[]<>\"") < len)
    return false;

  /* RMS also translates the name before a version number.  */
  if (is_logical_name (name, len))
    return false;
  base = strcspn (name, ";");
  return ! (base < len && is_logical_name (name, base));
}

/* "./NAME" in memory from malloc when NAME would be taken as something else
   than a plain file name; a null pointer when NAME is fine as it is.  */
char *
vms_literal_name (char const *name)
{
  char *r;

  if (*name == '\0' || *name == '/' || vms_name_is_safe (name))
    return NULL;
  r = malloc (strlen (name) + 3);
  if (r == NULL)
    abort ();
  strcpy (r, "./");
  strcat (r, name);
  return r;
}
