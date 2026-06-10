#ifndef __RAWPROGRAM_H__
#define __RAWPROGRAM_H__

#include "list.h"

/*
 * Parse a rawprogram XML file (e.g. rawprogram-nvme.xml) and append one
 * edl_file entry per <program> element to @edl_files.
 *
 * Binary images referenced by the XML are expected to be in the same
 * directory as @xml_path.  The entry's target is encoded as "phys:sector"
 * (e.g. "0:6") so the server can write at the correct absolute offset.
 *
 * Returns 0 on success, -1 on error.
 */
int rawprogram_parse(const char *xml_path, struct list_head *edl_files);

#endif /* __RAWPROGRAM_H__ */
