#define _GNU_SOURCE
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int range_header_seen = 0;
static int have_request = 1;

int
probe_asprintf(char ** ret, const char * fmt, ...)
{
	va_list ap;
	int rc;

	if (strstr(fmt, "bytes=%") != NULL)
		range_header_seen = 1;

	va_start(ap, fmt);
	rc = vasprintf(ret, fmt, ap);
	va_end(ap);
	return (rc);
}

/* Stub out everything dispatch.c needs except the request dispatch logic. */
#include "s3_request_queue.h"

#define asprintf probe_asprintf
#define proto_s3_request_read stub_request_read

void
s3_request_queue_flush(struct s3_request_queue * Q)
{

	(void)Q;
}

#include "../s3/dispatch.c"

int
stub_request_read(struct netbuf_read * R, struct proto_s3_request * req)
{

	(void)R;

	if (!have_request) {
		req->type = PROTO_S3_NONE;
		return (0);
	}
	have_request = 0;
	req->type = PROTO_S3_RANGE;
	req->ID = 1;
	req->bucket = (char *)"b";
	req->object = (char *)"o";
	req->r.range.offset = 0;
	req->r.range.len = 0;
	return (0);
}

int
main(void)
{
	struct dispatch_state D;

	memset(&D, 0, sizeof(D));
	D.sconn = -1;
	gotrequest(&D, 0);
	printf("range_header_seen=%d\n", range_header_seen);
	return (range_header_seen ? 1 : 0);
}
