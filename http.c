#include "http.h"
#include <time.h>
#include <ctype.h>
#include <strings.h>
// Based on RFC 2616
// https://datatracker.ietf.org/doc/html/rfc2616

#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))

/* General */

static const char *http_protocol_version[] =
{
    #define XX(num, name, proto_str) #proto_str,
    HTTP_PROTOCOL(XX)
    #undef XX
};
static char *reason_code_name[] =
{
    #define XX(num, name, reason_code_str) #reason_code_str,
    HTTP_REASON_CODE(XX)
    #undef XX
};

static char *content_type_str[] =
{
    #define XX(num, name, content_type_str) #content_type_str,
    HTTP_CONTENT_TYPE(XX)
    #undef XX
};
static char *general_header_str[] =
{
    #define XX(num, name, general_header_str) #general_header_str,
    HTTP_GENERAL_HEADER(XX)
    #undef XX
};
static char *file_ext[] = {".html", ".jpg", ".pdf", ".png", ".mpeg", ".css", ".js", NULL};

static char* response_header_str[] =
{
    #define XX(num, name, response_header_str) #response_header_str,
    HTTP_RESPONSE_HEADER(XX)
    #undef XX
};

// the following is used in both request and response

static char* entity_header_str[] =
{
    #define XX(num, name, entity_header_str) #entity_header_str,
    HTTP_ENTITY_HEADER(XX)
    #undef XX
};

static char* request_header_str[] =
{
    #define XX(num, name, request_header_str) #request_header_str,
    HTTP_REQUEST_HEADER(XX)
    #undef XX
};
static char* http_method_str[] =
{
    #define XX(num, name, http_method_str) #http_method_str,
    HTTP_METHOD(XX)
    #undef XX
};

// errors

static char* bad_request_error = "<html><body><head><title>400 Bad Request</title></head><center><h1> 400 Bad Request <h1></center></body></html>\n";
static char* not_found_error = "<html><body><head><title>404 Not Found</title></head><center><h1> 404 Not Found <h1></center></body></html>\n";
static char* internal_error = "<html><body><head><title>500 Internal Error</title></head><center><h1> 500 Internal Error <h1></center></body></html>\n";
static char* not_implemented_error = "<html><body><head><title>501 Not Implemented</title></head><center><h1> 501 Not Implemented <h1></center></body></html>\n";
static char* forbidden_error = "<html><body><head><title>403 Forbidden</title></head><center><h1> 403 Forbidden <h1></center></body></html>\n";
static char* entity_too_large_error = "<html><body><head><title>413 Entity Too Large</title></head><center><h1> 413 Entity Too Large <h1></center></body></html>\n";
// According to RFC2616 a method must be case sensitive
// Implies that the passing string is null terminated, but doesn't verify if there is '\0' at the end position
// A caller must take care about null terminating

http_method_t str_to_http_method(const char *sval)
{
    if (sval == NULL)
        return INVALID_METHOD;

    switch (sval[0])
    {
        case 'C':
            switch (sval[1])
            {
                case 'O':
                    switch (sval[2])
                    {
                        case 'N':
                            switch (sval[3])
                            {
                                case 'N':
                                    switch (sval[4])
                                    {
                                        case 'E':
                                            switch (sval[5])
                                            {
                                                case 'C':
                                                    switch (sval[6])
                                                    {
                                                        case 'T':
                                                            if (sval[7] != '\0')
                                                                return INVALID_METHOD;
                                                            return HTTP_METHOD_CONNECT;
                                                        default:
                                                            return INVALID_METHOD;
                                                    }
                                                default:
                                                    return INVALID_METHOD;
                                            }
                                        default:
                                            return INVALID_METHOD;
                                    }
                                default:
                                    return INVALID_METHOD;
                            }
                        default:
                            return INVALID_METHOD;
                    }
                default:
                    return INVALID_METHOD;
            }
        case 'D':
            switch (sval[1])
            {
                case 'E':
                    switch (sval[2])
                    {
                        case 'L':
                            switch (sval[3])
                            {
                                case 'E':
                                    switch (sval[4])
                                    {
                                        case 'T':
                                            switch (sval[5])
                                            {
                                                case 'E':
                                                    if (sval[6] != '\0')
                                                        return INVALID_METHOD;
                                                    return HTTP_METHOD_DELETE;
                                                default:
                                                    return INVALID_METHOD;
                                            }
                                        default:
                                            return INVALID_METHOD;
                                    }
                                default:
                                    return INVALID_METHOD;
                            }
                        default:
                            return INVALID_METHOD;
                    }
                default:
                    return INVALID_METHOD;
            }
        case 'G':
            switch (sval[1])
            {
                case 'E':
                    switch (sval[2])
                    {
                        case 'T':
                            if (sval[3] != '\0')
                                return INVALID_METHOD;
                            return HTTP_METHOD_GET;
                        default:
                            return INVALID_METHOD;
                    }
                default:
                    return INVALID_METHOD;
            }
        case 'H':
            switch (sval[1])
            {
                case 'E':
                    switch (sval[2])
                    {
                        case 'A':
                            switch (sval[3])
                            {
                                case 'D':
                                    if (sval[4] != '\0')
                                        return INVALID_METHOD;
                                    return HTTP_METHOD_HEAD;
                                default:
                                    return INVALID_METHOD;
                            }
                        default:
                            return INVALID_METHOD;
                    }
                default:
                    return INVALID_METHOD;
            }
        case 'O':
            switch (sval[1])
            {
                case 'P':
                    switch (sval[2])
                    {
                        case 'T':
                            switch (sval[3])
                            {
                                case 'I':
                                    switch (sval[4])
                                    {
                                        case 'O':
                                            switch (sval[5])
                                            {
                                                case 'N':
                                                    switch (sval[6])
                                                    {
                                                        case 'S':
                                                            if (sval[7] != '\0')
                                                                return INVALID_METHOD;
                                                            return HTTP_METHOD_OPTIONS;
                                                        default:
                                                            return INVALID_METHOD;
                                                    }
                                                default:
                                                    return INVALID_METHOD;
                                            }
                                        default:
                                            return INVALID_METHOD;
                                    }
                                default:
                                    return INVALID_METHOD;
                            }
                        default:
                            return INVALID_METHOD;
                    }
                default:
                    return INVALID_METHOD;
            }
        case 'P':
            switch (sval[1])
            {
                case 'A':
                    switch (sval[2])
                    {
                        case 'T':
                            switch (sval[3])
                            {
                                case 'C':
                                    switch (sval[4])
                                    {
                                        case 'H':
                                            if (sval[5] != '\0')
                                                return INVALID_METHOD;
                                            return HTTP_METHOD_PATCH;
                                        default:
                                            return INVALID_METHOD;
                                    }
                                default:
                                    return INVALID_METHOD;
                            }
                        default:
                            return INVALID_METHOD;
                    }
                case 'O':
                    switch (sval[2])
                    {
                        case 'S':
                            switch (sval[3])
                            {
                                case 'T':
                                    if (sval[4] != '\0')
                                        return INVALID_METHOD;
                                    return HTTP_METHOD_POST;
                                default:
                                    return INVALID_METHOD;
                            }
                        default:
                            return INVALID_METHOD;
                    }
                case 'U':
                    switch (sval[2])
                    {
                        case 'T':
                            if (sval[3] != '\0')
                                return INVALID_METHOD;
                            return HTTP_METHOD_PUT;
                        default:
                            return INVALID_METHOD;
                    }
                default:
                    return INVALID_METHOD;
            }
        case 'T':
            switch (sval[1])
            {
                case 'R':
                    switch (sval[2])
                    {
                        case 'A':
                            switch (sval[3])
                            {
                                case 'C':
                                    switch (sval[4])
                                    {
                                        case 'E':
                                            if (sval[5] != '\0')
                                                return INVALID_METHOD;
                                            return HTTP_METHOD_TRACE;
                                        default:
                                            return INVALID_METHOD;
                                    }
                                default:
                                    return INVALID_METHOD;
                            }
                        default:
                            return INVALID_METHOD;
                    }
                default:
                    return INVALID_METHOD;
            }
        default:
            return INVALID_METHOD;
    }
}

http_protocol_version_t str_to_http_protocol(const char *sval)
{
    if (sval == NULL)
        return INVALID_PROTO;

    switch (sval[0])
    {
        case 'H':
            switch (sval[1])
            {
                case 'T':
                    switch (sval[2])
                    {
                        case 'T':
                            switch (sval[3])
                            {
                                case 'P':
                                    switch (sval[4])
                                    {
                                        case '/':
                                            switch (sval[5])
                                            {
                                                case '1':
                                                    switch (sval[6])
                                                    {
                                                        case '.':
                                                            switch (sval[7])
                                                            {
                                                                case '0':
                                                                    if (sval[8] != '\0')
                                                                        return INVALID_PROTO;
                                                                    return PROTO_HTTP10;
                                                                case '1':
                                                                    if (sval[8] != '\0')
                                                                        return INVALID_PROTO;
                                                                    return PROTO_HTTP11;
                                                                default:
                                                                    return INVALID_PROTO;
                                                            }
                                                        default:
                                                            return INVALID_PROTO;
                                                    }
                                                default:
                                                    return INVALID_PROTO;
                                            }
                                        default:
                                            return INVALID_PROTO;
                                    }
                                default:
                                    return INVALID_PROTO;
                            }
                        default:
                            return INVALID_PROTO;
                    }
                default:
                    return INVALID_PROTO;
            }
        default:
            return INVALID_PROTO;
    }
}

// convert content_type into string
// It is for supported MIMEs, you must adjust CONTENT_TYPE_MAX_LENGTH for new implemented types

int content_type_to_str(char *str, http_entity_header_content_type_t ct, unsigned char str_len)
{
    const char *src;
    int n;

    if (str == NULL)
        return 1;
    if (str_len == 0)
        return 2;

    switch (ct)
    {
    case ENTITY_HEADER_CONTENT_TEXT_HTML:
        src = content_type_str[0];
        break;
    case ENTITY_HEADER_CONTENT_IMAGE_JPG:
        src = content_type_str[1];
        break;
    case ENTITY_HEADER_CONTENT_APPLICATION_PDF:
        src = content_type_str[2];
        break;
    case ENTITY_HEADER_CONTENT_IMAGE_PNG:
        src = content_type_str[3];
        break;
    case ENTITY_HEADER_CONTENT_VIDEO_MPEG:
        src = content_type_str[4];
        break;
    case ENTITY_HEADER_CONTENT_TEXT_CSS:
        src = content_type_str[5];
        break;
    case ENTITY_HEADER_CONTENT_APPLICATION_JAVASCRIPT:
        src = content_type_str[6];
        break;
    default:
        return 1;
    }

    n = snprintf(str, str_len, "%s", src);
    if (n < 0 || (size_t)n >= str_len)
        return 2;
    return 0;
}
// converts http code enumeration into c string
int http_protocol_code_to_str(char *str, http_protocol_version_t rt, unsigned char str_len)
{
    const char *src;
    int n;

    if (str == NULL)
        return 1;
    if (str_len == 0)
        return 2;

    switch (rt)
    {
    case PROTO_HTTP10:
        src = http_protocol_version[0];
        break;
    case PROTO_HTTP11:
        src = http_protocol_version[1];
        break;
    default:
        return 1;
    }

    n = snprintf(str, str_len, "%s", src);
    if (n < 0 || (size_t)n >= str_len)
        return 2;
    return 0;
}

// convert reason code into string, ie 404 -> Not Found
int reason_code_to_str(char *str, http_reason_code_t rt, unsigned char str_len)
{
    const char *src;
    int n;

    if (str == NULL)
        return 1;
    if (str_len == 0)
        return 2;

    switch (rt)
    {
    case REASON_OK:
        src = reason_code_name[0];
        break;
    case REASON_BAD_REQUEST:
        src = reason_code_name[1];
        break;
    case REASON_NOT_FOUND:
        src = reason_code_name[2];
        break;
    case REASON_ENTITY_TOO_LARGE:
        src = reason_code_name[3];
        break;
    case REASON_INTERNAL_ERROR:
        src = reason_code_name[4];
        break;
    case REASON_NOT_IMPLEMENTED:
        src = reason_code_name[5];
        break;
    case REASON_FORBIDDEN:
        src = reason_code_name[6];
        break;
    default:
        return 1;
    }

    n = snprintf(str, str_len, "%s", src);
    if (n < 0 || (size_t)n >= str_len)
        return 2;
    return 0;
}


http_general_header_t str_to_http_general_header(const char *gh)
{
    if (gh == NULL)
        return INVALID_GENERAL_HEADER;

    switch (gh[0])
    {
        case 'C':
        case 'c':
            switch (gh[1])
            {
                case 'A':
                case 'a':
                    switch (gh[2])
                    {
                        case 'C':
                        case 'c':
                            switch (gh[3])
                            {
                                case 'H':
                                case 'h':
                                    switch (gh[4])
                                    {
                                        case 'E':
                                        case 'e':
                                            switch (gh[5])
                                            {
                                                case '-':
                                                    switch (gh[6])
                                                    {
                                                        case 'C':
                                                        case 'c':
                                                            switch (gh[7])
                                                            {
                                                                case 'O':
                                                                case 'o':
                                                                    switch (gh[8])
                                                                    {
                                                                        case 'N':
                                                                        case 'n':
                                                                            switch (gh[9])
                                                                            {
                                                                                case 'T':
                                                                                case 't':
                                                                                    switch (gh[10])
                                                                                    {
                                                                                        case 'R':
                                                                                        case 'r':
                                                                                            switch (gh[11])
                                                                                            {
                                                                                                case 'O':
                                                                                                case 'o':
                                                                                                    switch (gh[12])
                                                                                                    {
                                                                                                        case 'L':
                                                                                                        case 'l':
                                                                                                            if (gh[13] != '\0')
                                                                                                                return INVALID_GENERAL_HEADER;
                                                                                                            return GENERAL_HEADER_CACHE_CONTROL;
                                                                                                        default:
                                                                                                            return INVALID_GENERAL_HEADER;
                                                                                                    }
                                                                                                default:
                                                                                                    return INVALID_GENERAL_HEADER;
                                                                                            }
                                                                                        default:
                                                                                            return INVALID_GENERAL_HEADER;
                                                                                    }
                                                                                default:
                                                                                    return INVALID_GENERAL_HEADER;
                                                                            }
                                                                        default:
                                                                            return INVALID_GENERAL_HEADER;
                                                                    }
                                                                default:
                                                                    return INVALID_GENERAL_HEADER;
                                                            }
                                                        default:
                                                            return INVALID_GENERAL_HEADER;
                                                    }
                                                default:
                                                    return INVALID_GENERAL_HEADER;
                                            }
                                        default:
                                            return INVALID_GENERAL_HEADER;
                                    }
                                default:
                                    return INVALID_GENERAL_HEADER;
                            }
                        default:
                            return INVALID_GENERAL_HEADER;
                    }
                case 'O':
                case 'o':
                    switch (gh[2])
                    {
                        case 'N':
                        case 'n':
                            switch (gh[3])
                            {
                                case 'N':
                                case 'n':
                                    switch (gh[4])
                                    {
                                        case 'E':
                                        case 'e':
                                            switch (gh[5])
                                            {
                                                case 'C':
                                                case 'c':
                                                    switch (gh[6])
                                                    {
                                                        case 'T':
                                                        case 't':
                                                            switch (gh[7])
                                                            {
                                                                case 'I':
                                                                case 'i':
                                                                    switch (gh[8])
                                                                    {
                                                                        case 'O':
                                                                        case 'o':
                                                                            switch (gh[9])
                                                                            {
                                                                                case 'N':
                                                                                case 'n':
                                                                                    if (gh[10] != '\0')
                                                                                        return INVALID_GENERAL_HEADER;
                                                                                    return GENERAL_HEADER_CONNECTION;
                                                                                default:
                                                                                    return INVALID_GENERAL_HEADER;
                                                                            }
                                                                        default:
                                                                            return INVALID_GENERAL_HEADER;
                                                                    }
                                                                default:
                                                                    return INVALID_GENERAL_HEADER;
                                                            }
                                                        default:
                                                            return INVALID_GENERAL_HEADER;
                                                    }
                                                default:
                                                    return INVALID_GENERAL_HEADER;
                                            }
                                        default:
                                            return INVALID_GENERAL_HEADER;
                                    }
                                default:
                                    return INVALID_GENERAL_HEADER;
                            }
                        default:
                            return INVALID_GENERAL_HEADER;
                    }
                default:
                    return INVALID_GENERAL_HEADER;
            }
        case 'D':
        case 'd':
            switch (gh[1])
            {
                case 'A':
                case 'a':
                    switch (gh[2])
                    {
                        case 'T':
                        case 't':
                            switch (gh[3])
                            {
                                case 'E':
                                case 'e':
                                    if (gh[4] != '\0')
                                        return INVALID_GENERAL_HEADER;
                                    return GENERAL_HEADER_DATE;
                                default:
                                    return INVALID_GENERAL_HEADER;
                            }
                        default:
                            return INVALID_GENERAL_HEADER;
                    }
                default:
                    return INVALID_GENERAL_HEADER;
            }
        case 'P':
        case 'p':
            switch (gh[1])
            {
                case 'R':
                case 'r':
                    switch (gh[2])
                    {
                        case 'A':
                        case 'a':
                            switch (gh[3])
                            {
                                case 'G':
                                case 'g':
                                    switch (gh[4])
                                    {
                                        case 'M':
                                        case 'm':
                                            switch (gh[5])
                                            {
                                                case 'A':
                                                case 'a':
                                                    if (gh[6] != '\0')
                                                        return INVALID_GENERAL_HEADER;
                                                    return GENERAL_HEADER_PRAGMA;
                                                default:
                                                    return INVALID_GENERAL_HEADER;
                                            }
                                        default:
                                            return INVALID_GENERAL_HEADER;
                                    }
                                default:
                                    return INVALID_GENERAL_HEADER;
                            }
                        default:
                            return INVALID_GENERAL_HEADER;
                    }
                default:
                    return INVALID_GENERAL_HEADER;
            }
        case 'T':
        case 't':
            switch (gh[1])
            {
                case 'R':
                case 'r':
                    switch (gh[2])
                    {
                        case 'A':
                        case 'a':
                            switch (gh[3])
                            {
                                case 'I':
                                case 'i':
                                    switch (gh[4])
                                    {
                                        case 'L':
                                        case 'l':
                                            switch (gh[5])
                                            {
                                                case 'E':
                                                case 'e':
                                                    switch (gh[6])
                                                    {
                                                        case 'R':
                                                        case 'r':
                                                            if (gh[7] != '\0')
                                                                return INVALID_GENERAL_HEADER;
                                                            return GENERAL_HEADER_TRAILER;
                                                        default:
                                                            return INVALID_GENERAL_HEADER;
                                                    }
                                                default:
                                                    return INVALID_GENERAL_HEADER;
                                            }
                                        default:
                                            return INVALID_GENERAL_HEADER;
                                    }
                                case 'N':
                                case 'n':
                                    switch (gh[4])
                                    {
                                        case 'S':
                                        case 's':
                                            switch (gh[5])
                                            {
                                                case 'F':
                                                case 'f':
                                                    switch (gh[6])
                                                    {
                                                        case 'E':
                                                        case 'e':
                                                            switch (gh[7])
                                                            {
                                                                case 'R':
                                                                case 'r':
                                                                    switch (gh[8])
                                                                    {
                                                                        case '-':
                                                                            switch (gh[9])
                                                                            {
                                                                                case 'E':
                                                                                case 'e':
                                                                                    switch (gh[10])
                                                                                    {
                                                                                        case 'N':
                                                                                        case 'n':
                                                                                            switch (gh[11])
                                                                                            {
                                                                                                case 'C':
                                                                                                case 'c':
                                                                                                    switch (gh[12])
                                                                                                    {
                                                                                                        case 'O':
                                                                                                        case 'o':
                                                                                                            switch (gh[13])
                                                                                                            {
                                                                                                                case 'D':
                                                                                                                case 'd':
                                                                                                                    switch (gh[14])
                                                                                                                    {
                                                                                                                        case 'I':
                                                                                                                        case 'i':
                                                                                                                            switch (gh[15])
                                                                                                                            {
                                                                                                                                case 'N':
                                                                                                                                case 'n':
                                                                                                                                    switch (gh[16])
                                                                                                                                    {
                                                                                                                                        case 'G':
                                                                                                                                        case 'g':
                                                                                                                                            if (gh[17] != '\0')
                                                                                                                                                return INVALID_GENERAL_HEADER;
                                                                                                                                            return GENERAL_HEADER_TRANSFER_ENCODING;
                                                                                                                                        default:
                                                                                                                                            return INVALID_GENERAL_HEADER;
                                                                                                                                    }
                                                                                                                                default:
                                                                                                                                    return INVALID_GENERAL_HEADER;
                                                                                                                            }
                                                                                                                        default:
                                                                                                                            return INVALID_GENERAL_HEADER;
                                                                                                                    }
                                                                                                                default:
                                                                                                                    return INVALID_GENERAL_HEADER;
                                                                                                            }
                                                                                                        default:
                                                                                                            return INVALID_GENERAL_HEADER;
                                                                                                    }
                                                                                                default:
                                                                                                    return INVALID_GENERAL_HEADER;
                                                                                            }
                                                                                        default:
                                                                                            return INVALID_GENERAL_HEADER;
                                                                                    }
                                                                                default:
                                                                                    return INVALID_GENERAL_HEADER;
                                                                            }
                                                                        default:
                                                                            return INVALID_GENERAL_HEADER;
                                                                    }
                                                                default:
                                                                    return INVALID_GENERAL_HEADER;
                                                            }
                                                        default:
                                                            return INVALID_GENERAL_HEADER;
                                                    }
                                                default:
                                                    return INVALID_GENERAL_HEADER;
                                            }
                                        default:
                                            return INVALID_GENERAL_HEADER;
                                    }
                                default:
                                    return INVALID_GENERAL_HEADER;
                            }
                        default:
                            return INVALID_GENERAL_HEADER;
                    }
                default:
                    return INVALID_GENERAL_HEADER;
            }
        case 'U':
        case 'u':
            switch (gh[1])
            {
                case 'P':
                case 'p':
                    switch (gh[2])
                    {
                        case 'G':
                        case 'g':
                            switch (gh[3])
                            {
                                case 'R':
                                case 'r':
                                    switch (gh[4])
                                    {
                                        case 'A':
                                        case 'a':
                                            switch (gh[5])
                                            {
                                                case 'D':
                                                case 'd':
                                                    switch (gh[6])
                                                    {
                                                        case 'E':
                                                        case 'e':
                                                            if (gh[7] != '\0')
                                                                return INVALID_GENERAL_HEADER;
                                                            return GENERAL_HEADER_UPGRADE;
                                                        default:
                                                            return INVALID_GENERAL_HEADER;
                                                    }
                                                default:
                                                    return INVALID_GENERAL_HEADER;
                                            }
                                        default:
                                            return INVALID_GENERAL_HEADER;
                                    }
                                default:
                                    return INVALID_GENERAL_HEADER;
                            }
                        default:
                            return INVALID_GENERAL_HEADER;
                    }
                default:
                    return INVALID_GENERAL_HEADER;
            }
        case 'V':
        case 'v':
            switch (gh[1])
            {
                case 'I':
                case 'i':
                    switch (gh[2])
                    {
                        case 'A':
                        case 'a':
                            if (gh[3] != '\0')
                                return INVALID_GENERAL_HEADER;
                            return GENERAL_HEADER_VIA;
                        default:
                            return INVALID_GENERAL_HEADER;
                    }
                default:
                    return INVALID_GENERAL_HEADER;
            }
        case 'W':
        case 'w':
            switch (gh[1])
            {
                case 'A':
                case 'a':
                    switch (gh[2])
                    {
                        case 'R':
                        case 'r':
                            switch (gh[3])
                            {
                                case 'N':
                                case 'n':
                                    switch (gh[4])
                                    {
                                        case 'I':
                                        case 'i':
                                            switch (gh[5])
                                            {
                                                case 'N':
                                                case 'n':
                                                    switch (gh[6])
                                                    {
                                                        case 'G':
                                                        case 'g':
                                                            if (gh[7] != '\0')
                                                                return INVALID_GENERAL_HEADER;
                                                            return GENERAL_HEADER_WARNING;
                                                        default:
                                                            return INVALID_GENERAL_HEADER;
                                                    }
                                                default:
                                                    return INVALID_GENERAL_HEADER;
                                            }
                                        default:
                                            return INVALID_GENERAL_HEADER;
                                    }
                                default:
                                    return INVALID_GENERAL_HEADER;
                            }
                        default:
                            return INVALID_GENERAL_HEADER;
                    }
                default:
                    return INVALID_GENERAL_HEADER;
            }
        default:
            return INVALID_GENERAL_HEADER;
    }
}

http_entity_header_t str_to_http_entity_header(const char *eh)
{
    if (eh == NULL)
        return INVALID_ENTITY_HEADER;

    switch (eh[0])
    {
        case 'A':
        case 'a':
            switch (eh[1])
            {
                case 'L':
                case 'l':
                    switch (eh[2])
                    {
                        case 'L':
                        case 'l':
                            switch (eh[3])
                            {
                                case 'O':
                                case 'o':
                                    switch (eh[4])
                                    {
                                        case 'W':
                                        case 'w':
                                            if (eh[5] != '\0')
                                                return INVALID_ENTITY_HEADER;
                                            return ENTITY_HEADER_ALLOW;
                                        default:
                                            return INVALID_ENTITY_HEADER;
                                    }
                                default:
                                    return INVALID_ENTITY_HEADER;
                            }
                        default:
                            return INVALID_ENTITY_HEADER;
                    }
                default:
                    return INVALID_ENTITY_HEADER;
            }
        case 'C':
        case 'c':
            switch (eh[1])
            {
                case 'O':
                case 'o':
                    switch (eh[2])
                    {
                        case 'N':
                        case 'n':
                            switch (eh[3])
                            {
                                case 'T':
                                case 't':
                                    switch (eh[4])
                                    {
                                        case 'E':
                                        case 'e':
                                            switch (eh[5])
                                            {
                                                case 'N':
                                                case 'n':
                                                    switch (eh[6])
                                                    {
                                                        case 'T':
                                                        case 't':
                                                            switch (eh[7])
                                                            {
                                                                case '-':
                                                                    switch (eh[8])
                                                                    {
                                                                        case 'E':
                                                                        case 'e':
                                                                            switch (eh[9])
                                                                            {
                                                                                case 'N':
                                                                                case 'n':
                                                                                    switch (eh[10])
                                                                                    {
                                                                                        case 'C':
                                                                                        case 'c':
                                                                                            switch (eh[11])
                                                                                            {
                                                                                                case 'O':
                                                                                                case 'o':
                                                                                                    switch (eh[12])
                                                                                                    {
                                                                                                        case 'D':
                                                                                                        case 'd':
                                                                                                            switch (eh[13])
                                                                                                            {
                                                                                                                case 'I':
                                                                                                                case 'i':
                                                                                                                    switch (eh[14])
                                                                                                                    {
                                                                                                                        case 'N':
                                                                                                                        case 'n':
                                                                                                                            switch (eh[15])
                                                                                                                            {
                                                                                                                                case 'G':
                                                                                                                                case 'g':
                                                                                                                                    if (eh[16] != '\0')
                                                                                                                                        return INVALID_ENTITY_HEADER;
                                                                                                                                    return ENTITY_HEADER_CONTENT_ENCODING;
                                                                                                                                default:
                                                                                                                                    return INVALID_ENTITY_HEADER;
                                                                                                                            }
                                                                                                                        default:
                                                                                                                            return INVALID_ENTITY_HEADER;
                                                                                                                    }
                                                                                                                default:
                                                                                                                    return INVALID_ENTITY_HEADER;
                                                                                                            }
                                                                                                        default:
                                                                                                            return INVALID_ENTITY_HEADER;
                                                                                                    }
                                                                                                default:
                                                                                                    return INVALID_ENTITY_HEADER;
                                                                                            }
                                                                                        default:
                                                                                            return INVALID_ENTITY_HEADER;
                                                                                    }
                                                                                default:
                                                                                    return INVALID_ENTITY_HEADER;
                                                                            }
                                                                        case 'L':
                                                                        case 'l':
                                                                            switch (eh[9])
                                                                            {
                                                                                case 'A':
                                                                                case 'a':
                                                                                    switch (eh[10])
                                                                                    {
                                                                                        case 'N':
                                                                                        case 'n':
                                                                                            switch (eh[11])
                                                                                            {
                                                                                                case 'G':
                                                                                                case 'g':
                                                                                                    switch (eh[12])
                                                                                                    {
                                                                                                        case 'U':
                                                                                                        case 'u':
                                                                                                            switch (eh[13])
                                                                                                            {
                                                                                                                case 'A':
                                                                                                                case 'a':
                                                                                                                    switch (eh[14])
                                                                                                                    {
                                                                                                                        case 'G':
                                                                                                                        case 'g':
                                                                                                                            switch (eh[15])
                                                                                                                            {
                                                                                                                                case 'E':
                                                                                                                                case 'e':
                                                                                                                                    if (eh[16] != '\0')
                                                                                                                                        return INVALID_ENTITY_HEADER;
                                                                                                                                    return ENTITY_HEADER_CONTENT_LANGUAGE;
                                                                                                                                default:
                                                                                                                                    return INVALID_ENTITY_HEADER;
                                                                                                                            }
                                                                                                                        default:
                                                                                                                            return INVALID_ENTITY_HEADER;
                                                                                                                    }
                                                                                                                default:
                                                                                                                    return INVALID_ENTITY_HEADER;
                                                                                                            }
                                                                                                        default:
                                                                                                            return INVALID_ENTITY_HEADER;
                                                                                                    }
                                                                                                default:
                                                                                                    return INVALID_ENTITY_HEADER;
                                                                                            }
                                                                                        default:
                                                                                            return INVALID_ENTITY_HEADER;
                                                                                    }
                                                                                case 'E':
                                                                                case 'e':
                                                                                    switch (eh[10])
                                                                                    {
                                                                                        case 'N':
                                                                                        case 'n':
                                                                                            switch (eh[11])
                                                                                            {
                                                                                                case 'G':
                                                                                                case 'g':
                                                                                                    switch (eh[12])
                                                                                                    {
                                                                                                        case 'T':
                                                                                                        case 't':
                                                                                                            switch (eh[13])
                                                                                                            {
                                                                                                                case 'H':
                                                                                                                case 'h':
                                                                                                                    if (eh[14] != '\0')
                                                                                                                        return INVALID_ENTITY_HEADER;
                                                                                                                    return ENTITY_HEADER_CONTENT_LENGTH;
                                                                                                                default:
                                                                                                                    return INVALID_ENTITY_HEADER;
                                                                                                            }
                                                                                                        default:
                                                                                                            return INVALID_ENTITY_HEADER;
                                                                                                    }
                                                                                                default:
                                                                                                    return INVALID_ENTITY_HEADER;
                                                                                            }
                                                                                        default:
                                                                                            return INVALID_ENTITY_HEADER;
                                                                                    }
                                                                                case 'O':
                                                                                case 'o':
                                                                                    switch (eh[10])
                                                                                    {
                                                                                        case 'C':
                                                                                        case 'c':
                                                                                            switch (eh[11])
                                                                                            {
                                                                                                case 'A':
                                                                                                case 'a':
                                                                                                    switch (eh[12])
                                                                                                    {
                                                                                                        case 'T':
                                                                                                        case 't':
                                                                                                            switch (eh[13])
                                                                                                            {
                                                                                                                case 'I':
                                                                                                                case 'i':
                                                                                                                    switch (eh[14])
                                                                                                                    {
                                                                                                                        case 'O':
                                                                                                                        case 'o':
                                                                                                                            switch (eh[15])
                                                                                                                            {
                                                                                                                                case 'N':
                                                                                                                                case 'n':
                                                                                                                                    if (eh[16] != '\0')
                                                                                                                                        return INVALID_ENTITY_HEADER;
                                                                                                                                    return ENTITY_HEADER_CONTENT_LOCATION;
                                                                                                                                default:
                                                                                                                                    return INVALID_ENTITY_HEADER;
                                                                                                                            }
                                                                                                                        default:
                                                                                                                            return INVALID_ENTITY_HEADER;
                                                                                                                    }
                                                                                                                default:
                                                                                                                    return INVALID_ENTITY_HEADER;
                                                                                                            }
                                                                                                        default:
                                                                                                            return INVALID_ENTITY_HEADER;
                                                                                                    }
                                                                                                default:
                                                                                                    return INVALID_ENTITY_HEADER;
                                                                                            }
                                                                                        default:
                                                                                            return INVALID_ENTITY_HEADER;
                                                                                    }
                                                                                default:
                                                                                    return INVALID_ENTITY_HEADER;
                                                                            }
                                                                        case 'M':
                                                                        case 'm':
                                                                            switch (eh[9])
                                                                            {
                                                                                case 'D':
                                                                                case 'd':
                                                                                    switch (eh[10])
                                                                                    {
                                                                                        case '5':
                                                                                            if (eh[11] != '\0')
                                                                                                return INVALID_ENTITY_HEADER;
                                                                                            return ENTITY_HEADER_CONTENT_MD5;
                                                                                        default:
                                                                                            return INVALID_ENTITY_HEADER;
                                                                                    }
                                                                                default:
                                                                                    return INVALID_ENTITY_HEADER;
                                                                            }
                                                                        case 'R':
                                                                        case 'r':
                                                                            switch (eh[9])
                                                                            {
                                                                                case 'A':
                                                                                case 'a':
                                                                                    switch (eh[10])
                                                                                    {
                                                                                        case 'N':
                                                                                        case 'n':
                                                                                            switch (eh[11])
                                                                                            {
                                                                                                case 'G':
                                                                                                case 'g':
                                                                                                    switch (eh[12])
                                                                                                    {
                                                                                                        case 'E':
                                                                                                        case 'e':
                                                                                                            if (eh[13] != '\0')
                                                                                                                return INVALID_ENTITY_HEADER;
                                                                                                            return ENTITY_HEADER_CONTENT_RANGE;
                                                                                                        default:
                                                                                                            return INVALID_ENTITY_HEADER;
                                                                                                    }
                                                                                                default:
                                                                                                    return INVALID_ENTITY_HEADER;
                                                                                            }
                                                                                        default:
                                                                                            return INVALID_ENTITY_HEADER;
                                                                                    }
                                                                                default:
                                                                                    return INVALID_ENTITY_HEADER;
                                                                            }
                                                                        case 'T':
                                                                        case 't':
                                                                            switch (eh[9])
                                                                            {
                                                                                case 'Y':
                                                                                case 'y':
                                                                                    switch (eh[10])
                                                                                    {
                                                                                        case 'P':
                                                                                        case 'p':
                                                                                            switch (eh[11])
                                                                                            {
                                                                                                case 'E':
                                                                                                case 'e':
                                                                                                    if (eh[12] != '\0')
                                                                                                        return INVALID_ENTITY_HEADER;
                                                                                                    return ENTITY_HEADER_CONTENT_TYPE;
                                                                                                default:
                                                                                                    return INVALID_ENTITY_HEADER;
                                                                                            }
                                                                                        default:
                                                                                            return INVALID_ENTITY_HEADER;
                                                                                    }
                                                                                default:
                                                                                    return INVALID_ENTITY_HEADER;
                                                                            }
                                                                        default:
                                                                            return INVALID_ENTITY_HEADER;
                                                                    }
                                                                default:
                                                                    return INVALID_ENTITY_HEADER;
                                                            }
                                                        default:
                                                            return INVALID_ENTITY_HEADER;
                                                    }
                                                default:
                                                    return INVALID_ENTITY_HEADER;
                                            }
                                        default:
                                            return INVALID_ENTITY_HEADER;
                                    }
                                default:
                                    return INVALID_ENTITY_HEADER;
                            }
                        default:
                            return INVALID_ENTITY_HEADER;
                    }
                default:
                    return INVALID_ENTITY_HEADER;
            }
        case 'E':
        case 'e':
            switch (eh[1])
            {
                case 'X':
                case 'x':
                    switch (eh[2])
                    {
                        case 'P':
                        case 'p':
                            switch (eh[3])
                            {
                                case 'I':
                                case 'i':
                                    switch (eh[4])
                                    {
                                        case 'R':
                                        case 'r':
                                            switch (eh[5])
                                            {
                                                case 'E':
                                                case 'e':
                                                    switch (eh[6])
                                                    {
                                                        case 'S':
                                                        case 's':
                                                            if (eh[7] != '\0')
                                                                return INVALID_ENTITY_HEADER;
                                                            return ENTITY_HEADER_EXPIRES;
                                                        default:
                                                            return INVALID_ENTITY_HEADER;
                                                    }
                                                default:
                                                    return INVALID_ENTITY_HEADER;
                                            }
                                        default:
                                            return INVALID_ENTITY_HEADER;
                                    }
                                default:
                                    return INVALID_ENTITY_HEADER;
                            }
                        default:
                            return INVALID_ENTITY_HEADER;
                    }
                default:
                    return INVALID_ENTITY_HEADER;
            }
        case 'L':
        case 'l':
            switch (eh[1])
            {
                case 'A':
                case 'a':
                    switch (eh[2])
                    {
                        case 'S':
                        case 's':
                            switch (eh[3])
                            {
                                case 'T':
                                case 't':
                                    switch (eh[4])
                                    {
                                        case '-':
                                            switch (eh[5])
                                            {
                                                case 'M':
                                                case 'm':
                                                    switch (eh[6])
                                                    {
                                                        case 'O':
                                                        case 'o':
                                                            switch (eh[7])
                                                            {
                                                                case 'D':
                                                                case 'd':
                                                                    switch (eh[8])
                                                                    {
                                                                        case 'I':
                                                                        case 'i':
                                                                            switch (eh[9])
                                                                            {
                                                                                case 'F':
                                                                                case 'f':
                                                                                    switch (eh[10])
                                                                                    {
                                                                                        case 'I':
                                                                                        case 'i':
                                                                                            switch (eh[11])
                                                                                            {
                                                                                                case 'E':
                                                                                                case 'e':
                                                                                                    switch (eh[12])
                                                                                                    {
                                                                                                        case 'D':
                                                                                                        case 'd':
                                                                                                            if (eh[13] != '\0')
                                                                                                                return INVALID_ENTITY_HEADER;
                                                                                                            return ENTITY_HEADER_LAST_MODIFIED;
                                                                                                        default:
                                                                                                            return INVALID_ENTITY_HEADER;
                                                                                                    }
                                                                                                default:
                                                                                                    return INVALID_ENTITY_HEADER;
                                                                                            }
                                                                                        default:
                                                                                            return INVALID_ENTITY_HEADER;
                                                                                    }
                                                                                default:
                                                                                    return INVALID_ENTITY_HEADER;
                                                                            }
                                                                        default:
                                                                            return INVALID_ENTITY_HEADER;
                                                                    }
                                                                default:
                                                                    return INVALID_ENTITY_HEADER;
                                                            }
                                                        default:
                                                            return INVALID_ENTITY_HEADER;
                                                    }
                                                default:
                                                    return INVALID_ENTITY_HEADER;
                                            }
                                        default:
                                            return INVALID_ENTITY_HEADER;
                                    }
                                default:
                                    return INVALID_ENTITY_HEADER;
                            }
                        default:
                            return INVALID_ENTITY_HEADER;
                    }
                default:
                    return INVALID_ENTITY_HEADER;
            }
        default:
            return INVALID_ENTITY_HEADER;
    }
}

http_response_header_t str_to_http_response_header(const char *resph)
{
    if (resph == NULL)
        return INVALID_RESPONSE_HEADER;

    switch (resph[0])
    {
        case 'A':
        case 'a':
            switch (resph[1])
            {
                case 'C':
                case 'c':
                    switch (resph[2])
                    {
                        case 'C':
                        case 'c':
                            switch (resph[3])
                            {
                                case 'E':
                                case 'e':
                                    switch (resph[4])
                                    {
                                        case 'P':
                                        case 'p':
                                            switch (resph[5])
                                            {
                                                case 'T':
                                                case 't':
                                                    switch (resph[6])
                                                    {
                                                        case '-':
                                                            switch (resph[7])
                                                            {
                                                                case 'R':
                                                                case 'r':
                                                                    switch (resph[8])
                                                                    {
                                                                        case 'A':
                                                                        case 'a':
                                                                            switch (resph[9])
                                                                            {
                                                                                case 'N':
                                                                                case 'n':
                                                                                    switch (resph[10])
                                                                                    {
                                                                                        case 'G':
                                                                                        case 'g':
                                                                                            switch (resph[11])
                                                                                            {
                                                                                                case 'E':
                                                                                                case 'e':
                                                                                                    switch (resph[12])
                                                                                                    {
                                                                                                        case 'S':
                                                                                                        case 's':
                                                                                                            if (resph[13] != '\0')
                                                                                                                return INVALID_RESPONSE_HEADER;
                                                                                                            return RESPONSE_HEADER_ACCEPT_RANGES;
                                                                                                        default:
                                                                                                            return INVALID_RESPONSE_HEADER;
                                                                                                    }
                                                                                                default:
                                                                                                    return INVALID_RESPONSE_HEADER;
                                                                                            }
                                                                                        default:
                                                                                            return INVALID_RESPONSE_HEADER;
                                                                                    }
                                                                                default:
                                                                                    return INVALID_RESPONSE_HEADER;
                                                                            }
                                                                        default:
                                                                            return INVALID_RESPONSE_HEADER;
                                                                    }
                                                                default:
                                                                    return INVALID_RESPONSE_HEADER;
                                                            }
                                                        default:
                                                            return INVALID_RESPONSE_HEADER;
                                                    }
                                                default:
                                                    return INVALID_RESPONSE_HEADER;
                                            }
                                        default:
                                            return INVALID_RESPONSE_HEADER;
                                    }
                                default:
                                    return INVALID_RESPONSE_HEADER;
                            }
                        default:
                            return INVALID_RESPONSE_HEADER;
                    }
                case 'G':
                case 'g':
                    switch (resph[2])
                    {
                        case 'E':
                        case 'e':
                            if (resph[3] != '\0')
                                return INVALID_RESPONSE_HEADER;
                            return RESPONSE_HEADER_AGE;
                        default:
                            return INVALID_RESPONSE_HEADER;
                    }
                default:
                    return INVALID_RESPONSE_HEADER;
            }
        case 'E':
        case 'e':
            switch (resph[1])
            {
                case 'T':
                case 't':
                    switch (resph[2])
                    {
                        case 'A':
                        case 'a':
                            switch (resph[3])
                            {
                                case 'G':
                                case 'g':
                                    if (resph[4] != '\0')
                                        return INVALID_RESPONSE_HEADER;
                                    return RESPONSE_HEADER_ETAG;
                                default:
                                    return INVALID_RESPONSE_HEADER;
                            }
                        default:
                            return INVALID_RESPONSE_HEADER;
                    }
                default:
                    return INVALID_RESPONSE_HEADER;
            }
        case 'L':
        case 'l':
            switch (resph[1])
            {
                case 'O':
                case 'o':
                    switch (resph[2])
                    {
                        case 'C':
                        case 'c':
                            switch (resph[3])
                            {
                                case 'A':
                                case 'a':
                                    switch (resph[4])
                                    {
                                        case 'T':
                                        case 't':
                                            switch (resph[5])
                                            {
                                                case 'I':
                                                case 'i':
                                                    switch (resph[6])
                                                    {
                                                        case 'O':
                                                        case 'o':
                                                            switch (resph[7])
                                                            {
                                                                case 'N':
                                                                case 'n':
                                                                    if (resph[8] != '\0')
                                                                        return INVALID_RESPONSE_HEADER;
                                                                    return RESPONSE_HEADER_LOCATION;
                                                                default:
                                                                    return INVALID_RESPONSE_HEADER;
                                                            }
                                                        default:
                                                            return INVALID_RESPONSE_HEADER;
                                                    }
                                                default:
                                                    return INVALID_RESPONSE_HEADER;
                                            }
                                        default:
                                            return INVALID_RESPONSE_HEADER;
                                    }
                                default:
                                    return INVALID_RESPONSE_HEADER;
                            }
                        default:
                            return INVALID_RESPONSE_HEADER;
                    }
                default:
                    return INVALID_RESPONSE_HEADER;
            }
        case 'P':
        case 'p':
            switch (resph[1])
            {
                case 'R':
                case 'r':
                    switch (resph[2])
                    {
                        case 'O':
                        case 'o':
                            switch (resph[3])
                            {
                                case 'X':
                                case 'x':
                                    switch (resph[4])
                                    {
                                        case 'Y':
                                        case 'y':
                                            switch (resph[5])
                                            {
                                                case '-':
                                                    switch (resph[6])
                                                    {
                                                        case 'A':
                                                        case 'a':
                                                            switch (resph[7])
                                                            {
                                                                case 'U':
                                                                case 'u':
                                                                    switch (resph[8])
                                                                    {
                                                                        case 'T':
                                                                        case 't':
                                                                            switch (resph[9])
                                                                            {
                                                                                case 'H':
                                                                                case 'h':
                                                                                    switch (resph[10])
                                                                                    {
                                                                                        case 'E':
                                                                                        case 'e':
                                                                                            switch (resph[11])
                                                                                            {
                                                                                                case 'N':
                                                                                                case 'n':
                                                                                                    switch (resph[12])
                                                                                                    {
                                                                                                        case 'T':
                                                                                                        case 't':
                                                                                                            switch (resph[13])
                                                                                                            {
                                                                                                                case 'I':
                                                                                                                case 'i':
                                                                                                                    switch (resph[14])
                                                                                                                    {
                                                                                                                        case 'C':
                                                                                                                        case 'c':
                                                                                                                            switch (resph[15])
                                                                                                                            {
                                                                                                                                case 'A':
                                                                                                                                case 'a':
                                                                                                                                    switch (resph[16])
                                                                                                                                    {
                                                                                                                                        case 'T':
                                                                                                                                        case 't':
                                                                                                                                            switch (resph[17])
                                                                                                                                            {
                                                                                                                                                case 'E':
                                                                                                                                                case 'e':
                                                                                                                                                    if (resph[18] != '\0')
                                                                                                                                                        return INVALID_RESPONSE_HEADER;
                                                                                                                                                    return RESPONSE_HEADER_PROXY_AUTHENTICATE;
                                                                                                                                                default:
                                                                                                                                                    return INVALID_RESPONSE_HEADER;
                                                                                                                                            }
                                                                                                                                        default:
                                                                                                                                            return INVALID_RESPONSE_HEADER;
                                                                                                                                    }
                                                                                                                                default:
                                                                                                                                    return INVALID_RESPONSE_HEADER;
                                                                                                                            }
                                                                                                                        default:
                                                                                                                            return INVALID_RESPONSE_HEADER;
                                                                                                                    }
                                                                                                                default:
                                                                                                                    return INVALID_RESPONSE_HEADER;
                                                                                                            }
                                                                                                        default:
                                                                                                            return INVALID_RESPONSE_HEADER;
                                                                                                    }
                                                                                                default:
                                                                                                    return INVALID_RESPONSE_HEADER;
                                                                                            }
                                                                                        default:
                                                                                            return INVALID_RESPONSE_HEADER;
                                                                                    }
                                                                                default:
                                                                                    return INVALID_RESPONSE_HEADER;
                                                                            }
                                                                        default:
                                                                            return INVALID_RESPONSE_HEADER;
                                                                    }
                                                                default:
                                                                    return INVALID_RESPONSE_HEADER;
                                                            }
                                                        default:
                                                            return INVALID_RESPONSE_HEADER;
                                                    }
                                                default:
                                                    return INVALID_RESPONSE_HEADER;
                                            }
                                        default:
                                            return INVALID_RESPONSE_HEADER;
                                    }
                                default:
                                    return INVALID_RESPONSE_HEADER;
                            }
                        default:
                            return INVALID_RESPONSE_HEADER;
                    }
                default:
                    return INVALID_RESPONSE_HEADER;
            }
        case 'R':
        case 'r':
            switch (resph[1])
            {
                case 'E':
                case 'e':
                    switch (resph[2])
                    {
                        case 'T':
                        case 't':
                            switch (resph[3])
                            {
                                case 'R':
                                case 'r':
                                    switch (resph[4])
                                    {
                                        case 'Y':
                                        case 'y':
                                            switch (resph[5])
                                            {
                                                case '-':
                                                    switch (resph[6])
                                                    {
                                                        case 'A':
                                                        case 'a':
                                                            switch (resph[7])
                                                            {
                                                                case 'F':
                                                                case 'f':
                                                                    switch (resph[8])
                                                                    {
                                                                        case 'T':
                                                                        case 't':
                                                                            switch (resph[9])
                                                                            {
                                                                                case 'E':
                                                                                case 'e':
                                                                                    switch (resph[10])
                                                                                    {
                                                                                        case 'R':
                                                                                        case 'r':
                                                                                            if (resph[11] != '\0')
                                                                                                return INVALID_RESPONSE_HEADER;
                                                                                            return RESPONSE_HEADER_RETRY_AFTER;
                                                                                        default:
                                                                                            return INVALID_RESPONSE_HEADER;
                                                                                    }
                                                                                default:
                                                                                    return INVALID_RESPONSE_HEADER;
                                                                            }
                                                                        default:
                                                                            return INVALID_RESPONSE_HEADER;
                                                                    }
                                                                default:
                                                                    return INVALID_RESPONSE_HEADER;
                                                            }
                                                        default:
                                                            return INVALID_RESPONSE_HEADER;
                                                    }
                                                default:
                                                    return INVALID_RESPONSE_HEADER;
                                            }
                                        default:
                                            return INVALID_RESPONSE_HEADER;
                                    }
                                default:
                                    return INVALID_RESPONSE_HEADER;
                            }
                        default:
                            return INVALID_RESPONSE_HEADER;
                    }
                default:
                    return INVALID_RESPONSE_HEADER;
            }
        case 'S':
        case 's':
            switch (resph[1])
            {
                case 'E':
                case 'e':
                    switch (resph[2])
                    {
                        case 'R':
                        case 'r':
                            switch (resph[3])
                            {
                                case 'V':
                                case 'v':
                                    switch (resph[4])
                                    {
                                        case 'E':
                                        case 'e':
                                            switch (resph[5])
                                            {
                                                case 'R':
                                                case 'r':
                                                    if (resph[6] != '\0')
                                                        return INVALID_RESPONSE_HEADER;
                                                    return RESPONSE_HEADER_SERVER;
                                                default:
                                                    return INVALID_RESPONSE_HEADER;
                                            }
                                        default:
                                            return INVALID_RESPONSE_HEADER;
                                    }
                                default:
                                    return INVALID_RESPONSE_HEADER;
                            }
                        default:
                            return INVALID_RESPONSE_HEADER;
                    }
                default:
                    return INVALID_RESPONSE_HEADER;
            }
        case 'V':
        case 'v':
            switch (resph[1])
            {
                case 'A':
                case 'a':
                    switch (resph[2])
                    {
                        case 'R':
                        case 'r':
                            switch (resph[3])
                            {
                                case 'Y':
                                case 'y':
                                    if (resph[4] != '\0')
                                        return INVALID_RESPONSE_HEADER;
                                    return RESPONSE_HEADER_VARY;
                                default:
                                    return INVALID_RESPONSE_HEADER;
                            }
                        default:
                            return INVALID_RESPONSE_HEADER;
                    }
                default:
                    return INVALID_RESPONSE_HEADER;
            }
        case 'W':
        case 'w':
            switch (resph[1])
            {
                case 'W':
                case 'w':
                    switch (resph[2])
                    {
                        case 'W':
                        case 'w':
                            switch (resph[3])
                            {
                                case '-':
                                    switch (resph[4])
                                    {
                                        case 'A':
                                        case 'a':
                                            switch (resph[5])
                                            {
                                                case 'U':
                                                case 'u':
                                                    switch (resph[6])
                                                    {
                                                        case 'T':
                                                        case 't':
                                                            switch (resph[7])
                                                            {
                                                                case 'H':
                                                                case 'h':
                                                                    switch (resph[8])
                                                                    {
                                                                        case 'E':
                                                                        case 'e':
                                                                            switch (resph[9])
                                                                            {
                                                                                case 'N':
                                                                                case 'n':
                                                                                    switch (resph[10])
                                                                                    {
                                                                                        case 'T':
                                                                                        case 't':
                                                                                            switch (resph[11])
                                                                                            {
                                                                                                case 'I':
                                                                                                case 'i':
                                                                                                    switch (resph[12])
                                                                                                    {
                                                                                                        case 'C':
                                                                                                        case 'c':
                                                                                                            switch (resph[13])
                                                                                                            {
                                                                                                                case 'A':
                                                                                                                case 'a':
                                                                                                                    switch (resph[14])
                                                                                                                    {
                                                                                                                        case 'T':
                                                                                                                        case 't':
                                                                                                                            switch (resph[15])
                                                                                                                            {
                                                                                                                                case 'E':
                                                                                                                                case 'e':
                                                                                                                                    if (resph[16] != '\0')
                                                                                                                                        return INVALID_RESPONSE_HEADER;
                                                                                                                                    return RESPONSE_HEADER_WWW_AUTHENTICATE;
                                                                                                                                default:
                                                                                                                                    return INVALID_RESPONSE_HEADER;
                                                                                                                            }
                                                                                                                        default:
                                                                                                                            return INVALID_RESPONSE_HEADER;
                                                                                                                    }
                                                                                                                default:
                                                                                                                    return INVALID_RESPONSE_HEADER;
                                                                                                            }
                                                                                                        default:
                                                                                                            return INVALID_RESPONSE_HEADER;
                                                                                                    }
                                                                                                default:
                                                                                                    return INVALID_RESPONSE_HEADER;
                                                                                            }
                                                                                        default:
                                                                                            return INVALID_RESPONSE_HEADER;
                                                                                    }
                                                                                default:
                                                                                    return INVALID_RESPONSE_HEADER;
                                                                            }
                                                                        default:
                                                                            return INVALID_RESPONSE_HEADER;
                                                                    }
                                                                default:
                                                                    return INVALID_RESPONSE_HEADER;
                                                            }
                                                        default:
                                                            return INVALID_RESPONSE_HEADER;
                                                    }
                                                default:
                                                    return INVALID_RESPONSE_HEADER;
                                            }
                                        default:
                                            return INVALID_RESPONSE_HEADER;
                                    }
                                default:
                                    return INVALID_RESPONSE_HEADER;
                            }
                        default:
                            return INVALID_RESPONSE_HEADER;
                    }
                default:
                    return INVALID_RESPONSE_HEADER;
            }
        default:
            return INVALID_RESPONSE_HEADER;
    }
}

http_request_header_t str_to_http_request_header(const char *h)
{
    if (h == NULL)
        return INVALID_REQUEST_HEADER;

    switch (h[0])
    {
        case 'A':
        case 'a':
            switch (h[1])
            {
                case 'C':
                case 'c':
                    switch (h[2])
                    {
                        case 'C':
                        case 'c':
                            switch (h[3])
                            {
                                case 'E':
                                case 'e':
                                    switch (h[4])
                                    {
                                        case 'P':
                                        case 'p':
                                            switch (h[5])
                                            {
                                                case 'T':
                                                case 't':
                                                    switch (h[6])
                                                    {
                                                        case '\0':
                                                            return REQUEST_HEADER_ACCEPT;
                                                        case '-':
                                                            switch (h[7])
                                                            {
                                                                case 'C':
                                                                case 'c':
                                                                    switch (h[8])
                                                                    {
                                                                        case 'H':
                                                                        case 'h':
                                                                            switch (h[9])
                                                                            {
                                                                                case 'A':
                                                                                case 'a':
                                                                                    switch (h[10])
                                                                                    {
                                                                                        case 'R':
                                                                                        case 'r':
                                                                                            switch (h[11])
                                                                                            {
                                                                                                case 'S':
                                                                                                case 's':
                                                                                                    switch (h[12])
                                                                                                    {
                                                                                                        case 'E':
                                                                                                        case 'e':
                                                                                                            switch (h[13])
                                                                                                            {
                                                                                                                case 'T':
                                                                                                                case 't':
                                                                                                                    if (h[14] != '\0')
                                                                                                                        return INVALID_REQUEST_HEADER;
                                                                                                                    return REQUEST_HEADER_ACCEPT_CHARSET;
                                                                                                                default:
                                                                                                                    return INVALID_REQUEST_HEADER;
                                                                                                            }
                                                                                                        default:
                                                                                                            return INVALID_REQUEST_HEADER;
                                                                                                    }
                                                                                                default:
                                                                                                    return INVALID_REQUEST_HEADER;
                                                                                            }
                                                                                        default:
                                                                                            return INVALID_REQUEST_HEADER;
                                                                                    }
                                                                                default:
                                                                                    return INVALID_REQUEST_HEADER;
                                                                            }
                                                                        default:
                                                                            return INVALID_REQUEST_HEADER;
                                                                    }
                                                                case 'E':
                                                                case 'e':
                                                                    switch (h[8])
                                                                    {
                                                                        case 'N':
                                                                        case 'n':
                                                                            switch (h[9])
                                                                            {
                                                                                case 'C':
                                                                                case 'c':
                                                                                    switch (h[10])
                                                                                    {
                                                                                        case 'O':
                                                                                        case 'o':
                                                                                            switch (h[11])
                                                                                            {
                                                                                                case 'D':
                                                                                                case 'd':
                                                                                                    switch (h[12])
                                                                                                    {
                                                                                                        case 'I':
                                                                                                        case 'i':
                                                                                                            switch (h[13])
                                                                                                            {
                                                                                                                case 'N':
                                                                                                                case 'n':
                                                                                                                    switch (h[14])
                                                                                                                    {
                                                                                                                        case 'G':
                                                                                                                        case 'g':
                                                                                                                            if (h[15] != '\0')
                                                                                                                                return INVALID_REQUEST_HEADER;
                                                                                                                            return REQUEST_HEADER_ACCEPT_ENCODING;
                                                                                                                        default:
                                                                                                                            return INVALID_REQUEST_HEADER;
                                                                                                                    }
                                                                                                                default:
                                                                                                                    return INVALID_REQUEST_HEADER;
                                                                                                            }
                                                                                                        default:
                                                                                                            return INVALID_REQUEST_HEADER;
                                                                                                    }
                                                                                                default:
                                                                                                    return INVALID_REQUEST_HEADER;
                                                                                            }
                                                                                        default:
                                                                                            return INVALID_REQUEST_HEADER;
                                                                                    }
                                                                                default:
                                                                                    return INVALID_REQUEST_HEADER;
                                                                            }
                                                                        default:
                                                                            return INVALID_REQUEST_HEADER;
                                                                    }
                                                                case 'L':
                                                                case 'l':
                                                                    switch (h[8])
                                                                    {
                                                                        case 'A':
                                                                        case 'a':
                                                                            switch (h[9])
                                                                            {
                                                                                case 'N':
                                                                                case 'n':
                                                                                    switch (h[10])
                                                                                    {
                                                                                        case 'G':
                                                                                        case 'g':
                                                                                            switch (h[11])
                                                                                            {
                                                                                                case 'U':
                                                                                                case 'u':
                                                                                                    switch (h[12])
                                                                                                    {
                                                                                                        case 'A':
                                                                                                        case 'a':
                                                                                                            switch (h[13])
                                                                                                            {
                                                                                                                case 'G':
                                                                                                                case 'g':
                                                                                                                    switch (h[14])
                                                                                                                    {
                                                                                                                        case 'E':
                                                                                                                        case 'e':
                                                                                                                            if (h[15] != '\0')
                                                                                                                                return INVALID_REQUEST_HEADER;
                                                                                                                            return REQUEST_HEADER_ACCEPT_LANGUAGE;
                                                                                                                        default:
                                                                                                                            return INVALID_REQUEST_HEADER;
                                                                                                                    }
                                                                                                                default:
                                                                                                                    return INVALID_REQUEST_HEADER;
                                                                                                            }
                                                                                                        default:
                                                                                                            return INVALID_REQUEST_HEADER;
                                                                                                    }
                                                                                                default:
                                                                                                    return INVALID_REQUEST_HEADER;
                                                                                            }
                                                                                        default:
                                                                                            return INVALID_REQUEST_HEADER;
                                                                                    }
                                                                                default:
                                                                                    return INVALID_REQUEST_HEADER;
                                                                            }
                                                                        default:
                                                                            return INVALID_REQUEST_HEADER;
                                                                    }
                                                                default:
                                                                    return INVALID_REQUEST_HEADER;
                                                            }
                                                        default:
                                                            return INVALID_REQUEST_HEADER;
                                                    }
                                                default:
                                                    return INVALID_REQUEST_HEADER;
                                            }
                                        default:
                                            return INVALID_REQUEST_HEADER;
                                    }
                                default:
                                    return INVALID_REQUEST_HEADER;
                            }
                        default:
                            return INVALID_REQUEST_HEADER;
                    }
                case 'U':
                case 'u':
                    switch (h[2])
                    {
                        case 'T':
                        case 't':
                            switch (h[3])
                            {
                                case 'H':
                                case 'h':
                                    switch (h[4])
                                    {
                                        case 'O':
                                        case 'o':
                                            switch (h[5])
                                            {
                                                case 'R':
                                                case 'r':
                                                    switch (h[6])
                                                    {
                                                        case 'I':
                                                        case 'i':
                                                            switch (h[7])
                                                            {
                                                                case 'Z':
                                                                case 'z':
                                                                    switch (h[8])
                                                                    {
                                                                        case 'A':
                                                                        case 'a':
                                                                            switch (h[9])
                                                                            {
                                                                                case 'T':
                                                                                case 't':
                                                                                    switch (h[10])
                                                                                    {
                                                                                        case 'I':
                                                                                        case 'i':
                                                                                            switch (h[11])
                                                                                            {
                                                                                                case 'O':
                                                                                                case 'o':
                                                                                                    switch (h[12])
                                                                                                    {
                                                                                                        case 'N':
                                                                                                        case 'n':
                                                                                                            if (h[13] != '\0')
                                                                                                                return INVALID_REQUEST_HEADER;
                                                                                                            return REQUEST_HEADER_AUTHORIZATION;
                                                                                                        default:
                                                                                                            return INVALID_REQUEST_HEADER;
                                                                                                    }
                                                                                                default:
                                                                                                    return INVALID_REQUEST_HEADER;
                                                                                            }
                                                                                        default:
                                                                                            return INVALID_REQUEST_HEADER;
                                                                                    }
                                                                                default:
                                                                                    return INVALID_REQUEST_HEADER;
                                                                            }
                                                                        default:
                                                                            return INVALID_REQUEST_HEADER;
                                                                    }
                                                                default:
                                                                    return INVALID_REQUEST_HEADER;
                                                            }
                                                        default:
                                                            return INVALID_REQUEST_HEADER;
                                                    }
                                                default:
                                                    return INVALID_REQUEST_HEADER;
                                            }
                                        default:
                                            return INVALID_REQUEST_HEADER;
                                    }
                                default:
                                    return INVALID_REQUEST_HEADER;
                            }
                        default:
                            return INVALID_REQUEST_HEADER;
                    }
                default:
                    return INVALID_REQUEST_HEADER;
            }
        case 'E':
        case 'e':
            switch (h[1])
            {
                case 'X':
                case 'x':
                    switch (h[2])
                    {
                        case 'P':
                        case 'p':
                            switch (h[3])
                            {
                                case 'E':
                                case 'e':
                                    switch (h[4])
                                    {
                                        case 'C':
                                        case 'c':
                                            switch (h[5])
                                            {
                                                case 'T':
                                                case 't':
                                                    if (h[6] != '\0')
                                                        return INVALID_REQUEST_HEADER;
                                                    return REQUEST_HEADER_EXPECT;
                                                default:
                                                    return INVALID_REQUEST_HEADER;
                                            }
                                        default:
                                            return INVALID_REQUEST_HEADER;
                                    }
                                default:
                                    return INVALID_REQUEST_HEADER;
                            }
                        default:
                            return INVALID_REQUEST_HEADER;
                    }
                default:
                    return INVALID_REQUEST_HEADER;
            }
        case 'F':
        case 'f':
            switch (h[1])
            {
                case 'R':
                case 'r':
                    switch (h[2])
                    {
                        case 'O':
                        case 'o':
                            switch (h[3])
                            {
                                case 'M':
                                case 'm':
                                    if (h[4] != '\0')
                                        return INVALID_REQUEST_HEADER;
                                    return REQUEST_HEADER_FROM;
                                default:
                                    return INVALID_REQUEST_HEADER;
                            }
                        default:
                            return INVALID_REQUEST_HEADER;
                    }
                default:
                    return INVALID_REQUEST_HEADER;
            }
        case 'H':
        case 'h':
            switch (h[1])
            {
                case 'O':
                case 'o':
                    switch (h[2])
                    {
                        case 'S':
                        case 's':
                            switch (h[3])
                            {
                                case 'T':
                                case 't':
                                    if (h[4] != '\0')
                                        return INVALID_REQUEST_HEADER;
                                    return REQUEST_HEADER_HOST;
                                default:
                                    return INVALID_REQUEST_HEADER;
                            }
                        default:
                            return INVALID_REQUEST_HEADER;
                    }
                default:
                    return INVALID_REQUEST_HEADER;
            }
        case 'I':
        case 'i':
            switch (h[1])
            {
                case 'F':
                case 'f':
                    switch (h[2])
                    {
                        case '-':
                            switch (h[3])
                            {
                                case 'M':
                                case 'm':
                                    switch (h[4])
                                    {
                                        case 'A':
                                        case 'a':
                                            switch (h[5])
                                            {
                                                case 'T':
                                                case 't':
                                                    switch (h[6])
                                                    {
                                                        case 'C':
                                                        case 'c':
                                                            switch (h[7])
                                                            {
                                                                case 'H':
                                                                case 'h':
                                                                    if (h[8] != '\0')
                                                                        return INVALID_REQUEST_HEADER;
                                                                    return REQUEST_HEADER_IF_MATCH;
                                                                default:
                                                                    return INVALID_REQUEST_HEADER;
                                                            }
                                                        default:
                                                            return INVALID_REQUEST_HEADER;
                                                    }
                                                default:
                                                    return INVALID_REQUEST_HEADER;
                                            }
                                        case 'O':
                                        case 'o':
                                            switch (h[5])
                                            {
                                                case 'D':
                                                case 'd':
                                                    switch (h[6])
                                                    {
                                                        case 'I':
                                                        case 'i':
                                                            switch (h[7])
                                                            {
                                                                case 'F':
                                                                case 'f':
                                                                    switch (h[8])
                                                                    {
                                                                        case 'I':
                                                                        case 'i':
                                                                            switch (h[9])
                                                                            {
                                                                                case 'E':
                                                                                case 'e':
                                                                                    switch (h[10])
                                                                                    {
                                                                                        case 'D':
                                                                                        case 'd':
                                                                                            switch (h[11])
                                                                                            {
                                                                                                case '-':
                                                                                                    switch (h[12])
                                                                                                    {
                                                                                                        case 'S':
                                                                                                        case 's':
                                                                                                            switch (h[13])
                                                                                                            {
                                                                                                                case 'I':
                                                                                                                case 'i':
                                                                                                                    switch (h[14])
                                                                                                                    {
                                                                                                                        case 'N':
                                                                                                                        case 'n':
                                                                                                                            switch (h[15])
                                                                                                                            {
                                                                                                                                case 'C':
                                                                                                                                case 'c':
                                                                                                                                    switch (h[16])
                                                                                                                                    {
                                                                                                                                        case 'E':
                                                                                                                                        case 'e':
                                                                                                                                            if (h[17] != '\0')
                                                                                                                                                return INVALID_REQUEST_HEADER;
                                                                                                                                            return REQUEST_HEADER_IF_MODIFIED_SINCE;
                                                                                                                                        default:
                                                                                                                                            return INVALID_REQUEST_HEADER;
                                                                                                                                    }
                                                                                                                                default:
                                                                                                                                    return INVALID_REQUEST_HEADER;
                                                                                                                            }
                                                                                                                        default:
                                                                                                                            return INVALID_REQUEST_HEADER;
                                                                                                                    }
                                                                                                                default:
                                                                                                                    return INVALID_REQUEST_HEADER;
                                                                                                            }
                                                                                                        default:
                                                                                                            return INVALID_REQUEST_HEADER;
                                                                                                    }
                                                                                                default:
                                                                                                    return INVALID_REQUEST_HEADER;
                                                                                            }
                                                                                        default:
                                                                                            return INVALID_REQUEST_HEADER;
                                                                                    }
                                                                                default:
                                                                                    return INVALID_REQUEST_HEADER;
                                                                            }
                                                                        default:
                                                                            return INVALID_REQUEST_HEADER;
                                                                    }
                                                                default:
                                                                    return INVALID_REQUEST_HEADER;
                                                            }
                                                        default:
                                                            return INVALID_REQUEST_HEADER;
                                                    }
                                                default:
                                                    return INVALID_REQUEST_HEADER;
                                            }
                                        default:
                                            return INVALID_REQUEST_HEADER;
                                    }
                                case 'N':
                                case 'n':
                                    switch (h[4])
                                    {
                                        case 'O':
                                        case 'o':
                                            switch (h[5])
                                            {
                                                case 'N':
                                                case 'n':
                                                    switch (h[6])
                                                    {
                                                        case 'E':
                                                        case 'e':
                                                            switch (h[7])
                                                            {
                                                                case '-':
                                                                    switch (h[8])
                                                                    {
                                                                        case 'M':
                                                                        case 'm':
                                                                            switch (h[9])
                                                                            {
                                                                                case 'A':
                                                                                case 'a':
                                                                                    switch (h[10])
                                                                                    {
                                                                                        case 'T':
                                                                                        case 't':
                                                                                            switch (h[11])
                                                                                            {
                                                                                                case 'C':
                                                                                                case 'c':
                                                                                                    switch (h[12])
                                                                                                    {
                                                                                                        case 'H':
                                                                                                        case 'h':
                                                                                                            if (h[13] != '\0')
                                                                                                                return INVALID_REQUEST_HEADER;
                                                                                                            return REQUEST_HEADER_IF_NONE_MATCH;
                                                                                                        default:
                                                                                                            return INVALID_REQUEST_HEADER;
                                                                                                    }
                                                                                                default:
                                                                                                    return INVALID_REQUEST_HEADER;
                                                                                            }
                                                                                        default:
                                                                                            return INVALID_REQUEST_HEADER;
                                                                                    }
                                                                                default:
                                                                                    return INVALID_REQUEST_HEADER;
                                                                            }
                                                                        default:
                                                                            return INVALID_REQUEST_HEADER;
                                                                    }
                                                                default:
                                                                    return INVALID_REQUEST_HEADER;
                                                            }
                                                        default:
                                                            return INVALID_REQUEST_HEADER;
                                                    }
                                                default:
                                                    return INVALID_REQUEST_HEADER;
                                            }
                                        default:
                                            return INVALID_REQUEST_HEADER;
                                    }
                                case 'R':
                                case 'r':
                                    switch (h[4])
                                    {
                                        case 'A':
                                        case 'a':
                                            switch (h[5])
                                            {
                                                case 'N':
                                                case 'n':
                                                    switch (h[6])
                                                    {
                                                        case 'G':
                                                        case 'g':
                                                            switch (h[7])
                                                            {
                                                                case 'E':
                                                                case 'e':
                                                                    if (h[8] != '\0')
                                                                        return INVALID_REQUEST_HEADER;
                                                                    return REQUEST_HEADER_IF_RANGE;
                                                                default:
                                                                    return INVALID_REQUEST_HEADER;
                                                            }
                                                        default:
                                                            return INVALID_REQUEST_HEADER;
                                                    }
                                                default:
                                                    return INVALID_REQUEST_HEADER;
                                            }
                                        default:
                                            return INVALID_REQUEST_HEADER;
                                    }
                                case 'U':
                                case 'u':
                                    switch (h[4])
                                    {
                                        case 'N':
                                        case 'n':
                                            switch (h[5])
                                            {
                                                case 'M':
                                                case 'm':
                                                    switch (h[6])
                                                    {
                                                        case 'O':
                                                        case 'o':
                                                            switch (h[7])
                                                            {
                                                                case 'D':
                                                                case 'd':
                                                                    switch (h[8])
                                                                    {
                                                                        case 'I':
                                                                        case 'i':
                                                                            switch (h[9])
                                                                            {
                                                                                case 'F':
                                                                                case 'f':
                                                                                    switch (h[10])
                                                                                    {
                                                                                        case 'I':
                                                                                        case 'i':
                                                                                            switch (h[11])
                                                                                            {
                                                                                                case 'E':
                                                                                                case 'e':
                                                                                                    switch (h[12])
                                                                                                    {
                                                                                                        case 'D':
                                                                                                        case 'd':
                                                                                                            switch (h[13])
                                                                                                            {
                                                                                                                case '-':
                                                                                                                    switch (h[14])
                                                                                                                    {
                                                                                                                        case 'S':
                                                                                                                        case 's':
                                                                                                                            switch (h[15])
                                                                                                                            {
                                                                                                                                case 'I':
                                                                                                                                case 'i':
                                                                                                                                    switch (h[16])
                                                                                                                                    {
                                                                                                                                        case 'N':
                                                                                                                                        case 'n':
                                                                                                                                            switch (h[17])
                                                                                                                                            {
                                                                                                                                                case 'C':
                                                                                                                                                case 'c':
                                                                                                                                                    switch (h[18])
                                                                                                                                                    {
                                                                                                                                                        case 'E':
                                                                                                                                                        case 'e':
                                                                                                                                                            if (h[19] != '\0')
                                                                                                                                                                return INVALID_REQUEST_HEADER;
                                                                                                                                                            return REQUEST_HEADER_IF_UNMODIFIED_SINCE;
                                                                                                                                                        default:
                                                                                                                                                            return INVALID_REQUEST_HEADER;
                                                                                                                                                    }
                                                                                                                                                default:
                                                                                                                                                    return INVALID_REQUEST_HEADER;
                                                                                                                                            }
                                                                                                                                        default:
                                                                                                                                            return INVALID_REQUEST_HEADER;
                                                                                                                                    }
                                                                                                                                default:
                                                                                                                                    return INVALID_REQUEST_HEADER;
                                                                                                                            }
                                                                                                                        default:
                                                                                                                            return INVALID_REQUEST_HEADER;
                                                                                                                    }
                                                                                                                default:
                                                                                                                    return INVALID_REQUEST_HEADER;
                                                                                                            }
                                                                                                        default:
                                                                                                            return INVALID_REQUEST_HEADER;
                                                                                                    }
                                                                                                default:
                                                                                                    return INVALID_REQUEST_HEADER;
                                                                                            }
                                                                                        default:
                                                                                            return INVALID_REQUEST_HEADER;
                                                                                    }
                                                                                default:
                                                                                    return INVALID_REQUEST_HEADER;
                                                                            }
                                                                        default:
                                                                            return INVALID_REQUEST_HEADER;
                                                                    }
                                                                default:
                                                                    return INVALID_REQUEST_HEADER;
                                                            }
                                                        default:
                                                            return INVALID_REQUEST_HEADER;
                                                    }
                                                default:
                                                    return INVALID_REQUEST_HEADER;
                                            }
                                        default:
                                            return INVALID_REQUEST_HEADER;
                                    }
                                default:
                                    return INVALID_REQUEST_HEADER;
                            }
                        default:
                            return INVALID_REQUEST_HEADER;
                    }
                default:
                    return INVALID_REQUEST_HEADER;
            }
        case 'M':
        case 'm':
            switch (h[1])
            {
                case 'A':
                case 'a':
                    switch (h[2])
                    {
                        case 'X':
                        case 'x':
                            switch (h[3])
                            {
                                case '-':
                                    switch (h[4])
                                    {
                                        case 'F':
                                        case 'f':
                                            switch (h[5])
                                            {
                                                case 'O':
                                                case 'o':
                                                    switch (h[6])
                                                    {
                                                        case 'R':
                                                        case 'r':
                                                            switch (h[7])
                                                            {
                                                                case 'W':
                                                                case 'w':
                                                                    switch (h[8])
                                                                    {
                                                                        case 'A':
                                                                        case 'a':
                                                                            switch (h[9])
                                                                            {
                                                                                case 'R':
                                                                                case 'r':
                                                                                    switch (h[10])
                                                                                    {
                                                                                        case 'D':
                                                                                        case 'd':
                                                                                            switch (h[11])
                                                                                            {
                                                                                                case 'S':
                                                                                                case 's':
                                                                                                    if (h[12] != '\0')
                                                                                                        return INVALID_REQUEST_HEADER;
                                                                                                    return REQUEST_HEADER_MAX_FORWARDS;
                                                                                                default:
                                                                                                    return INVALID_REQUEST_HEADER;
                                                                                            }
                                                                                        default:
                                                                                            return INVALID_REQUEST_HEADER;
                                                                                    }
                                                                                default:
                                                                                    return INVALID_REQUEST_HEADER;
                                                                            }
                                                                        default:
                                                                            return INVALID_REQUEST_HEADER;
                                                                    }
                                                                default:
                                                                    return INVALID_REQUEST_HEADER;
                                                            }
                                                        default:
                                                            return INVALID_REQUEST_HEADER;
                                                    }
                                                default:
                                                    return INVALID_REQUEST_HEADER;
                                            }
                                        default:
                                            return INVALID_REQUEST_HEADER;
                                    }
                                default:
                                    return INVALID_REQUEST_HEADER;
                            }
                        default:
                            return INVALID_REQUEST_HEADER;
                    }
                default:
                    return INVALID_REQUEST_HEADER;
            }
        case 'P':
        case 'p':
            switch (h[1])
            {
                case 'R':
                case 'r':
                    switch (h[2])
                    {
                        case 'O':
                        case 'o':
                            switch (h[3])
                            {
                                case 'X':
                                case 'x':
                                    switch (h[4])
                                    {
                                        case 'Y':
                                        case 'y':
                                            switch (h[5])
                                            {
                                                case '-':
                                                    switch (h[6])
                                                    {
                                                        case 'A':
                                                        case 'a':
                                                            switch (h[7])
                                                            {
                                                                case 'U':
                                                                case 'u':
                                                                    switch (h[8])
                                                                    {
                                                                        case 'T':
                                                                        case 't':
                                                                            switch (h[9])
                                                                            {
                                                                                case 'H':
                                                                                case 'h':
                                                                                    switch (h[10])
                                                                                    {
                                                                                        case 'O':
                                                                                        case 'o':
                                                                                            switch (h[11])
                                                                                            {
                                                                                                case 'R':
                                                                                                case 'r':
                                                                                                    switch (h[12])
                                                                                                    {
                                                                                                        case 'I':
                                                                                                        case 'i':
                                                                                                            switch (h[13])
                                                                                                            {
                                                                                                                case 'Z':
                                                                                                                case 'z':
                                                                                                                    switch (h[14])
                                                                                                                    {
                                                                                                                        case 'A':
                                                                                                                        case 'a':
                                                                                                                            switch (h[15])
                                                                                                                            {
                                                                                                                                case 'T':
                                                                                                                                case 't':
                                                                                                                                    switch (h[16])
                                                                                                                                    {
                                                                                                                                        case 'I':
                                                                                                                                        case 'i':
                                                                                                                                            switch (h[17])
                                                                                                                                            {
                                                                                                                                                case 'O':
                                                                                                                                                case 'o':
                                                                                                                                                    switch (h[18])
                                                                                                                                                    {
                                                                                                                                                        case 'N':
                                                                                                                                                        case 'n':
                                                                                                                                                            if (h[19] != '\0')
                                                                                                                                                                return INVALID_REQUEST_HEADER;
                                                                                                                                                            return REQUEST_HEADER_PROXY_AUTHORIZATION;
                                                                                                                                                        default:
                                                                                                                                                            return INVALID_REQUEST_HEADER;
                                                                                                                                                    }
                                                                                                                                                default:
                                                                                                                                                    return INVALID_REQUEST_HEADER;
                                                                                                                                            }
                                                                                                                                        default:
                                                                                                                                            return INVALID_REQUEST_HEADER;
                                                                                                                                    }
                                                                                                                                default:
                                                                                                                                    return INVALID_REQUEST_HEADER;
                                                                                                                            }
                                                                                                                        default:
                                                                                                                            return INVALID_REQUEST_HEADER;
                                                                                                                    }
                                                                                                                default:
                                                                                                                    return INVALID_REQUEST_HEADER;
                                                                                                            }
                                                                                                        default:
                                                                                                            return INVALID_REQUEST_HEADER;
                                                                                                    }
                                                                                                default:
                                                                                                    return INVALID_REQUEST_HEADER;
                                                                                            }
                                                                                        default:
                                                                                            return INVALID_REQUEST_HEADER;
                                                                                    }
                                                                                default:
                                                                                    return INVALID_REQUEST_HEADER;
                                                                            }
                                                                        default:
                                                                            return INVALID_REQUEST_HEADER;
                                                                    }
                                                                default:
                                                                    return INVALID_REQUEST_HEADER;
                                                            }
                                                        default:
                                                            return INVALID_REQUEST_HEADER;
                                                    }
                                                default:
                                                    return INVALID_REQUEST_HEADER;
                                            }
                                        default:
                                            return INVALID_REQUEST_HEADER;
                                    }
                                default:
                                    return INVALID_REQUEST_HEADER;
                            }
                        default:
                            return INVALID_REQUEST_HEADER;
                    }
                default:
                    return INVALID_REQUEST_HEADER;
            }
        case 'R':
        case 'r':
            switch (h[1])
            {
                case 'A':
                case 'a':
                    switch (h[2])
                    {
                        case 'N':
                        case 'n':
                            switch (h[3])
                            {
                                case 'G':
                                case 'g':
                                    switch (h[4])
                                    {
                                        case 'E':
                                        case 'e':
                                            if (h[5] != '\0')
                                                return INVALID_REQUEST_HEADER;
                                            return REQUEST_HEADER_RANGE;
                                        default:
                                            return INVALID_REQUEST_HEADER;
                                    }
                                default:
                                    return INVALID_REQUEST_HEADER;
                            }
                        default:
                            return INVALID_REQUEST_HEADER;
                    }
                case 'E':
                case 'e':
                    switch (h[2])
                    {
                        case 'F':
                        case 'f':
                            switch (h[3])
                            {
                                case 'E':
                                case 'e':
                                    switch (h[4])
                                    {
                                        case 'R':
                                        case 'r':
                                            switch (h[5])
                                            {
                                                case 'E':
                                                case 'e':
                                                    switch (h[6])
                                                    {
                                                        case 'R':
                                                        case 'r':
                                                            if (h[7] != '\0')
                                                                return INVALID_REQUEST_HEADER;
                                                            return REQUEST_HEADER_REFERER;
                                                        default:
                                                            return INVALID_REQUEST_HEADER;
                                                    }
                                                default:
                                                    return INVALID_REQUEST_HEADER;
                                            }
                                        default:
                                            return INVALID_REQUEST_HEADER;
                                    }
                                default:
                                    return INVALID_REQUEST_HEADER;
                            }
                        default:
                            return INVALID_REQUEST_HEADER;
                    }
                default:
                    return INVALID_REQUEST_HEADER;
            }
        case 'T':
        case 't':
            switch (h[1])
            {
                case 'E':
                case 'e':
                    if (h[2] != '\0')
                        return INVALID_REQUEST_HEADER;
                    return REQUEST_HEADER_TE;
                default:
                    return INVALID_REQUEST_HEADER;
            }
        case 'U':
        case 'u':
            switch (h[1])
            {
                case 'P':
                case 'p':
                    switch (h[2])
                    {
                        case 'G':
                        case 'g':
                            switch (h[3])
                            {
                                case 'R':
                                case 'r':
                                    switch (h[4])
                                    {
                                        case 'A':
                                        case 'a':
                                            switch (h[5])
                                            {
                                                case 'D':
                                                case 'd':
                                                    switch (h[6])
                                                    {
                                                        case 'E':
                                                        case 'e':
                                                            switch (h[7])
                                                            {
                                                                case '-':
                                                                    switch (h[8])
                                                                    {
                                                                        case 'I':
                                                                        case 'i':
                                                                            switch (h[9])
                                                                            {
                                                                                case 'N':
                                                                                case 'n':
                                                                                    switch (h[10])
                                                                                    {
                                                                                        case 'S':
                                                                                        case 's':
                                                                                            switch (h[11])
                                                                                            {
                                                                                                case 'E':
                                                                                                case 'e':
                                                                                                    switch (h[12])
                                                                                                    {
                                                                                                        case 'C':
                                                                                                        case 'c':
                                                                                                            switch (h[13])
                                                                                                            {
                                                                                                                case 'U':
                                                                                                                case 'u':
                                                                                                                    switch (h[14])
                                                                                                                    {
                                                                                                                        case 'R':
                                                                                                                        case 'r':
                                                                                                                            switch (h[15])
                                                                                                                            {
                                                                                                                                case 'E':
                                                                                                                                case 'e':
                                                                                                                                    switch (h[16])
                                                                                                                                    {
                                                                                                                                        case '-':
                                                                                                                                            switch (h[17])
                                                                                                                                            {
                                                                                                                                                case 'R':
                                                                                                                                                case 'r':
                                                                                                                                                    switch (h[18])
                                                                                                                                                    {
                                                                                                                                                        case 'E':
                                                                                                                                                        case 'e':
                                                                                                                                                            switch (h[19])
                                                                                                                                                            {
                                                                                                                                                                case 'Q':
                                                                                                                                                                case 'q':
                                                                                                                                                                    switch (h[20])
                                                                                                                                                                    {
                                                                                                                                                                        case 'U':
                                                                                                                                                                        case 'u':
                                                                                                                                                                            switch (h[21])
                                                                                                                                                                            {
                                                                                                                                                                                case 'E':
                                                                                                                                                                                case 'e':
                                                                                                                                                                                    switch (h[22])
                                                                                                                                                                                    {
                                                                                                                                                                                        case 'S':
                                                                                                                                                                                        case 's':
                                                                                                                                                                                            switch (h[23])
                                                                                                                                                                                            {
                                                                                                                                                                                                case 'T':
                                                                                                                                                                                                case 't':
                                                                                                                                                                                                    switch (h[24])
                                                                                                                                                                                                    {
                                                                                                                                                                                                        case 'S':
                                                                                                                                                                                                        case 's':
                                                                                                                                                                                                            if (h[25] != '\0')
                                                                                                                                                                                                                return INVALID_REQUEST_HEADER;
                                                                                                                                                                                                            return REQUEST_HEADER_UPGRADE_INSECURE_REQUESTS;
                                                                                                                                                                                                        default:
                                                                                                                                                                                                            return INVALID_REQUEST_HEADER;
                                                                                                                                                                                                    }
                                                                                                                                                                                                default:
                                                                                                                                                                                                    return INVALID_REQUEST_HEADER;
                                                                                                                                                                                            }
                                                                                                                                                                                        default:
                                                                                                                                                                                            return INVALID_REQUEST_HEADER;
                                                                                                                                                                                    }
                                                                                                                                                                                default:
                                                                                                                                                                                    return INVALID_REQUEST_HEADER;
                                                                                                                                                                            }
                                                                                                                                                                        default:
                                                                                                                                                                            return INVALID_REQUEST_HEADER;
                                                                                                                                                                    }
                                                                                                                                                                default:
                                                                                                                                                                    return INVALID_REQUEST_HEADER;
                                                                                                                                                            }
                                                                                                                                                        default:
                                                                                                                                                            return INVALID_REQUEST_HEADER;
                                                                                                                                                    }
                                                                                                                                                default:
                                                                                                                                                    return INVALID_REQUEST_HEADER;
                                                                                                                                            }
                                                                                                                                        default:
                                                                                                                                            return INVALID_REQUEST_HEADER;
                                                                                                                                    }
                                                                                                                                default:
                                                                                                                                    return INVALID_REQUEST_HEADER;
                                                                                                                            }
                                                                                                                        default:
                                                                                                                            return INVALID_REQUEST_HEADER;
                                                                                                                    }
                                                                                                                default:
                                                                                                                    return INVALID_REQUEST_HEADER;
                                                                                                            }
                                                                                                        default:
                                                                                                            return INVALID_REQUEST_HEADER;
                                                                                                    }
                                                                                                default:
                                                                                                    return INVALID_REQUEST_HEADER;
                                                                                            }
                                                                                        default:
                                                                                            return INVALID_REQUEST_HEADER;
                                                                                    }
                                                                                default:
                                                                                    return INVALID_REQUEST_HEADER;
                                                                            }
                                                                        default:
                                                                            return INVALID_REQUEST_HEADER;
                                                                    }
                                                                default:
                                                                    return INVALID_REQUEST_HEADER;
                                                            }
                                                        default:
                                                            return INVALID_REQUEST_HEADER;
                                                    }
                                                default:
                                                    return INVALID_REQUEST_HEADER;
                                            }
                                        default:
                                            return INVALID_REQUEST_HEADER;
                                    }
                                default:
                                    return INVALID_REQUEST_HEADER;
                            }
                        default:
                            return INVALID_REQUEST_HEADER;
                    }
                case 'S':
                case 's':
                    switch (h[2])
                    {
                        case 'E':
                        case 'e':
                            switch (h[3])
                            {
                                case 'R':
                                case 'r':
                                    switch (h[4])
                                    {
                                        case '-':
                                            switch (h[5])
                                            {
                                                case 'A':
                                                case 'a':
                                                    switch (h[6])
                                                    {
                                                        case 'G':
                                                        case 'g':
                                                            switch (h[7])
                                                            {
                                                                case 'E':
                                                                case 'e':
                                                                    switch (h[8])
                                                                    {
                                                                        case 'N':
                                                                        case 'n':
                                                                            switch (h[9])
                                                                            {
                                                                                case 'T':
                                                                                case 't':
                                                                                    if (h[10] != '\0')
                                                                                        return INVALID_REQUEST_HEADER;
                                                                                    return REQUEST_HEADER_USER_AGENT;
                                                                                default:
                                                                                    return INVALID_REQUEST_HEADER;
                                                                            }
                                                                        default:
                                                                            return INVALID_REQUEST_HEADER;
                                                                    }
                                                                default:
                                                                    return INVALID_REQUEST_HEADER;
                                                            }
                                                        default:
                                                            return INVALID_REQUEST_HEADER;
                                                    }
                                                default:
                                                    return INVALID_REQUEST_HEADER;
                                            }
                                        default:
                                            return INVALID_REQUEST_HEADER;
                                    }
                                default:
                                    return INVALID_REQUEST_HEADER;
                            }
                        default:
                            return INVALID_REQUEST_HEADER;
                    }
                default:
                    return INVALID_REQUEST_HEADER;
            }
        default:
            return INVALID_REQUEST_HEADER;
    }
}

// function must pass args char* str buffer not more than HTTP_HEADER_NAME_MAX_LEN
int http_general_header_to_str(http_general_header_t h, char* str, unsigned char str_len)
{
    int n;

    if (str == NULL)
        return 1;
    if (h < 0 || (size_t)h >= ARRAY_SIZE(general_header_str))
        return 1;
    if (str_len == 0)
        return 2;

    n = snprintf(str, str_len, "%s:", general_header_str[h]);
    if (n < 0 || (size_t)n >= str_len)
        return 2;
    return 0;
}

int http_request_header_to_str(http_request_header_t h, char* str, unsigned char str_len)
{
    int n;

    if (str == NULL)
        return 1;
    if (h < 0 || (size_t)h >= ARRAY_SIZE(request_header_str))
        return 1;
    if (str_len == 0)
        return 2;

    n = snprintf(str, str_len, "%s:", request_header_str[h]);
    if (n < 0 || (size_t)n >= str_len)
        return 2;
    return 0;
}

int http_entity_header_to_str(http_entity_header_t h, char* str, unsigned char str_len)
{
    int n;

    if (str == NULL)
        return 1;
    if (h < 0 || (size_t)h >= ARRAY_SIZE(entity_header_str))
        return 1;
    if (str_len == 0)
        return 2;

    n = snprintf(str, str_len, "%s:", entity_header_str[h]);
    if (n < 0 || (size_t)n >= str_len)
        return 2;
    return 0;
}

int http_response_header_to_str(http_response_header_t h, char* str, unsigned char str_len)
{
    int n;

    if (str == NULL)
        return 1;
    if (h < 0 || (size_t)h >= ARRAY_SIZE(response_header_str))
        return 1;
    if (str_len == 0)
        return 2;

    n = snprintf(str, str_len, "%s:", response_header_str[h]);
    if (n < 0 || (size_t)n >= str_len)
        return 2;
    return 0;
}

int init_http_request_header_node(http_header_node_t** header_node, const char http_header_name[], const char http_header_value[])
{
    http_header_type_t type;
    int http_header;
    http_header_node_t *node;

    if (header_node == NULL || http_header_name == NULL || http_header_value == NULL)
        return 1;
    *header_node = NULL;

    if ((http_header = str_to_http_general_header(http_header_name)) != INVALID_GENERAL_HEADER)
        type = http_general_header;
    else if ((http_header = str_to_http_entity_header(http_header_name)) != INVALID_ENTITY_HEADER)
        type = http_entity_header;
    else if ((http_header = str_to_http_request_header(http_header_name)) != INVALID_REQUEST_HEADER)
        type = http_request_header;
    else
        return 1;// header not found in the list of implemented headers

    node = (http_header_node_t*)malloc(sizeof(http_header_node_t));
    if (node == NULL)
        return 2;// problem with allocating resources

    node->type = type;
    node->http_header = http_header;
    snprintf(node->http_header_value, sizeof(node->http_header_value), "%s", http_header_value);
    node->next = NULL;
    *header_node = node;

    return 0;// all good
}

int init_http_response_header_node(http_header_node_t** header_node, const char http_header_name[], const char http_header_value[])
{
    http_header_type_t type;
    int http_header;
    http_header_node_t *node;

    if (header_node == NULL || http_header_name == NULL || http_header_value == NULL)
        return 1;
    *header_node = NULL;

    if ((http_header = str_to_http_general_header(http_header_name)) != INVALID_GENERAL_HEADER)
        type = http_general_header;
    else if ((http_header = str_to_http_entity_header(http_header_name)) != INVALID_ENTITY_HEADER)
        type = http_entity_header;
    else if ((http_header = str_to_http_response_header(http_header_name)) != INVALID_RESPONSE_HEADER)
        type = http_response_header;
    else
        return 1;// header not found in the list of added

    if (type == http_entity_header && http_header == ENTITY_HEADER_CONTENT_TYPE &&
        validation_content_type(http_header_value) != 0)
        return 3;// Wrong content type(text/html and so on)

    node = (http_header_node_t*)malloc(sizeof(http_header_node_t));
    if (node == NULL)
        return 2;// no resources to be allocated

    node->type = type;
    node->http_header = http_header;
    snprintf(node->http_header_value, sizeof(node->http_header_value), "%s", http_header_value);
    node->next = NULL;
    *header_node = node;

    return 0;// all good
}

int validation_content_type(const char *ct)
{
    size_t len;
    size_t i;

    if (ct == NULL)
        return INVALID_ENTITY_HEADER_MIME;

    while (*ct == ' ' || *ct == '\t')
        ++ct;

    len = strcspn(ct, "; \t\r\n");
    if (len == 0)
        return INVALID_ENTITY_HEADER_MIME;

    for (i = 0; i < ARRAY_SIZE(content_type_str); ++i)
        if (strlen(content_type_str[i]) == len &&
            strncasecmp(ct, content_type_str[i], len) == 0)
            return 0;

    return INVALID_ENTITY_HEADER_MIME;
}

void destroy_http_header_node(http_header_node_t* header_node)
{
    if (header_node == NULL)
        return;
    free(header_node);
}

http_headers_list_t* init_http_headers_list(http_header_node_t* first_node)
{
    http_headers_list_t* hl;

    if (first_node == NULL)
        return NULL;
    if ((hl = (http_headers_list_t*)malloc(sizeof(http_headers_list_t))) == NULL)
        return NULL;
    hl->first = first_node;
    hl->limit = HEADERS_LIMIT;
    hl->capacity = 1;

    return hl;
}

void destroy_http_headers_list(http_headers_list_t* hl)
{
    http_header_node_t* current;
    http_header_node_t* tmp;

    if (hl == NULL)
        return;

    current = hl->first;
    while (current != NULL)
    {
        tmp = current->next;
        destroy_http_header_node(current);
        current = tmp;
    }

    free(hl);
}

int push_http_header_to_list(http_headers_list_t* list, http_header_node_t* header)
{
    http_header_node_t* current;

    if (list == NULL || header == NULL)
        return -1;

    if (list->capacity >= list->limit)
        return 1;

    header->next = NULL;
    if (list->first == NULL)
    {
        list->first = header;
        list->capacity = 1;
        return 0;
    }

    current = list->first;
    while (current->next != NULL)
        current = current->next;

    current->next = header;
    list->capacity++;
    return 0;
}

http_request_t* init_http_request()
{
    http_request_t* hr;

    if ((hr = (http_request_t*)calloc(1, sizeof(http_request_t))) == NULL)
        return NULL;
    hr->headers = NULL;
    hr->req_line.method = INVALID_METHOD;
    hr->req_line.http_version = INVALID_PROTO;
    hr->parsing_result = 0;

    return hr;
}

void delete_http_request(http_request_t* hr)
{
    if (hr == NULL)
        return;
    // destroy all objects
    if (hr->headers != NULL)
        destroy_http_headers_list(hr->headers);

    free(hr);
}

int create_http_request(http_request_t* request, http_headers_list_t* list, http_request_line_t req_line)
{
    if (request == NULL)
        return -1;

    if (request->headers != NULL && request->headers != list)
        destroy_http_headers_list(request->headers);

    request->headers = list;
    request->req_line.method = req_line.method;
    request->req_line.http_version = req_line.http_version;
    snprintf(request->req_line.request_URI, sizeof(request->req_line.request_URI),
             "%s", req_line.request_URI);
    request->parsing_result = 0;

    return 0;
}

int create_http_response(http_response_t *response, http_headers_list_t* list, http_status_line_t status)
{
    if (response == NULL)
        return -1;

    if (response->headers != NULL && response->headers != list)
        destroy_http_headers_list(response->headers);

    response->sl = status;
    response->headers = list;
    response->message_body_size = 0;
    response->error_message = NULL;

    return 0;
}

int header_name_to_str_value_by_type(const http_header_node_t* node, char name[], char value[])
{
    int ret;

    if (node == NULL || name == NULL || value == NULL)
        return 1;

    switch (node->type)
    {
    case http_entity_header:
        ret = http_entity_header_to_str(node->http_header, name, HTTP_HEADER_NAME_MAX_LEN);
        break;
    case http_general_header:
        ret = http_general_header_to_str(node->http_header, name, HTTP_HEADER_NAME_MAX_LEN);
        break;
    case http_request_header:
        ret = http_request_header_to_str(node->http_header, name, HTTP_HEADER_NAME_MAX_LEN);
        break;
    case http_response_header:
        ret = http_response_header_to_str(node->http_header, name, HTTP_HEADER_NAME_MAX_LEN);
        break;
    default:
        return 1;
    }

    if (ret != 0)
        return ret;

    ret = snprintf(value, HTTP_HEADER_VALUE_MAX_LEN, "%s", node->http_header_value);
    if (ret < 0 || ret >= HTTP_HEADER_VALUE_MAX_LEN)
        return 2;

    return 0;
}

//Status-Line = HTTP-Version SP Status-Code SP Reason-Phrase CRLF
int status_line_to_str(char* str, http_protocol_version_t p, http_reason_code_t r, unsigned char str_len)
{
    char proto[HTTP_PROTOCOL_VERSION_MAX_LENGTH];
    char reason_str[REASON_CODE_NAME_MAX_LENGTH];
    int n;

    if (str == NULL)
        return 1;
    if (str_len == 0)
        return 2;

    if (reason_code_to_str(reason_str, r, (unsigned char)sizeof(reason_str)) != 0)
        return 1;
    if (http_protocol_code_to_str(proto, p, (unsigned char)sizeof(proto)) != 0)
        return 1;

    n = snprintf(str, str_len, "%s %s", proto, reason_str);
    if (n < 0 || (size_t)n >= str_len)
        return 2;

    return 0;
}

/* Requests */

int process_http_data(http_request_t *req, char *rd)
{
    char *line;
    char *eol;
    int ret_code;
    u_int_t count = 0;
    int got_request_line = 0;
    http_header_node_t* header_node = NULL;
    http_headers_list_t* header_list = NULL;
    http_request_line_t req_line;
    char header[HTTP_HEADER_NAME_MAX_LEN], value[HTTP_HEADER_VALUE_MAX_LEN];

    if (req == NULL || rd == NULL)
        return -1;

    if (req->headers != NULL)
    {
        destroy_http_headers_list(req->headers);
        req->headers = NULL;
    }

    memset(&req_line, 0, sizeof(req_line));
    req_line.method = INVALID_METHOD;
    req_line.http_version = INVALID_PROTO;

    line = rd;
    while (line != NULL && *line != '\0')
    {
        eol = strchr(line, '\n');
        if (eol != NULL)
        {
            *eol = '\0';
            if (eol > line && eol[-1] == '\r')
                eol[-1] = '\0';
        }

        if (*line == '\0')
            break;// end of headers

        if (!got_request_line)
        {
            if (parse_request_line(&req_line, line) != 0)
            {
                req->parsing_result = 1;
                return 0;
            }
            got_request_line = 1;
        }
        else
        {
            if (count >= HEADERS_LIMIT)
                break;

            if (parse_http_header_line(line, header, value) != 0)
            {
                destroy_http_headers_list(header_list);
                req->parsing_result = 1;
                return 0;
            }

            ret_code = init_http_request_header_node(&header_node, header, value);
            if (ret_code == 0)
            {
                if (header_list == NULL)
                {
                    header_list = init_http_headers_list(header_node);
                    if (header_list == NULL)
                    {
                        destroy_http_header_node(header_node);
                        req->parsing_result = 1;
                        return 1;
                    }
                }
                else if (push_http_header_to_list(header_list, header_node) != 0)
                {
                    destroy_http_header_node(header_node);
                    destroy_http_headers_list(header_list);
                    req->parsing_result = 1;
                    return 1;
                }
                header_node = NULL;
                count++;
            }
            else if (ret_code != 1)
            {
                destroy_http_headers_list(header_list);
                req->parsing_result = 1;
                return 1;
            }
            // ret_code == 1: unknown header, skip it
        }

        if (eol == NULL)
            break;
        line = eol + 1;
    }

    if (!got_request_line)
    {
        req->parsing_result = 1;
        return 0;
    }

    req->parsing_result = 0;
    create_http_request(req, header_list, req_line);
    // TODO return a pointer to message_body if request method allows this(i.e.POST)
    return 0;
}

// Function parses Header Line like
// Host: ya.ru
int parse_http_header_line(char* header_line, char* header, char *value)
{
    char *colon;
    char *name_start;
    char *name_end;
    char *val_start;
    size_t name_len;
    size_t val_len;

    if (header_line == NULL || header == NULL || value == NULL)
        return 1;

    colon = strchr(header_line, ':');
    if (colon == NULL)
        return 1;

    name_start = header_line;
    while (*name_start == ' ' || *name_start == '\t')
        ++name_start;
    name_end = colon;
    while (name_end > name_start && (name_end[-1] == ' ' || name_end[-1] == '\t'))
        --name_end;

    name_len = (size_t)(name_end - name_start);
    if (name_len == 0 || name_len >= HTTP_HEADER_NAME_MAX_LEN)
        return 1;
    memcpy(header, name_start, name_len);
    header[name_len] = '\0';

    val_start = colon + 1;
    while (*val_start == ' ' || *val_start == '\t')
        ++val_start;

    val_len = strlen(val_start);
    while (val_len > 0 &&
           (val_start[val_len - 1] == ' ' || val_start[val_len - 1] == '\t' ||
            val_start[val_len - 1] == '\r' || val_start[val_len - 1] == '\n'))
        --val_len;

    if (val_len >= HTTP_HEADER_VALUE_MAX_LEN)
        val_len = HTTP_HEADER_VALUE_MAX_LEN - 1;
    memcpy(value, val_start, val_len);
    value[val_len] = '\0';

    return 0;
}

// Function parses Request Line like
// GET /index.php HTTP/1.1
int parse_request_line(http_request_line_t* rl, char* rc)
{
    char *saveptr = NULL;
    char *tok;
    size_t len;

    if (rl == NULL || rc == NULL)
        return 1;

    len = strlen(rc);
    while (len > 0 && (rc[len - 1] == '\r' || rc[len - 1] == '\n'))
        rc[--len] = '\0';

    if (rc[0] == '\0' || rc[0] == ' ' || rc[0] == '\t')
        return 1;

    // Request Method
    tok = strtok_r(rc, SP, &saveptr);
    if (tok == NULL)
        return 1;
    rl->method = str_to_http_method(tok);
    if (rl->method == INVALID_METHOD)
        return 1;

    // URI
    // According to RFC2616 it may be
    // Request-URI    = "*" | absoluteURI | abs_path | authority
    // * asterisk(allowed in OPTIONS method)
    // absoluteURI like http://www.ya.ru(when request to proxy)
    // abs_path like /index.html
    // authority(for CONNECT method)
    tok = strtok_r(NULL, SP, &saveptr);
    if (tok == NULL)
        return 1;
    if (strlen(tok) >= REQUEST_URI_STRING_LENGTH)
        return 1;
    memcpy(rl->request_URI, tok, strlen(tok) + 1);

    // Request Protocol
    tok = strtok_r(NULL, SP, &saveptr);
    if (tok == NULL)
        return 1;
    rl->http_version = str_to_http_protocol(tok);
    if (rl->http_version == INVALID_PROTO)
        return 1;

    if (strtok_r(NULL, SP, &saveptr) != NULL)
        return 1;

    return 0;
}

http_response_t* init_http_response(void)
{
    http_response_t* response;

    if ((response = (http_response_t*)calloc(1, sizeof(http_response_t))) == NULL)
        return NULL;

    response->headers = NULL;
    response->error_message = NULL;
    response->message_body_size = 0;
    response->sl.rc = 0;
    response->sl.hv = PROTO_HTTP11;// server implemented to serve HTTP/1.1

    return response;
}

void delete_http_response(http_response_t* response)
{
    if (response == NULL)
        return;
    if (response->headers != NULL)
        destroy_http_headers_list(response->headers);
    free(response);
}

int get_current_date_str(char* date)
{
    time_t t;
    struct tm tmv;

    if (date == NULL)
        return 1;

    t = time(NULL);
    if (gmtime_r(&t, &tmv) == NULL)
        return 1;
    if (strftime(date, DATE_HEADER_MAX_LENGTH, "%a, %d %b %Y %H:%M:%S GMT", &tmv) == 0)
        return 1;

    return 0;
}

// TODO replace by stat() ?
long get_file_size(int fd)
{
    off_t size;
    off_t current_pos;

    if (fd < 0)
        return -1;

    current_pos = lseek(fd, 0L, SEEK_CUR); //remember current pos
    if (current_pos == (off_t)-1)
        return -1;
    size = lseek(fd, 0L, SEEK_END); // file size
    if (size == (off_t)-1)
        return -1;
    if (lseek(fd, current_pos, SEEK_SET) == (off_t)-1) // return to initial pos
        return -1;

    return (long)size;
}

// converts file extension into mime type
// max file extension length is 5
http_entity_header_content_type_t get_file_MIME_type(const char* filename)
{
    char *fileExtension;
    http_entity_header_content_type_t mime = ENTITY_HEADER_CONTENT_TEXT_HTML;

    if (filename == NULL)
        return INVALID_ENTITY_HEADER_MIME;
    if ((fileExtension = strrchr(filename, '.')) == NULL)
        return INVALID_ENTITY_HEADER_MIME;

    for (int i = 0; file_ext[i] != NULL; ++i, ++mime)
        if (strcasecmp(fileExtension, file_ext[i]) == 0)
            return mime;
    return INVALID_ENTITY_HEADER_MIME;
}

int file_MIME_type_to_str(char* content_type, const char* filename, unsigned char type_len)
{
    http_entity_header_content_type_t ct;

    if (content_type == NULL)
        return -1;

    if ((ct = get_file_MIME_type(filename)) == INVALID_ENTITY_HEADER_MIME)
    {
        WriteLog("Invalid MIME type, unsupported file extension");
        return -1;
    }

    if (content_type_to_str(content_type, ct, type_len) != 0)
    {
        WriteLog("Insufficient buffer length for writing Content Type, content_type=%d", ct);
        return -1;
    }

    return 0;
}

// creates a serialized response to be sent to client
int process_http_response(char* response, http_response_t* rs, size_t str_len)
{
    char header_name[HTTP_HEADER_NAME_MAX_LEN], header_value[HTTP_HEADER_VALUE_MAX_LEN];
    char status_line[STATUS_LINE_MAX_LENGTH];
    http_header_node_t *cur;
    size_t used;
    size_t remaining;
    int n;

    if (response == NULL || rs == NULL || str_len == 0)
        return -1;
    if (rs->sl.rc == 0 || (rs->sl.hv != PROTO_HTTP10 && rs->sl.hv != PROTO_HTTP11))
        return -1;
    if (status_line_to_str(status_line, rs->sl.hv, rs->sl.rc,
                           (unsigned char)sizeof(status_line)) != 0)
        return -1;

    used = strlen(response);
    if (used >= str_len)
        return -1;

    remaining = str_len - used;
    n = snprintf(response + used, remaining, "%s\r\n", status_line);
    if (n < 0 || (size_t)n >= remaining)
        return -1;
    used += (size_t)n;

    if (rs->headers != NULL)
    {
        cur = rs->headers->first;
        // pushing all headers
        while (cur != NULL)
        {
            if (header_name_to_str_value_by_type(cur, header_name, header_value) != 0)
                return -1;

            remaining = str_len - used;
            n = snprintf(response + used, remaining, "%s %s\r\n", header_name, header_value);
            if (n < 0 || (size_t)n >= remaining)
                return -1;
            used += (size_t)n;
            cur = cur->next;
        }
    }

    if (str_len - used < 3)
        return -1;
    response[used++] = '\r';
    response[used++] = '\n';
    response[used] = '\0';

    return 0;
}

int set_reason_code(http_response_t* r, int code)
{
    if (r == NULL)
        return -1;

    switch (code)
    {
    case REASON_OK:
    case REASON_BAD_REQUEST:
    case REASON_ENTITY_TOO_LARGE:
    case REASON_INTERNAL_ERROR:
    case REASON_NOT_IMPLEMENTED:
    case REASON_NOT_FOUND:
    case REASON_FORBIDDEN:
        break;
    default:
        return -1;
    }

    r->sl.rc = (http_reason_code_t)code;
    return 0;
}

int add_header_to_response(http_response_t* resp, char* header_name, char* header_value)
{
    http_headers_list_t* list = NULL;
    http_header_node_t *node = NULL;
    char name[HTTP_HEADER_NAME_MAX_LEN];
    const char *start;
    size_t name_len;
    int ret;

    if (resp == NULL || header_name == NULL || header_value == NULL)
        return -1;

    start = header_name;
    while (isspace((unsigned char)*start))
        ++start;
    name_len = strcspn(start, ":");
    while (name_len > 0 && isspace((unsigned char)start[name_len - 1]))
        --name_len;
    if (name_len == 0 || name_len >= sizeof(name))
        return -1;
    memcpy(name, start, name_len);
    name[name_len] = '\0';

    if ((ret = init_http_response_header_node(&node, name, header_value)) != 0)
        return -1;

    if (resp->headers == NULL)
    {
        if ((list = init_http_headers_list(node)) == NULL)
        {
            destroy_http_header_node(node);
            return -1;
        }
        resp->headers = list;
        return 0;
    }

    ret = push_http_header_to_list(resp->headers, node);
    if (ret == -1)
    {
        destroy_http_header_node(node);
        return -1;
    }
    if (ret == 1)
    {
        destroy_http_header_node(node);
        WriteLog("Too many headers in response");
        return 1;
    }

    return 0;
}

int http_method_to_str(http_method_t h, char* str, unsigned char str_len)
{
    int n;

    if (str == NULL)
        return 1;
    if (h < 0 || (size_t)h >= ARRAY_SIZE(http_method_str))
        return 1;
    if (str_len == 0)
        return 2;

    n = snprintf(str, str_len, "%s", http_method_str[h]);
    if (n < 0 || (size_t)n >= str_len)
        return 2;
    return 0;
}

int add_file_as_message_body(http_response_t * response, const int fd, const char* filename, char flags)
{
    // this function adds only entity headers allowing sending files in a response
    long size;
    char content_type[128];
    http_entity_header_content_type_t ct;

    if (response == NULL || fd < 0)
        return -1;

    size = get_file_size(fd);
    if (size < 0)
        return -1;

    if ((ct = get_file_MIME_type(filename)) == INVALID_ENTITY_HEADER_MIME)
    {
        WriteLog("Invalid MIME type, unsupported file extension");
        return -1;
    }
    if (add_header_to_response(response, entity_header_str[ENTITY_HEADER_CONTENT_TYPE],
                               content_type_str[ct]) != 0)
        return 1;
    if (flags & SET_MSG_BODY)
    {
        long_to_str(content_type, size);
        response->message_body_size = size;
        if (add_header_to_response(response, entity_header_str[ENTITY_HEADER_CONTENT_LENGTH],
                                   content_type) != 0)
            return 1;
    }

    // then use sendfile() in a caller to send data to a client

    return 0;
}

// this function is useful to read response from cgi, fastcgi server or similar
int read_message_body_from_socket(http_response_t * response, const int socket, char flags)
{
    long size;
    ssize_t n;
    char content_type_len[128];

    if (response == NULL || socket < 0)
        return -1;

    n = read(socket, response->message_body, MAX_MSG_BODY_SIZE);
    if (n < 0)
        return -1;
    size = (long)n;

    if (add_header_to_response(response, entity_header_str[ENTITY_HEADER_CONTENT_TYPE],
                               content_type_str[CONTENT_TEXT_HTML]) != 0)
        return 1;
    if (flags & SET_MSG_BODY)
    {
        long_to_str(content_type_len, size);
        response->message_body_size = size;
        if (add_header_to_response(response, entity_header_str[ENTITY_HEADER_CONTENT_LENGTH],
                                   content_type_len) != 0)
            return 1;
    }

    return 0;
}

int add_error_message(http_response_t* response, char* error, char flags)
{
    // variable 'error' is a static buffer with html code of the error
    long size;
    char len[128];

    if (response == NULL || error == NULL)
        return -1;

    size = (long)strlen(error);
    long_to_str(len, size);

    if (add_header_to_response(response, entity_header_str[ENTITY_HEADER_CONTENT_TYPE],
                               content_type_str[CONTENT_TEXT_HTML]) != 0)
        return 1;
    if (flags & SET_MSG_BODY)
    {
        response->message_body_size = size;
        if (add_header_to_response(response, entity_header_str[ENTITY_HEADER_CONTENT_LENGTH],
                                   len) != 0)
            return 1;
        response->error_message = error;
    }
    return 0;
    // then use write(), send() or sendto() etc syscalls
}

int create_error_message(http_response_t* response, int error, char flags)
{
    if (response == NULL)
        return 1;

    switch (error)
    {
    case REASON_NOT_FOUND:
        if (set_reason_code(response, REASON_NOT_FOUND) != 0 ||
            add_error_message(response, not_found_error, flags) != 0)
            return 1;
        break;
    case REASON_BAD_REQUEST:
        if (set_reason_code(response, REASON_BAD_REQUEST) != 0 ||
            add_error_message(response, bad_request_error, flags) != 0)
            return 1;
        break;
    case REASON_FORBIDDEN:
        if (set_reason_code(response, REASON_FORBIDDEN) != 0 ||
            add_error_message(response, forbidden_error, flags) != 0)
            return 1;
        break;
    case REASON_ENTITY_TOO_LARGE:
        if (set_reason_code(response, REASON_ENTITY_TOO_LARGE) != 0 ||
            add_error_message(response, entity_too_large_error, flags) != 0)
            return 1;
        break;
    case REASON_NOT_IMPLEMENTED:
        if (set_reason_code(response, REASON_NOT_IMPLEMENTED) != 0 ||
            add_error_message(response, not_implemented_error, flags) != 0)
            return 1;
        break;
    case REASON_INTERNAL_ERROR:
        if (set_reason_code(response, REASON_INTERNAL_ERROR) != 0 ||
            add_error_message(response, internal_error, flags) != 0)
            return 1;
        break;
    default:
        return 1;
    }

    return 0;
}

// finds a header in http_request_t by name
// hnl: pointer to optional starting header node; if NULL or *hnl is NULL, starts from hr->headers->first
// hr: request whose header list is used if hnl or *hnl is NULL
// header: header name to find(case-insensitive)
// returns pointer to the found header node or NULL if not found/invalid args
http_header_node_t* find_header_by_name(http_header_node_t** hnl, const http_request_t* hr, const char* header)
{
    http_header_node_t* tmp = NULL;
    int header_id;
    http_header_type_t type;

    if (header == NULL)
        return NULL;

    if (hnl != NULL && *hnl != NULL)
        tmp = *hnl;
    else if (hr != NULL && hr->headers != NULL)
        tmp = hr->headers->first;
    else
        return NULL;

    if ((header_id = str_to_http_request_header(header)) != INVALID_REQUEST_HEADER)
        type = http_request_header;
    else if ((header_id = str_to_http_general_header(header)) != INVALID_GENERAL_HEADER)
        type = http_general_header;
    else if ((header_id = str_to_http_entity_header(header)) != INVALID_ENTITY_HEADER)
        type = http_entity_header;
    else if ((header_id = str_to_http_response_header(header)) != INVALID_RESPONSE_HEADER)
        type = http_response_header;
    else
        return NULL;

    while (tmp != NULL)
    {
        if (tmp->type == type && tmp->http_header == header_id)
            return tmp;
        tmp = tmp->next;
    }
    return NULL;
}


// finds a header in http_request_t by header type and header enum value
// hnl: pointer to optional starting header node; if NULL or *hnl is NULL, starts from hr->headers->first
// hr: request whose header list is used if hnl or *hnl is NULL
// header_type: http_header_type_t value
// header: header enum value for the given type
// returns pointer to the found header node or NULL if not found
http_header_node_t* find_header_by_type(http_header_node_t** hnl, const http_request_t* hr, int header_type, int header)
{
    http_header_node_t* tmp = NULL;

    if (hnl != NULL && *hnl != NULL)
        tmp = *hnl;
    else if (hr != NULL && hr->headers != NULL)
        tmp = hr->headers->first;
    else
        return NULL;

    while (tmp != NULL)
    {
        if (tmp->type == header_type && tmp->http_header == header)
            return tmp;
        tmp = tmp->next;
    }
    return NULL;
}

void print_request(http_request_t* r)
{
    char proto[HTTP_PROTOCOL_VERSION_MAX_LENGTH];
    char method[HTTP_METHOD_MAX_LEN];
    http_header_node_t* node;
    char header_name[HTTP_HEADER_NAME_MAX_LEN], header_value[HTTP_HEADER_VALUE_MAX_LEN];

    if (r == NULL)
        return;

    printf("Request Line:\n");
    if (http_method_to_str(r->req_line.method, method, sizeof(method)) != 0)
        snprintf(method, sizeof(method), "INVALID");
    printf("Method: %s\n", method);
    printf("URI: %s\n", r->req_line.request_URI);
    if (http_protocol_code_to_str(proto, r->req_line.http_version, sizeof(proto)) != 0)
        snprintf(proto, sizeof(proto), "INVALID");
    printf("Protocol: %s\n", proto);
    printf("Headers:\n");

    if (r->headers != NULL)
    {
        node = r->headers->first;
        while (node != NULL)
        {
            if (header_name_to_str_value_by_type(node, header_name, header_value) == 0)
                printf("%s %s\n", header_name, header_value);
            node = node->next;
        }
    }
    printf("\n");
}
