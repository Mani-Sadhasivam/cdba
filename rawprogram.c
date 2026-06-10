/*
 * Copyright (c) 2026 Qualcomm Technologies, Inc. and/or its subsidiaries
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * Parser for Qualcomm rawprogram XML files (e.g. rawprogram-nvme.xml).
 *
 * Each <program> element in the XML describes one flash operation:
 *   filename                  - binary image to write
 *   physical_partition_number - target physical partition (disk)
 *   start_sector              - absolute LBA offset on that disk
 *
 * We turn each entry into an edl_file with target encoded as
 * "phys:sector" (e.g. "0:6"), matching what EdlDevice::program()
 * expects on the cdba-axiom server side.
 */

#include <libgen.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cdba.h"
#include "list.h"
#include "rawprogram.h"

/* Forward declaration of the edl_file struct defined in cdba.c. */
struct edl_file {
	struct list_head node;
	char *target;
	char *filename;
};

/*
 * get_attr() - extract a quoted attribute value from a fragment of XML text
 * @text: the text to search in
 * @attr: attribute name (without the ="..." part)
 *
 * Looks for attr="value" and returns a newly allocated copy of value, or
 * NULL if the attribute was not found.
 */
static char *get_attr(const char *text, const char *attr)
{
	char needle[128];
	const char *p, *end;

	snprintf(needle, sizeof(needle), "%s=\"", attr);
	p = strstr(text, needle);
	if (!p)
		return NULL;

	p += strlen(needle);
	end = strchr(p, '"');
	if (!end)
		return NULL;

	return strndup(p, (size_t)(end - p));
}

int rawprogram_parse(const char *xml_path, struct list_head *edl_files)
{
	/*
	 * Use a large line buffer because some rawprogram XML generators emit
	 * very wide lines with many attributes.
	 */
	char line[16384];
	char *dir_copy;
	const char *img_dir;
	FILE *f;

	f = fopen(xml_path, "r");
	if (!f) {
		perror(xml_path);
		return -1;
	}

	/*
	 * Derive the image directory from the XML file's own path so that
	 * the caller does not need to specify it separately.
	 */
	dir_copy = strdup(xml_path);
	if (!dir_copy) {
		fclose(f);
		return -1;
	}
	img_dir = dirname(dir_copy);

	while (fgets(line, sizeof(line), f)) {
		struct edl_file *entry;
		char target[64];
		char *filename;
		char *phys_str;
		char *sector_str;

		/* Only process <program ... /> elements. */
		if (!strstr(line, "<program"))
			continue;

		filename  = get_attr(line, "filename");
		phys_str  = get_attr(line, "physical_partition_number");
		sector_str = get_attr(line, "start_sector");

		if (!filename || !phys_str || !sector_str || filename[0] == '\0') {
			free(filename);
			free(phys_str);
			free(sector_str);
			continue;
		}

		entry = calloc(1, sizeof(*entry));
		if (!entry) {
			free(filename);
			free(phys_str);
			free(sector_str);
			break;
		}

		/* Full path to the binary image. */
		if (asprintf(&entry->filename, "%s/%s", img_dir, filename) < 0)
			entry->filename = NULL;

		/* Encode flash target as "phys:sector" for cdba-axiom. */
		snprintf(target, sizeof(target), "%s:%s", phys_str, sector_str);
		entry->target = strdup(target);

		free(filename);
		free(phys_str);
		free(sector_str);

		if (!entry->filename || !entry->target) {
			free(entry->filename);
			free(entry->target);
			free(entry);
			break;
		}

		list_append(edl_files, &entry->node);
	}

	free(dir_copy);
	fclose(f);
	return 0;
}
