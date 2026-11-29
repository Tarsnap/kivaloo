#define _GNU_SOURCE
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int fail_status;
static uint32_t fail_len;
static const uint8_t * fail_body;
static int fail_seen;

int
probe_asprintf(char ** ret, const char * fmt, ...)
{
	va_list ap;
	int rc;

	va_start(ap, fmt);
	rc = vasprintf(ret, fmt, ap);
	va_end(ap);
	return (rc);
}

#define asprintf probe_asprintf

#include "../s3/dispatch.c"

int
proto_s3_response_status(struct netbuf_write * Q, uint64_t ID, int status)
{

	(void)Q;
	(void)ID;
	fail_seen = 1;
	fail_status = status;
	fail_len = 0xffffffffu;
	fail_body = NULL;
	return (0);
}

int
proto_s3_response_data(struct netbuf_write * Q, uint64_t ID, int status,
    uint32_t len, const uint8_t * buf)
{

	(void)Q;
	(void)ID;
	fail_seen = 1;
	fail_status = status;
	fail_len = len;
	fail_body = buf;
	return (0);
}

static struct http_header etag_header;

static struct http_response *
mkres(int status, size_t bodylen, uint8_t * body, const char * etag)
{
	static struct http_response res;

	memset(&res, 0, sizeof(res));
	res.status = status;
	res.bodylen = bodylen;
	res.body = body;
	if (etag != NULL) {
		etag_header.header = "ETag";
		etag_header.value = etag;
		res.headers = &etag_header;
		res.nheaders = 1;
	}
	return (&res);
}

static int
check(int status, size_t bodylen, uint8_t * body, const char * etag,
    int expected_status, uint32_t expected_len, const char * name)
{
	struct request * R;
	struct dispatch_state D;

	R = calloc(1, sizeof(struct request));
	memset(&D, 0, sizeof(D));
	D.ip_head = R;
	D.ip_tail = R;
	R->D = &D;
	R->R.type = PROTO_S3_GET;
	R->R.ID = 1;
	R->R.bucket = strdup("b");
	R->R.object = strdup("o");
	R->path = strdup("/o");
	fail_seen = 0;
	fail_status = -1;
	fail_len = 0;
	fail_body = (const uint8_t *)1;

	if (callback_response(R, mkres(status, bodylen, body, etag)))
		return (1);

	printf("%s status=%d len=%u body=%s\n", name, fail_status,
	    fail_len, fail_body == NULL ? "NULL" : "ptr");

	return (!fail_seen || fail_status != expected_status ||
	    fail_len != expected_len);
}

int
main(void)
{
	uint8_t * hello = malloc(5);

	memcpy(hello, "hello", 5);
	int bad = 0;

	bad |= check(200, 5, hello,
	    "\"5d41402abc4b2a76b9719d911017c592\"", 200, 5, "normal");
	bad |= check(200, 0, NULL,
	    "\"d41d8cd98f00b204e9800998ecf8427e\"", 200, 0, "empty");
	bad |= check(200, (size_t)-1, NULL, NULL, 200, 0xffffffffu, "big");
	bad |= check(404, 9, (uint8_t *)strdup("<error/>x"), NULL, 404, 0xffffffffu,
	    "missing");
	bad |= check(200, 5, hello, "\"00000000000000000000000000000000\"",
	    0, 0xffffffffu, "badt");

	return (bad ? 1 : 0);
}
