#include "http.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/socket.h>

static int failures = 0;

#define CHECK(cond) do { \
    if (!(cond)) { \
        fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        failures++; \
    } \
} while (0)

#define CHECK_INT(actual, expected) do { \
    long _a = (long)(actual); \
    long _e = (long)(expected); \
    if (_a != _e) { \
        fprintf(stderr, "FAIL %s:%d: %s == %ld, expected %s == %ld\n", \
                __FILE__, __LINE__, #actual, _a, #expected, _e); \
        failures++; \
    } \
} while (0)

#define CHECK_STR(actual, expected) do { \
    const char *_a = (actual); \
    const char *_e = (expected); \
    if (_a == NULL || _e == NULL || strcmp(_a, _e) != 0) { \
        fprintf(stderr, "FAIL %s:%d: %s == \"%s\", expected %s == \"%s\"\n", \
                __FILE__, __LINE__, #actual, _a ? _a : "(null)", #expected, _e ? _e : "(null)"); \
        failures++; \
    } \
} while (0)

void WriteLog(const char *format, ...)
{
    (void)format;
}

long long_to_str(char *str, long number)
{
    return sprintf(str, "%ld", number);
}

static http_header_node_t *find_response_header(http_response_t *resp, http_header_type_t type, int header)
{
    http_header_node_t *node;
    if (resp == NULL || resp->headers == NULL)
        return NULL;
    for (node = resp->headers->first; node != NULL; node = node->next)
        if (node->type == type && node->http_header == header)
            return node;
    return NULL;
}

static int count_headers(http_headers_list_t *list)
{
    int count = 0;
    http_header_node_t *node;
    if (list == NULL)
        return 0;
    for (node = list->first; node != NULL; node = node->next)
        count++;
    return count;
}

static void test_http_methods(void)
{
    struct {
        const char *name;
        http_method_t method;
    } valid[] = {
        {"GET", HTTP_METHOD_GET},
        {"POST", HTTP_METHOD_POST},
        {"HEAD", HTTP_METHOD_HEAD},
        {"PUT", HTTP_METHOD_PUT},
        {"DELETE", HTTP_METHOD_DELETE},
        {"CONNECT", HTTP_METHOD_CONNECT},
        {"OPTIONS", HTTP_METHOD_OPTIONS},
        {"TRACE", HTTP_METHOD_TRACE},
        {"PATCH", HTTP_METHOD_PATCH}
    };
    const char *invalid[] = {
        "", " ", "get", "Get", "GETT", "GETX", "GET\t", "POSTX", "PUTX",
        "PATCHX", "DELET", "DELETEX", "CONNECTX", "CONNEC", "OPTIONSX",
        "OPTION", "TRACEX", "TRACE ", "UNKNOWN"
    };
    char buf[32];
    size_t i;

    for (i = 0; i < sizeof(valid) / sizeof(valid[0]); ++i)
    {
        CHECK_INT(str_to_http_method(valid[i].name), valid[i].method);
        CHECK_INT(http_method_to_str(valid[i].method, buf, sizeof(buf)), 0);
        CHECK_STR(buf, valid[i].name);
    }

    for (i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i)
        CHECK_INT(str_to_http_method(invalid[i]), INVALID_METHOD);

    CHECK_INT(str_to_http_method(NULL), INVALID_METHOD);
    CHECK_INT(http_method_to_str((http_method_t)-1, buf, sizeof(buf)), 1);
    CHECK_INT(http_method_to_str((http_method_t)99, buf, sizeof(buf)), 1);
    CHECK_INT(http_method_to_str(HTTP_METHOD_GET, NULL, sizeof(buf)), 1);
    CHECK_INT(http_method_to_str(HTTP_METHOD_GET, buf, 3), 2);
}

static void test_http_protocol(void)
{
    char buf[32];

    CHECK_INT(str_to_http_protocol("HTTP/1.0"), PROTO_HTTP10);
    CHECK_INT(str_to_http_protocol("HTTP/1.1"), PROTO_HTTP11);
    CHECK_INT(str_to_http_protocol("HTTP/1.10"), INVALID_PROTO);
    CHECK_INT(str_to_http_protocol("HTTP/1.1X"), INVALID_PROTO);
    CHECK_INT(str_to_http_protocol("HTTP/1.2"), INVALID_PROTO);
    CHECK_INT(str_to_http_protocol("HTTP/2.0"), INVALID_PROTO);
    CHECK_INT(str_to_http_protocol("http/1.1"), INVALID_PROTO);
    CHECK_INT(str_to_http_protocol("HTTP/1."), INVALID_PROTO);
    CHECK_INT(str_to_http_protocol(""), INVALID_PROTO);
    CHECK_INT(str_to_http_protocol(NULL), INVALID_PROTO);

    CHECK_INT(http_protocol_code_to_str(buf, PROTO_HTTP10, sizeof(buf)), 0);
    CHECK_STR(buf, "HTTP/1.0");
    CHECK_INT(http_protocol_code_to_str(buf, PROTO_HTTP11, sizeof(buf)), 0);
    CHECK_STR(buf, "HTTP/1.1");
    CHECK_INT(http_protocol_code_to_str(buf, INVALID_PROTO, sizeof(buf)), 1);
    CHECK_INT(http_protocol_code_to_str(NULL, PROTO_HTTP11, sizeof(buf)), 1);
    CHECK_INT(http_protocol_code_to_str(buf, PROTO_HTTP11, 4), 2);
}

static void test_reason_and_status(void)
{
    char buf[64];

    CHECK_INT(reason_code_to_str(buf, REASON_OK, sizeof(buf)), 0);
    CHECK_STR(buf, "200 OK");
    CHECK_INT(reason_code_to_str(buf, REASON_FORBIDDEN, sizeof(buf)), 0);
    CHECK_STR(buf, "403 Forbidden");
    CHECK_INT(reason_code_to_str(buf, REASON_NOT_FOUND, sizeof(buf)), 0);
    CHECK_STR(buf, "404 Not Found");
    CHECK_INT(reason_code_to_str(buf, REASON_ENTITY_TOO_LARGE, sizeof(buf)), 0);
    CHECK_STR(buf, "413 Entity Too Large");
    CHECK_INT(reason_code_to_str(buf, REASON_INTERNAL_ERROR, sizeof(buf)), 0);
    CHECK_STR(buf, "500 Internal Error");
    CHECK_INT(reason_code_to_str(buf, REASON_NOT_IMPLEMENTED, sizeof(buf)), 0);
    CHECK_STR(buf, "501 Not Implemented");
    CHECK_INT(reason_code_to_str(buf, (http_reason_code_t)999, sizeof(buf)), 1);
    CHECK_INT(reason_code_to_str(buf, REASON_OK, 4), 2);
    CHECK_INT(reason_code_to_str(NULL, REASON_OK, sizeof(buf)), 1);

    CHECK_INT(status_line_to_str(buf, PROTO_HTTP11, REASON_OK, sizeof(buf)), 0);
    CHECK_STR(buf, "HTTP/1.1 200 OK");
    CHECK_INT(status_line_to_str(buf, PROTO_HTTP10, REASON_FORBIDDEN, sizeof(buf)), 0);
    CHECK_STR(buf, "HTTP/1.0 403 Forbidden");
    CHECK_INT(status_line_to_str(buf, INVALID_PROTO, REASON_OK, sizeof(buf)), 1);
    CHECK_INT(status_line_to_str(buf, PROTO_HTTP11, (http_reason_code_t)999, sizeof(buf)), 1);
    CHECK_INT(status_line_to_str(buf, PROTO_HTTP11, REASON_OK, 4), 2);

    {
        http_response_t *resp = init_http_response();
        CHECK(resp != NULL);
        CHECK_INT(set_reason_code(resp, REASON_OK), 0);
        CHECK_INT(resp->sl.rc, REASON_OK);
        CHECK_INT(set_reason_code(resp, 999), -1);
        CHECK_INT(set_reason_code(NULL, REASON_OK), -1);
        delete_http_response(resp);
    }
}

static void test_header_string_tables(void)
{
    struct {
        const char *name;
        http_request_header_t value;
    } request[] = {
        {"Accept", REQUEST_HEADER_ACCEPT},
        {"Accept-Charset", REQUEST_HEADER_ACCEPT_CHARSET},
        {"Accept-Encoding", REQUEST_HEADER_ACCEPT_ENCODING},
        {"Accept-Language", REQUEST_HEADER_ACCEPT_LANGUAGE},
        {"Authorization", REQUEST_HEADER_AUTHORIZATION},
        {"Expect", REQUEST_HEADER_EXPECT},
        {"From", REQUEST_HEADER_FROM},
        {"Host", REQUEST_HEADER_HOST},
        {"If-Match", REQUEST_HEADER_IF_MATCH},
        {"If-Modified-Since", REQUEST_HEADER_IF_MODIFIED_SINCE},
        {"If-None-Match", REQUEST_HEADER_IF_NONE_MATCH},
        {"If-Range", REQUEST_HEADER_IF_RANGE},
        {"If-Unmodified-Since", REQUEST_HEADER_IF_UNMODIFIED_SINCE},
        {"Max-Forwards", REQUEST_HEADER_MAX_FORWARDS},
        {"Proxy-Authorization", REQUEST_HEADER_PROXY_AUTHORIZATION},
        {"Range", REQUEST_HEADER_RANGE},
        {"Referer", REQUEST_HEADER_REFERER},
        {"TE", REQUEST_HEADER_TE},
        {"User-Agent", REQUEST_HEADER_USER_AGENT}
    };
    const char *bad_request[] = {
        "Accept-Foo", "AcceptX", "HostX", "Host:", "If-Matc", "If-MatchX",
        "RefererX", "ReXferer", "TEst", "If-RangeX", "If-Unmodified-SinceX",
        "AuthorizationX", "User-AgentX", "RangeX", "TE ", ""
    };
    struct {
        const char *name;
        http_general_header_t value;
    } general[] = {
        {"Cache-Control", GENERAL_HEADER_CACHE_CONTROL},
        {"Connection", GENERAL_HEADER_CONNECTION},
        {"Date", GENERAL_HEADER_DATE},
        {"Pragma", GENERAL_HEADER_PRAGMA},
        {"Trailer", GENERAL_HEADER_TRAILER},
        {"Transfer-Encoding", GENERAL_HEADER_TRANSFER_ENCODING},
        {"Upgrade", GENERAL_HEADER_UPGRADE},
        {"Via", GENERAL_HEADER_VIA},
        {"Warning", GENERAL_HEADER_WARNING}
    };
    struct {
        const char *name;
        http_entity_header_t value;
    } entity[] = {
        {"Allow", ENTITY_HEADER_ALLOW},
        {"Content-Encoding", ENTITY_HEADER_CONTENT_ENCODING},
        {"Content-Language", ENTITY_HEADER_CONTENT_LANGUAGE},
        {"Content-Length", ENTITY_HEADER_CONTENT_LENGTH},
        {"Content-Location", ENTITY_HEADER_CONTENT_LOCATION},
        {"Content-MD5", ENTITY_HEADER_CONTENT_MD5},
        {"Content-Range", ENTITY_HEADER_CONTENT_RANGE},
        {"Content-Type", ENTITY_HEADER_CONTENT_TYPE},
        {"Expires", ENTITY_HEADER_EXPIRES},
        {"Last-Modified", ENTITY_HEADER_LAST_MODIFIED}
    };
    struct {
        const char *name;
        http_response_header_t value;
    } response[] = {
        {"Accept-Ranges", RESPONSE_HEADER_ACCEPT_RANGES},
        {"Age", RESPONSE_HEADER_AGE},
        {"ETag", RESPONSE_HEADER_ETAG},
        {"Location", RESPONSE_HEADER_LOCATION},
        {"Proxy-Authenticate", RESPONSE_HEADER_PROXY_AUTHENTICATE},
        {"Retry-After", RESPONSE_HEADER_RETRY_AFTER},
        {"Server", RESPONSE_HEADER_SERVER},
        {"Vary", RESPONSE_HEADER_VARY},
        {"WWW-Authenticate", RESPONSE_HEADER_WWW_AUTHENTICATE}
    };
    char buf[64];
    size_t i;

    for (i = 0; i < sizeof(request) / sizeof(request[0]); ++i)
    {
        CHECK_INT(str_to_http_request_header(request[i].name), request[i].value);
        CHECK_INT(http_request_header_to_str(request[i].value, buf, sizeof(buf)), 0);
        {
            char expected[64];
            snprintf(expected, sizeof(expected), "%s:", request[i].name);
            CHECK_STR(buf, expected);
        }
    }
    for (i = 0; i < sizeof(bad_request) / sizeof(bad_request[0]); ++i)
        CHECK_INT(str_to_http_request_header(bad_request[i]), INVALID_REQUEST_HEADER);
    CHECK_INT(str_to_http_request_header(NULL), INVALID_REQUEST_HEADER);

    for (i = 0; i < sizeof(general) / sizeof(general[0]); ++i)
    {
        char lower[64];
        CHECK_INT(str_to_http_general_header(general[i].name), general[i].value);
        snprintf(lower, sizeof(lower), "%s", general[i].name);
        for (char *p = lower; *p; ++p)
            if (*p >= 'A' && *p <= 'Z')
                *p = (char)(*p - 'A' + 'a');
        CHECK_INT(str_to_http_general_header(lower), general[i].value);
        CHECK_INT(http_general_header_to_str(general[i].value, buf, sizeof(buf)), 0);
        {
            char expected[64];
            snprintf(expected, sizeof(expected), "%s:", general[i].name);
            CHECK_STR(buf, expected);
        }
    }
    CHECK_INT(str_to_http_general_header("DateX"), INVALID_GENERAL_HEADER);
    CHECK_INT(str_to_http_general_header("ConnectionX"), INVALID_GENERAL_HEADER);
    CHECK_INT(str_to_http_general_header("Content-LanguageX"), INVALID_GENERAL_HEADER);
    CHECK_INT(str_to_http_general_header(NULL), INVALID_GENERAL_HEADER);

    for (i = 0; i < sizeof(entity) / sizeof(entity[0]); ++i)
    {
        char lower[64];
        CHECK_INT(str_to_http_entity_header(entity[i].name), entity[i].value);
        snprintf(lower, sizeof(lower), "%s", entity[i].name);
        for (char *p = lower; *p; ++p)
            if (*p >= 'A' && *p <= 'Z')
                *p = (char)(*p - 'A' + 'a');
        CHECK_INT(str_to_http_entity_header(lower), entity[i].value);
        CHECK_INT(http_entity_header_to_str(entity[i].value, buf, sizeof(buf)), 0);
        {
            char expected[64];
            snprintf(expected, sizeof(expected), "%s:", entity[i].name);
            CHECK_STR(buf, expected);
        }
    }
    CHECK_INT(str_to_http_entity_header("AllowX"), INVALID_ENTITY_HEADER);
    CHECK_INT(str_to_http_entity_header("Content-LanguageX"), INVALID_ENTITY_HEADER);
    CHECK_INT(str_to_http_entity_header("Content-MD5X"), INVALID_ENTITY_HEADER);
    CHECK_INT(str_to_http_entity_header(NULL), INVALID_ENTITY_HEADER);

    for (i = 0; i < sizeof(response) / sizeof(response[0]); ++i)
    {
        char lower[64];
        CHECK_INT(str_to_http_response_header(response[i].name), response[i].value);
        snprintf(lower, sizeof(lower), "%s", response[i].name);
        for (char *p = lower; *p; ++p)
            if (*p >= 'A' && *p <= 'Z')
                *p = (char)(*p - 'A' + 'a');
        CHECK_INT(str_to_http_response_header(lower), response[i].value);
        CHECK_INT(http_response_header_to_str(response[i].value, buf, sizeof(buf)), 0);
        {
            char expected[64];
            snprintf(expected, sizeof(expected), "%s:", response[i].name);
            CHECK_STR(buf, expected);
        }
    }
    CHECK_INT(str_to_http_response_header("AgeX"), INVALID_RESPONSE_HEADER);
    CHECK_INT(str_to_http_response_header("WWW-AuthenticateX"), INVALID_RESPONSE_HEADER);
    CHECK_INT(str_to_http_response_header("VaryX"), INVALID_RESPONSE_HEADER);
    CHECK_INT(str_to_http_response_header(NULL), INVALID_RESPONSE_HEADER);

    CHECK_INT(http_general_header_to_str((http_general_header_t)-1, buf, sizeof(buf)), 1);
    CHECK_INT(http_request_header_to_str((http_request_header_t)99, buf, sizeof(buf)), 1);
    CHECK_INT(http_entity_header_to_str((http_entity_header_t)99, buf, sizeof(buf)), 1);
    CHECK_INT(http_response_header_to_str((http_response_header_t)99, buf, sizeof(buf)), 1);
    CHECK_INT(http_response_header_to_str(RESPONSE_HEADER_AGE, buf, 4), 2);
    CHECK_INT(http_response_header_to_str(RESPONSE_HEADER_AGE, NULL, sizeof(buf)), 1);
}

static void test_content_type_helpers(void)
{
    const char *mime_names[] = {
        "text/html", "image/jpg", "application/pdf",
        "image/png", "video/mpeg", "text/css",
        "application/javascript"
    };
    http_entity_header_content_type_t types[] = {
        ENTITY_HEADER_CONTENT_TEXT_HTML,
        ENTITY_HEADER_CONTENT_IMAGE_JPG,
        ENTITY_HEADER_CONTENT_APPLICATION_PDF,
        ENTITY_HEADER_CONTENT_IMAGE_PNG,
        ENTITY_HEADER_CONTENT_VIDEO_MPEG,
        ENTITY_HEADER_CONTENT_TEXT_CSS,
        ENTITY_HEADER_CONTENT_APPLICATION_JAVASCRIPT
    };
    char buf[64];
    size_t i;

    for (i = 0; i < sizeof(types) / sizeof(types[0]); ++i)
    {
        CHECK_INT(content_type_to_str(buf, types[i], sizeof(buf)), 0);
        CHECK_STR(buf, mime_names[i]);
    }

    CHECK_INT(validation_content_type("text/html"), 0);
    CHECK_INT(validation_content_type("TEXT/HTML"), 0);
    CHECK_INT(validation_content_type("text/html; charset=utf-8"), 0);
    CHECK_INT(validation_content_type("  application/pdf ; q=1"), 0);
    CHECK_INT(validation_content_type("text/plain"), INVALID_ENTITY_HEADER_MIME);
    CHECK_INT(validation_content_type("application/javascript"), 0);
    CHECK_INT(validation_content_type(""), INVALID_ENTITY_HEADER_MIME);
    CHECK_INT(validation_content_type(NULL), INVALID_ENTITY_HEADER_MIME);

    CHECK_INT(content_type_to_str(buf, (http_entity_header_content_type_t)99, sizeof(buf)), 1);
    CHECK_INT(content_type_to_str(buf, ENTITY_HEADER_CONTENT_TEXT_HTML, 4), 2);
    CHECK_INT(content_type_to_str(NULL, ENTITY_HEADER_CONTENT_TEXT_HTML, sizeof(buf)), 1);
}

static void test_header_line_parsing(void)
{
    char line[512];
    char header[HTTP_HEADER_NAME_MAX_LEN];
    char value[HTTP_HEADER_VALUE_MAX_LEN];

    strcpy(line, "Host: ya.ru");
    CHECK_INT(parse_http_header_line(line, header, value), 0);
    CHECK_STR(header, "Host");
    CHECK_STR(value, "ya.ru");

    strcpy(line, "Host:ya.ru");
    CHECK_INT(parse_http_header_line(line, header, value), 0);
    CHECK_STR(header, "Host");
    CHECK_STR(value, "ya.ru");

    strcpy(line, "If-Modified-Since: Wed, 21 Oct 2015 07:28:00 GMT");
    CHECK_INT(parse_http_header_line(line, header, value), 0);
    CHECK_STR(header, "If-Modified-Since");
    CHECK_STR(value, "Wed, 21 Oct 2015 07:28:00 GMT");

    strcpy(line, "   Host   :   ya.ru   ");
    CHECK_INT(parse_http_header_line(line, header, value), 0);
    CHECK_STR(header, "Host");
    CHECK_STR(value, "ya.ru");

    strcpy(line, "X-Empty:");
    CHECK_INT(parse_http_header_line(line, header, value), 0);
    CHECK_STR(header, "X-Empty");
    CHECK_STR(value, "");

    strcpy(line, "NoColonHere");
    CHECK_INT(parse_http_header_line(line, header, value), 1);

    strcpy(line, ": no name");
    CHECK_INT(parse_http_header_line(line, header, value), 1);

    strcpy(line, "123456789012345678901: too long name");
    CHECK_INT(parse_http_header_line(line, header, value), 1);

    strcpy(line, "X-Long: ");
    memset(line + 8, 'a', 200);
    line[8 + 200] = '\0';
    CHECK_INT(parse_http_header_line(line, header, value), 0);
    CHECK_STR(header, "X-Long");
    CHECK_INT(strlen(value), HTTP_HEADER_VALUE_MAX_LEN - 1);

    CHECK_INT(parse_http_header_line(NULL, header, value), 1);
    CHECK_INT(parse_http_header_line(line, NULL, value), 1);
    CHECK_INT(parse_http_header_line(line, header, NULL), 1);
}

static void test_request_line_parsing(void)
{
    http_request_line_t line;
    char buf[4096];
    size_t i;

    strcpy(buf, "GET /index.html HTTP/1.1");
    memset(&line, 0, sizeof(line));
    CHECK_INT(parse_request_line(&line, buf), 0);
    CHECK_INT(line.method, HTTP_METHOD_GET);
    CHECK_STR(line.request_URI, "/index.html");
    CHECK_INT(line.http_version, PROTO_HTTP11);

    strcpy(buf, "POST /a?b=c HTTP/1.0\r\n");
    memset(&line, 0, sizeof(line));
    CHECK_INT(parse_request_line(&line, buf), 0);
    CHECK_INT(line.method, HTTP_METHOD_POST);
    CHECK_STR(line.request_URI, "/a?b=c");
    CHECK_INT(line.http_version, PROTO_HTTP10);

    strcpy(buf, "OPTIONS * HTTP/1.1");
    memset(&line, 0, sizeof(line));
    CHECK_INT(parse_request_line(&line, buf), 0);
    CHECK_INT(line.method, HTTP_METHOD_OPTIONS);
    CHECK_STR(line.request_URI, "*");

    strcpy(buf, " GET / HTTP/1.1");
    CHECK(parse_request_line(&line, buf) != 0);

    strcpy(buf, "get / HTTP/1.1");
    CHECK(parse_request_line(&line, buf) != 0);

    strcpy(buf, "GET / HTTP/1.10");
    CHECK(parse_request_line(&line, buf) != 0);

    strcpy(buf, "GET / HTTP/1.1 extra");
    CHECK(parse_request_line(&line, buf) != 0);

    strcpy(buf, "GET /");
    CHECK(parse_request_line(&line, buf) != 0);

    strcpy(buf, "GET");
    CHECK(parse_request_line(&line, buf) != 0);

    strcpy(buf, "");
    CHECK(parse_request_line(&line, buf) != 0);

    strcpy(buf, "GET /");
    memset(buf + 5, 'a', REQUEST_URI_STRING_LENGTH);
    strcpy(buf + 5 + REQUEST_URI_STRING_LENGTH, " HTTP/1.1");
    CHECK(parse_request_line(&line, buf) != 0);

    CHECK_INT(parse_request_line(NULL, buf), 1);
    CHECK_INT(parse_request_line(&line, NULL), 1);

    /* Make sure the URI buffer was not left unterminated by a valid parse. */
    strcpy(buf, "GET /ok HTTP/1.1");
    memset(&line, 0, sizeof(line));
    CHECK_INT(parse_request_line(&line, buf), 0);
    for (i = 0; i < sizeof(line.request_URI); ++i)
        if (line.request_URI[i] == '\0')
            break;
    CHECK(i < sizeof(line.request_URI));
}

static void test_process_http_data(void)
{
    http_request_t *req = init_http_request();
    http_header_node_t *node;
    http_header_node_t *start_node = NULL;
    char raw[] =
        "GET /x HTTP/1.1\r\n"
        "Host: ya.ru\r\n"
        "User-Agent: curl/7.68.0\r\n"
        "If-Modified-Since: Wed, 21 Oct 2015 07:28:00 GMT\r\n"
        "Accept-Language: en-US,en;q=0.5\r\n"
        "Referer: http://example.com/\r\n"
        "\r\n"
        "BODY: ignored\r\n";
    char raw_no_headers[] = "GET / HTTP/1.1\r\n\r\n";
    char raw_bad_line[] = " GET / HTTP/1.1\r\nHost: x\r\n\r\n";
    char raw_bad_header[] = "GET / HTTP/1.1\r\nHost: x\r\nBadLine\r\n\r\n";
    char raw_unknown[] = "GET / HTTP/1.1\r\nX-Unknown: y\r\nHost: x\r\n\r\n";
    char many[4096];
    char raw_reuse[] = "POST /two HTTP/1.0\r\nHost: second\r\n\r\n";
    int i;

    CHECK(req != NULL);
    CHECK_INT(process_http_data(req, raw), 0);
    CHECK_INT(req->parsing_result, 0);
    CHECK_INT(req->req_line.method, HTTP_METHOD_GET);
    CHECK_STR(req->req_line.request_URI, "/x");
    CHECK_INT(req->req_line.http_version, PROTO_HTTP11);
    CHECK_INT(count_headers(req->headers), 5);

    node = find_header_by_type(NULL, req, http_request_header, REQUEST_HEADER_HOST);
    CHECK(node != NULL);
    if (node != NULL)
        CHECK_STR(node->http_header_value, "ya.ru");
    node = find_header_by_name(NULL, req, "host");
    CHECK(node != NULL);
    if (node != NULL)
        CHECK_STR(node->http_header_value, "ya.ru");
    node = find_header_by_name(NULL, req, "If-Modified-Since");
    CHECK(node != NULL);
    if (node != NULL)
        CHECK_STR(node->http_header_value, "Wed, 21 Oct 2015 07:28:00 GMT");
    CHECK(find_header_by_name(NULL, req, "X-Unknown") == NULL);
    CHECK(find_header_by_type(NULL, req, http_request_header, REQUEST_HEADER_TE) == NULL);
    start_node = req->headers->first;
    CHECK(find_header_by_name(&start_node, req, "Referer") != NULL);
    CHECK(find_header_by_name(&start_node, req, "Host") != NULL);
    start_node = req->headers->first->next;
    CHECK(find_header_by_name(&start_node, req, "Host") == NULL);
    start_node = req->headers->first;
    CHECK(find_header_by_type(&start_node, req, http_request_header, REQUEST_HEADER_HOST) != NULL);
    start_node = req->headers->first->next;
    CHECK(find_header_by_type(&start_node, req, http_request_header, REQUEST_HEADER_HOST) == NULL);
    start_node = NULL;
    CHECK(find_header_by_type(&start_node, req, http_request_header, REQUEST_HEADER_HOST) != NULL);
    CHECK(find_header_by_name(NULL, NULL, "Host") == NULL);
    CHECK(find_header_by_type(NULL, NULL, http_request_header, REQUEST_HEADER_HOST) == NULL);

    CHECK_INT(process_http_data(req, raw_no_headers), 0);
    CHECK_INT(req->parsing_result, 0);
    CHECK(req->headers == NULL);

    CHECK_INT(process_http_data(req, raw_bad_line), 0);
    CHECK_INT(req->parsing_result, 1);
    CHECK(req->headers == NULL);

    CHECK_INT(process_http_data(req, raw_bad_header), 0);
    CHECK_INT(req->parsing_result, 1);
    CHECK(req->headers == NULL);

    CHECK_INT(process_http_data(req, raw_unknown), 0);
    CHECK_INT(req->parsing_result, 0);
    CHECK_INT(count_headers(req->headers), 1);
    node = find_header_by_type(NULL, req, http_request_header, REQUEST_HEADER_HOST);
    CHECK(node != NULL);
    if (node != NULL)
        CHECK_STR(node->http_header_value, "x");

    memset(many, 0, sizeof(many));
    strcpy(many, "GET / HTTP/1.1\r\n");
    for (i = 0; i < 70; ++i)
    {
        char line[32];
        snprintf(line, sizeof(line), "Host: h%d\r\n", i);
        strcat(many, line);
    }
    strcat(many, "\r\n");
    CHECK_INT(process_http_data(req, many), 0);
    CHECK_INT(req->parsing_result, 0);
    CHECK_INT(count_headers(req->headers), HEADERS_LIMIT);

    CHECK_INT(process_http_data(req, raw_reuse), 0);
    CHECK_INT(req->parsing_result, 0);
    CHECK_INT(req->req_line.method, HTTP_METHOD_POST);
    CHECK_STR(req->req_line.request_URI, "/two");
    CHECK_INT(req->req_line.http_version, PROTO_HTTP10);
    CHECK_INT(count_headers(req->headers), 1);
    node = find_header_by_name(NULL, req, "Host");
    CHECK(node != NULL);
    if (node != NULL)
        CHECK_STR(node->http_header_value, "second");

    CHECK_INT(process_http_data(NULL, raw_reuse), -1);
    CHECK_INT(process_http_data(req, NULL), -1);

    delete_http_request(req);
}

static void test_header_nodes_and_list(void)
{
    http_header_node_t *node = NULL;
    http_header_node_t *node2 = NULL;
    http_header_node_t *node3 = NULL;
    http_headers_list_t *list;
    char long_value[300];
    char name[HTTP_HEADER_NAME_MAX_LEN];
    char value[HTTP_HEADER_VALUE_MAX_LEN];
    int i;

    CHECK_INT(init_http_request_header_node(&node, "Host", "ya.ru"), 0);
    CHECK(node != NULL);
    if (node != NULL)
    {
        CHECK_INT(node->type, http_request_header);
        CHECK_INT(node->http_header, REQUEST_HEADER_HOST);
        CHECK_STR(node->http_header_value, "ya.ru");
        CHECK(node->next == NULL);
        CHECK_INT(header_name_to_str_value_by_type(node, name, value), 0);
        CHECK_STR(name, "Host:");
        CHECK_STR(value, "ya.ru");
    }

    CHECK_INT(init_http_response_header_node(&node2, "Server", "Maya"), 0);
    CHECK(node2 != NULL);
    if (node2 != NULL)
    {
        CHECK_INT(node2->type, http_response_header);
        CHECK_INT(node2->http_header, RESPONSE_HEADER_SERVER);
        CHECK_STR(node2->http_header_value, "Maya");
        CHECK_INT(header_name_to_str_value_by_type(node2, name, value), 0);
        CHECK_STR(name, "Server:");
        CHECK_STR(value, "Maya");
    }

    CHECK_INT(init_http_response_header_node(&node3, "Content-Type", "text/plain"), 3);
    CHECK(node3 == NULL);
    CHECK_INT(init_http_response_header_node(&node3, "Content-Type", "text/html; charset=utf-8"), 0);
    CHECK(node3 != NULL);
    if (node3 != NULL)
        CHECK_INT(node3->type, http_entity_header);
    destroy_http_header_node(node3);
    node3 = NULL;

    CHECK_INT(init_http_response_header_node(&node3, "Via", "1.0 fred"), 0);
    CHECK(node3 != NULL);
    if (node3 != NULL)
        CHECK_INT(node3->type, http_general_header);
    destroy_http_header_node(node3);
    node3 = NULL;

    CHECK_INT(init_http_response_header_node(&node3, "Vary", "Accept-Encoding"), 0);
    CHECK(node3 != NULL);
    if (node3 != NULL)
        CHECK_INT(node3->type, http_response_header);
    destroy_http_header_node(node3);
    node3 = NULL;

    CHECK_INT(init_http_request_header_node(&node3, "Unknown-Header", "v"), 1);
    CHECK(node3 == NULL);
    CHECK_INT(init_http_request_header_node(NULL, "Host", "v"), 1);
    CHECK_INT(init_http_request_header_node(&node3, NULL, "v"), 1);
    CHECK_INT(init_http_request_header_node(&node3, "Host", NULL), 1);

    memset(long_value, 'a', sizeof(long_value) - 1);
    long_value[sizeof(long_value) - 1] = '\0';
    CHECK_INT(init_http_request_header_node(&node3, "Host", long_value), 0);
    CHECK(node3 != NULL);
    if (node3 != NULL)
    {
        CHECK_INT(strlen(node3->http_header_value), HTTP_HEADER_VALUE_MAX_LEN - 1);
        CHECK_INT(node3->http_header_value[HTTP_HEADER_VALUE_MAX_LEN - 1], '\0');
    }
    destroy_http_header_node(node3);
    node3 = NULL;

    list = init_http_headers_list(node);
    CHECK(list != NULL);
    if (list != NULL)
    {
        CHECK(list->first == node);
        CHECK_INT(list->capacity, 1);
        CHECK_INT(list->limit, HEADERS_LIMIT);
        CHECK_INT(push_http_header_to_list(list, node2), 0);
        CHECK_INT(list->capacity, 2);
        CHECK(list->first->next == node2);
        for (i = 2; i < HEADERS_LIMIT; ++i)
        {
            http_header_node_t *extra = NULL;
            CHECK_INT(init_http_request_header_node(&extra, "Host", "h"), 0);
            CHECK_INT(push_http_header_to_list(list, extra), 0);
        }
        CHECK_INT(list->capacity, HEADERS_LIMIT);
        CHECK_INT(init_http_request_header_node(&node3, "Host", "overflow"), 0);
        CHECK_INT(push_http_header_to_list(list, node3), 1);
        destroy_http_header_node(node3);
        node3 = NULL;
        destroy_http_headers_list(list);
    }
    else
    {
        destroy_http_header_node(node);
        destroy_http_header_node(node2);
    }

    CHECK(init_http_headers_list(NULL) == NULL);
    CHECK_INT(push_http_header_to_list(NULL, node), -1);
    CHECK_INT(push_http_header_to_list(NULL, NULL), -1);
    {
        http_header_node_t *tmp = NULL;
        CHECK_INT(init_http_request_header_node(&tmp, "Host", "x"), 0);
        CHECK_INT(push_http_header_to_list(NULL, tmp), -1);
        destroy_http_header_node(tmp);
    }
    destroy_http_headers_list(NULL);
    destroy_http_header_node(NULL);
}

static void test_http_request_response_api(void)
{
    http_response_t *resp = init_http_response();
    http_response_t *empty = init_http_response();
    http_request_t *req = init_http_request();
    http_header_node_t *node = NULL;
    http_headers_list_t *list;
    http_request_line_t rline;
    http_status_line_t sl;
    char out[1024];
    char small[10];
    const char *expected =
        "HTTP/1.1 200 OK\r\n"
        "Date: Wed, 21 Oct 2015 07:28:00 GMT\r\n"
        "Server: Maya\r\n"
        "\r\n";

    CHECK(resp != NULL);
    CHECK(empty != NULL);
    CHECK(req != NULL);
    CHECK_INT(resp->message_body_size, 0);
    CHECK(resp->headers == NULL);
    CHECK(resp->error_message == NULL);
    CHECK_INT(resp->sl.rc, 0);
    CHECK_INT(resp->sl.hv, PROTO_HTTP11);

    CHECK_INT(set_reason_code(resp, REASON_OK), 0);
    CHECK_INT(add_header_to_response(resp, "Date", "Wed, 21 Oct 2015 07:28:00 GMT"), 0);
    CHECK_INT(add_header_to_response(resp, "Server", "Maya"), 0);
    memset(out, 0, sizeof(out));
    CHECK_INT(process_http_response(out, resp, sizeof(out)), 0);
    CHECK_STR(out, expected);

    CHECK_INT(set_reason_code(resp, REASON_OK), 0);
    CHECK_INT(process_http_response(small, resp, sizeof(small)), -1);
    CHECK_INT(process_http_response(NULL, resp, sizeof(out)), -1);
    CHECK_INT(process_http_response(out, NULL, sizeof(out)), -1);

    CHECK_INT(set_reason_code(resp, REASON_OK), 0);
    CHECK_INT(add_header_to_response(resp, "Content-Type", "text/html; charset=utf-8"), 0);
    CHECK_INT(add_header_to_response(resp, "Via", "1.0 fred"), 0);
    CHECK_INT(add_header_to_response(resp, "Server:", "Maya"), 0);
    CHECK_INT(add_header_to_response(resp, "Bad-Header", "x"), -1);
    CHECK_INT(add_header_to_response(resp, NULL, "x"), -1);
    CHECK_INT(add_header_to_response(resp, "Server", NULL), -1);
    CHECK_INT(add_header_to_response(NULL, "Server", "Maya"), -1);

    CHECK_INT(set_reason_code(empty, REASON_OK), 0);
    memset(out, 0, sizeof(out));
    CHECK_INT(process_http_response(out, empty, sizeof(out)), 0);
    CHECK_STR(out, "HTTP/1.1 200 OK\r\n\r\n");

    CHECK_INT(set_reason_code(empty, REASON_OK), 0);
    empty->sl.hv = PROTO_HTTP10;
    memset(out, 0, sizeof(out));
    CHECK_INT(process_http_response(out, empty, sizeof(out)), 0);
    CHECK_STR(out, "HTTP/1.0 200 OK\r\n\r\n");

    empty->sl.hv = (http_protocol_version_t)99;
    memset(out, 0, sizeof(out));
    CHECK_INT(process_http_response(out, empty, sizeof(out)), -1);

    empty->sl.hv = PROTO_HTTP11;
    empty->sl.rc = 0;
    memset(out, 0, sizeof(out));
    CHECK_INT(process_http_response(out, empty, sizeof(out)), -1);

    CHECK_INT(init_http_response_header_node(&node, "Server", "Maya"), 0);
    list = init_http_headers_list(node);
    CHECK(list != NULL);
    sl.hv = PROTO_HTTP10;
    sl.rc = REASON_OK;
    CHECK_INT(create_http_response(empty, list, sl), 0);
    memset(out, 0, sizeof(out));
    CHECK_INT(process_http_response(out, empty, sizeof(out)), 0);
    CHECK_STR(out, "HTTP/1.0 200 OK\r\nServer: Maya\r\n\r\n");
    CHECK_INT(empty->message_body_size, 0);

    memset(&rline, 0, sizeof(rline));
    rline.method = HTTP_METHOD_GET;
    rline.http_version = PROTO_HTTP11;
    strcpy(rline.request_URI, "/test");
    CHECK_INT(create_http_request(req, NULL, rline), 0);
    CHECK_INT(req->req_line.method, HTTP_METHOD_GET);
    CHECK_INT(req->req_line.http_version, PROTO_HTTP11);
    CHECK_STR(req->req_line.request_URI, "/test");
    CHECK_INT(create_http_request(NULL, NULL, rline), -1);
    CHECK_INT(create_http_response(NULL, NULL, sl), -1);

    delete_http_request(req);
    delete_http_response(resp);
    delete_http_response(empty);
}

static void test_error_messages(void)
{
    int codes[] = {400, 403, 404, 413, 500, 501};
    size_t i;

    for (i = 0; i < sizeof(codes) / sizeof(codes[0]); ++i)
    {
        http_response_t *resp = init_http_response();
        http_header_node_t *ct;
        http_header_node_t *cl;
        CHECK(resp != NULL);
        CHECK_INT(create_error_message(resp, codes[i], SET_MSG_BODY), 0);
        CHECK_INT(resp->sl.rc, codes[i]);
        CHECK(resp->message_body_size > 0);
        CHECK(resp->error_message != NULL);
        ct = find_response_header(resp, http_entity_header, ENTITY_HEADER_CONTENT_TYPE);
        cl = find_response_header(resp, http_entity_header, ENTITY_HEADER_CONTENT_LENGTH);
        CHECK(ct != NULL);
        CHECK(cl != NULL);
        if (ct != NULL)
            CHECK_STR(ct->http_header_value, "text/html");
        if (cl != NULL)
        {
            char expected[32];
            snprintf(expected, sizeof(expected), "%ld", resp->message_body_size);
            CHECK_STR(cl->http_header_value, expected);
        }
        delete_http_response(resp);
    }

    {
        http_response_t *resp = init_http_response();
        CHECK(resp != NULL);
        CHECK_INT(create_error_message(resp, REASON_NOT_FOUND, NO_MSG_BODY), 0);
        CHECK_INT(resp->message_body_size, 0);
        CHECK(resp->error_message == NULL);
        CHECK(find_response_header(resp, http_entity_header, ENTITY_HEADER_CONTENT_TYPE) != NULL);
        CHECK(find_response_header(resp, http_entity_header, ENTITY_HEADER_CONTENT_LENGTH) == NULL);
        delete_http_response(resp);
    }

    CHECK_INT(create_error_message(NULL, 404, SET_MSG_BODY), 1);
    {
        http_response_t *resp = init_http_response();
        CHECK_INT(create_error_message(resp, 999, SET_MSG_BODY), 1);
        CHECK_INT(add_error_message(resp, NULL, SET_MSG_BODY), -1);
        CHECK_INT(add_error_message(NULL, "err", SET_MSG_BODY), -1);
        delete_http_response(resp);
    }
}

static void test_file_and_socket_helpers(void)
{
    FILE *f = tmpfile();
    FILE *f2 = tmpfile();
    int fd;
    int fd2;
    char date[DATE_HEADER_MAX_LENGTH];
    char buf[64];
    http_response_t *resp;
    http_header_node_t *node;
    char content[] = "hello";
    int sv[2];

    CHECK(f != NULL);
    CHECK(f2 != NULL);
    if (f == NULL || f2 == NULL)
        return;
    CHECK_INT((int)fwrite(content, 1, sizeof(content) - 1, f), (int)(sizeof(content) - 1));
    fflush(f);
    fd = fileno(f);
    rewind(f);
    CHECK_INT(get_file_size(fd), (long)(sizeof(content) - 1));
    CHECK_INT(lseek(fd, 0, SEEK_CUR), 0);
    CHECK_INT(get_file_size(-1), -1);

    CHECK_INT(get_file_MIME_type("index.html"), ENTITY_HEADER_CONTENT_TEXT_HTML);
    CHECK_INT(get_file_MIME_type("picture.JPG"), ENTITY_HEADER_CONTENT_IMAGE_JPG);
    CHECK_INT(get_file_MIME_type("doc.pdf"), ENTITY_HEADER_CONTENT_APPLICATION_PDF);
    CHECK_INT(get_file_MIME_type("img.png"), ENTITY_HEADER_CONTENT_IMAGE_PNG);
    CHECK_INT(get_file_MIME_type("video.mpeg"), ENTITY_HEADER_CONTENT_VIDEO_MPEG);
    CHECK_INT(get_file_MIME_type("style.css"), ENTITY_HEADER_CONTENT_TEXT_CSS);
    CHECK_INT(get_file_MIME_type("app.js"), ENTITY_HEADER_CONTENT_APPLICATION_JAVASCRIPT);
    CHECK_INT(get_file_MIME_type("APP.JS"), ENTITY_HEADER_CONTENT_APPLICATION_JAVASCRIPT);
    CHECK_INT(get_file_MIME_type("file.jpeg"), INVALID_ENTITY_HEADER_MIME);
    CHECK_INT(get_file_MIME_type("file.mpegx"), INVALID_ENTITY_HEADER_MIME);
    CHECK_INT(get_file_MIME_type("noext"), INVALID_ENTITY_HEADER_MIME);
    CHECK_INT(get_file_MIME_type(NULL), INVALID_ENTITY_HEADER_MIME);

    CHECK_INT(file_MIME_type_to_str(buf, "a.html", sizeof(buf)), 0);
    CHECK_STR(buf, "text/html");
    CHECK_INT(file_MIME_type_to_str(buf, "a.js", sizeof(buf)), 0);
    CHECK_STR(buf, "application/javascript");
    CHECK_INT(file_MIME_type_to_str(buf, "a.unknown", sizeof(buf)), -1);
    CHECK_INT(file_MIME_type_to_str(buf, "a.html", 4), -1);
    CHECK_INT(file_MIME_type_to_str(NULL, "a.html", sizeof(buf)), -1);

    resp = init_http_response();
    CHECK(resp != NULL);
    CHECK_INT(add_file_as_message_body(resp, fd, "index.html", SET_MSG_BODY), 0);
    CHECK_INT(resp->message_body_size, 5);
    node = find_response_header(resp, http_entity_header, ENTITY_HEADER_CONTENT_TYPE);
    CHECK(node != NULL);
    if (node != NULL)
        CHECK_STR(node->http_header_value, "text/html");
    node = find_response_header(resp, http_entity_header, ENTITY_HEADER_CONTENT_LENGTH);
    CHECK(node != NULL);
    if (node != NULL)
        CHECK_STR(node->http_header_value, "5");
    delete_http_response(resp);

    resp = init_http_response();
    CHECK(resp != NULL);
    CHECK_INT(add_file_as_message_body(resp, fd, "app.js", SET_MSG_BODY), 0);
    node = find_response_header(resp, http_entity_header, ENTITY_HEADER_CONTENT_TYPE);
    CHECK(node != NULL);
    if (node != NULL)
        CHECK_STR(node->http_header_value, "application/javascript");
    delete_http_response(resp);

    resp = init_http_response();
    CHECK(resp != NULL);
    CHECK_INT(add_file_as_message_body(resp, fd, "index.html", NO_MSG_BODY), 0);
    CHECK_INT(resp->message_body_size, 0);
    CHECK(find_response_header(resp, http_entity_header, ENTITY_HEADER_CONTENT_TYPE) != NULL);
    CHECK(find_response_header(resp, http_entity_header, ENTITY_HEADER_CONTENT_LENGTH) == NULL);
    delete_http_response(resp);

    resp = init_http_response();
    CHECK_INT(add_file_as_message_body(resp, -1, "index.html", SET_MSG_BODY), -1);
    CHECK_INT(add_file_as_message_body(resp, fd, "index.unknown", SET_MSG_BODY), -1);
    delete_http_response(resp);

    CHECK_INT(get_current_date_str(date), 0);
    CHECK(strlen(date) > 20);
    CHECK(strchr(date, ',') != NULL);
    CHECK(strstr(date, " GMT") != NULL);
    CHECK_INT(get_current_date_str(NULL), 1);

    if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) == 0)
    {
        resp = init_http_response();
        CHECK(resp != NULL);
        CHECK_INT((int)write(sv[0], "abc", 3), 3);
        CHECK_INT(read_message_body_from_socket(resp, sv[1], SET_MSG_BODY), 0);
        CHECK_INT(resp->message_body_size, 3);
        CHECK_INT(memcmp(resp->message_body, "abc", 3), 0);
        node = find_response_header(resp, http_entity_header, ENTITY_HEADER_CONTENT_LENGTH);
        CHECK(node != NULL);
        if (node != NULL)
            CHECK_STR(node->http_header_value, "3");
        delete_http_response(resp);
        close(sv[0]);
        close(sv[1]);
    }
    else
    {
        CHECK(0);
    }

    {
        http_response_t *r = init_http_response();
        CHECK_INT(read_message_body_from_socket(r, -1, SET_MSG_BODY), -1);
        CHECK_INT(read_message_body_from_socket(NULL, 0, SET_MSG_BODY), -1);
        delete_http_response(r);
    }

    fd2 = fileno(f2);
    (void)fd2;
    fclose(f);
    fclose(f2);
}

static void test_print_request(void)
{
    http_request_t *req = init_http_request();
    char raw[] = "GET / HTTP/1.1\r\nHost: example.com\r\n\r\n";
    int saved_stdout;
    int devnull;

    CHECK(req != NULL);
    CHECK_INT(process_http_data(req, raw), 0);
    saved_stdout = dup(STDOUT_FILENO);
    devnull = open("/dev/null", O_WRONLY);
    CHECK(saved_stdout >= 0);
    CHECK(devnull >= 0);
    if (saved_stdout >= 0 && devnull >= 0)
    {
        fflush(stdout);
        dup2(devnull, STDOUT_FILENO);
        print_request(req);
        print_request(NULL);
        fflush(stdout);
        dup2(saved_stdout, STDOUT_FILENO);
    }
    if (saved_stdout >= 0)
        close(saved_stdout);
    if (devnull >= 0)
        close(devnull);
    delete_http_request(req);
}

int main(void)
{
    test_http_methods();
    test_http_protocol();
    test_reason_and_status();
    test_header_string_tables();
    test_content_type_helpers();
    test_header_line_parsing();
    test_request_line_parsing();
    test_process_http_data();
    test_header_nodes_and_list();
    test_http_request_response_api();
    test_error_messages();
    test_file_and_socket_helpers();
    test_print_request();

    if (failures == 0)
    {
        printf("All HTTP tests passed\n");
        return 0;
    }
    fprintf(stderr, "%d test(s) failed\n", failures);
    return 1;
}
