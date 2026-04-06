#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "php.h"
#include "php_ini.h"
#include "ext/standard/info.h"
#include "zend_exceptions.h"

/* -----------------------------------------------------------------------
 * Global state (maybe is bad, im check later)
 * ----------------------------------------------------------------------- */
static zend_long mg_limit_bytes = 0;
static zend_bool mg_watching = 0;

static void (*original_execute_ex)(zend_execute_data *) = NULL;

static void (*original_execute_internal)(zend_execute_data *, zval *) = NULL;

/* forward declarations */
static zend_long mg_get_rss(void);

static void mg_execute_ex(zend_execute_data *execute_data);

static void mg_execute_internal(zend_execute_data *execute_data, zval *return_value);

static zend_class_entry *memory_guard_ce;
static zend_class_entry *memory_limit_exception_ce;

/* forward declarations методов */
PHP_METHOD(MemoryGuard, watch);

PHP_METHOD(MemoryGuard, current);

PHP_METHOD(MemoryGuard, stop);

/* -----------------------------------------------------------------------
 * ArgInfo
 * ----------------------------------------------------------------------- */
ZEND_BEGIN_ARG_INFO_EX(arginfo_watch, 0, 0, 1)
    ZEND_ARG_TYPE_INFO(0, limit, IS_STRING, 0)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_INFO_EX(arginfo_no_args, 0, 0, 0)
ZEND_END_ARG_INFO()

static const zend_function_entry memory_guard_methods[] = {
    PHP_ME(MemoryGuard, watch, arginfo_watch, ZEND_ACC_PUBLIC | ZEND_ACC_STATIC)
    PHP_ME(MemoryGuard, current, arginfo_no_args, ZEND_ACC_PUBLIC | ZEND_ACC_STATIC)
    PHP_ME(MemoryGuard, stop, arginfo_no_args, ZEND_ACC_PUBLIC | ZEND_ACC_STATIC)
    PHP_FE_END
};

/* -----------------------------------------------------------------------
 * MINIT
 * ----------------------------------------------------------------------- */
PHP_MINIT_FUNCTION(memory_guard) {
    zend_class_entry ce;

    INIT_CLASS_ENTRY(ce, "MemoryLimitException", NULL);
    memory_limit_exception_ce = zend_register_internal_class_ex(&ce, zend_ce_exception);
    zend_declare_property_long(memory_limit_exception_ce, "currentBytes", sizeof("currentBytes") - 1, 0,
                               ZEND_ACC_PUBLIC);
    zend_declare_property_long(memory_limit_exception_ce, "limitBytes", sizeof("limitBytes") - 1, 0, ZEND_ACC_PUBLIC);


    INIT_CLASS_ENTRY(ce, "MemoryGuard", memory_guard_methods);
    memory_guard_ce = zend_register_internal_class(&ce);

    /* change hooks */
    original_execute_ex = zend_execute_ex;
    original_execute_internal = zend_execute_internal;
    zend_execute_ex = mg_execute_ex;
    zend_execute_internal = mg_execute_internal;

    return SUCCESS;
}

PHP_MINFO_FUNCTION(memory_guard) {
    php_info_print_table_start();
    php_info_print_table_header(2, "memory_guard support", "enabled");
    php_info_print_table_end();
}

zend_module_entry memory_guard_module_entry = {
    STANDARD_MODULE_HEADER,
    "memory_guard",
    NULL,
    PHP_MINIT(memory_guard),
    NULL, NULL, NULL,
    PHP_MINFO(memory_guard),
    "0.1.0",
    STANDARD_MODULE_PROPERTIES
};

#ifdef COMPILE_DL_MEMORY_GUARD
ZEND_GET_MODULE(memory_guard)
#endif

/* -----------------------------------------------------------------------
 * Hooks for MINIT
 * ----------------------------------------------------------------------- */
static void mg_check_and_throw(zval *return_value) {
    if (!mg_watching) {
        return;
    }

    zend_long rss = mg_get_rss();
    if (rss <= mg_limit_bytes) {
        return;
    }

    char msg[128];
    snprintf(msg, sizeof(msg), "Memory limit exceeded: %ld bytes used, limit %ld bytes",
             rss, mg_limit_bytes);

    zend_long mg_limit_bytes_tmp = mg_limit_bytes;

    mg_watching = 0;
    mg_limit_bytes = 0;

    if (return_value) {
        ZVAL_NULL(return_value);
    }
    zend_object *ex = zend_throw_exception(memory_limit_exception_ce, msg, 0);
    zend_update_property_long(memory_limit_exception_ce, ex, "currentBytes", sizeof("currentBytes") - 1, rss);
    zend_update_property_long(memory_limit_exception_ce, ex, "limitBytes", sizeof("limitBytes") - 1,
                              mg_limit_bytes_tmp);
}

static void mg_execute_internal(zend_execute_data *execute_data, zval *return_value) {
    if (original_execute_internal) {
        original_execute_internal(execute_data, return_value);
    } else {
        execute_internal(execute_data, return_value);
    }

    if (!EG(exception)) {
        mg_check_and_throw(return_value);
    }
}

static void mg_execute_ex(zend_execute_data *execute_data) {
    mg_check_and_throw(NULL);
    original_execute_ex(execute_data);
}

/* -----------------------------------------------------------------------
 * read rss from /proc/self/status
 * ----------------------------------------------------------------------- */
static zend_long mg_get_rss(void) {
    FILE *file = fopen("/proc/self/status", "r");
    if (!file) {
        return 0;
    }

    char line[256];
    zend_long rss_kb = 0;

    while (fgets(line, sizeof(line), file)) {
        if (strncmp(line, "VmRSS:", 6) == 0) {
            sscanf(line, "VmRSS: %ld kB", &rss_kb);
            break;
        }
    }

    fclose(file);
    return rss_kb * 1024;
}

/* -----------------------------------------------------------------------
 * mY Methos
 * ----------------------------------------------------------------------- */
PHP_METHOD(MemoryGuard, watch) {
    zend_string *limit_str;

    ZEND_PARSE_PARAMETERS_START(1, 1)
        Z_PARAM_STR(limit_str)
    ZEND_PARSE_PARAMETERS_END();

    char *input = ZSTR_VAL(limit_str);
    char *unit;
    zend_long limit = strtol(input, &unit, 10);

    if (unit == input) {
        zend_throw_exception(zend_ce_value_error,
                             "Invalid limit format, expected e.g. '50MB'", 0);
        RETURN_THROWS();
    }

    zend_bool valid_unit = 1;
    if (strcasecmp(unit, "GB") == 0) {
        mg_limit_bytes = limit * 1024 * 1024 * 1024;
    } else if (strcasecmp(unit, "MB") == 0) {
        mg_limit_bytes = limit * 1024 * 1024;
    } else if (strcasecmp(unit, "KB") == 0) {
        mg_limit_bytes = limit * 1024;
    } else if (strcasecmp(unit, "B") == 0) {
        mg_limit_bytes = limit;
    } else {
        valid_unit = 0;
    }

    if (!valid_unit) {
        zend_throw_exception(zend_ce_value_error,
                             "Unknown unit, expected B/KB/MB/GB", 0);
        RETURN_THROWS();
    }

    mg_watching = (limit > 0);
}

PHP_METHOD(MemoryGuard, current) {
    ZEND_PARSE_PARAMETERS_NONE();
    RETURN_LONG(mg_get_rss());
}

PHP_METHOD(MemoryGuard, stop) {
    ZEND_PARSE_PARAMETERS_NONE();
    mg_limit_bytes = 0;
    mg_watching = 0;
}
