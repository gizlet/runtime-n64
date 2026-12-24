#define _GNU_SOURCE

#include <dlfcn.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define RETRO_ENVIRONMENT_GET_CORE_OPTIONS_VERSION 52
#define RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2 67
#define RETRO_NUM_CORE_OPTION_VALUES_MAX 128

struct retro_system_info {
    const char *library_name;
    const char *library_version;
    const char *valid_extensions;
    bool need_fullpath;
    bool block_extract;
};

struct retro_core_option_value {
    const char *value;
    const char *label;
};

struct retro_core_option_v2_definition {
    const char *key;
    const char *desc;
    const char *desc_categorized;
    const char *info;
    const char *info_categorized;
    const char *category_key;
    struct retro_core_option_value values[RETRO_NUM_CORE_OPTION_VALUES_MAX];
    const char *default_value;
};

struct retro_core_option_v2_category {
    const char *key;
    const char *desc;
    const char *info;
};

struct retro_core_options_v2 {
    struct retro_core_option_v2_category *categories;
    struct retro_core_option_v2_definition *definitions;
};

typedef bool (*retro_environment_t)(unsigned cmd, void *data);
typedef unsigned (*retro_api_version_fn)(void);
typedef void (*retro_get_system_info_fn)(struct retro_system_info *info);
typedef void (*retro_set_environment_fn)(retro_environment_t cb);

static bool g_saw_options_v2 = false;
static bool g_has_dynarec = false;
static bool g_dynarec_default = false;
static bool g_has_gliden64 = false;
static bool g_has_hle = false;

static bool probe_env_cb(unsigned cmd, void *data) {
    if (cmd == RETRO_ENVIRONMENT_GET_CORE_OPTIONS_VERSION) {
        if (data) *(unsigned *)data = 2;
        return true;
    }
    if (cmd == RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2 && data) {
        const struct retro_core_options_v2 *v2 = (const struct retro_core_options_v2 *)data;
        if (!v2->definitions) return false;
        g_saw_options_v2 = true;
        for (const struct retro_core_option_v2_definition *d = v2->definitions; d->key; d++) {
            if (strcmp(d->key, "mupen64plus-cpucore") == 0) {
                if (d->default_value && strcmp(d->default_value, "dynamic_recompiler") == 0) {
                    g_dynarec_default = true;
                }
                for (size_t i = 0; i < RETRO_NUM_CORE_OPTION_VALUES_MAX && d->values[i].value; i++) {
                    if (strcmp(d->values[i].value, "dynamic_recompiler") == 0) {
                        g_has_dynarec = true;
                    }
                }
            } else if (strcmp(d->key, "mupen64plus-rdp-plugin") == 0) {
                for (size_t i = 0; i < RETRO_NUM_CORE_OPTION_VALUES_MAX && d->values[i].value; i++) {
                    if (strcmp(d->values[i].value, "gliden64") == 0) {
                        g_has_gliden64 = true;
                    }
                }
            } else if (strcmp(d->key, "mupen64plus-rsp-plugin") == 0) {
                for (size_t i = 0; i < RETRO_NUM_CORE_OPTION_VALUES_MAX && d->values[i].value; i++) {
                    if (strcmp(d->values[i].value, "hle") == 0) {
                        g_has_hle = true;
                    }
                }
            }
        }
        return true;
    }
    return false;
}

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "usage: %s <path-to-mupen64plus_next_gles3_libretro.so>\n", argv[0]);
        return 2;
    }

    void *handle = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
    if (!handle) {
        fprintf(stderr, "core_probe: dlopen(%s) failed: %s\n", argv[1], dlerror());
        return 1;
    }

    retro_api_version_fn api_version = (retro_api_version_fn)dlsym(handle, "retro_api_version");
    retro_get_system_info_fn get_system_info = (retro_get_system_info_fn)dlsym(handle, "retro_get_system_info");
    retro_set_environment_fn set_environment = (retro_set_environment_fn)dlsym(handle, "retro_set_environment");
    if (!api_version || !get_system_info || !set_environment) {
        fprintf(stderr, "core_probe: missing required libretro symbols in %s\n", argv[1]);
        dlclose(handle);
        return 1;
    }

    unsigned ver = api_version();
    if (ver != 1) {
        fprintf(stderr, "core_probe: expected retro_api_version() == 1, got %u\n", ver);
        dlclose(handle);
        return 1;
    }

    struct retro_system_info info;
    memset(&info, 0, sizeof(info));
    get_system_info(&info);

    printf("core_probe: name=%s version=%s extensions=%s\n",
           info.library_name ? info.library_name : "(null)",
           info.library_version ? info.library_version : "(null)",
           info.valid_extensions ? info.valid_extensions : "(null)");

    if (!info.library_name || strcmp(info.library_name, "Mupen64Plus-Next") != 0) {
        fprintf(stderr, "core_probe: unexpected library_name: %s\n",
                info.library_name ? info.library_name : "(null)");
        dlclose(handle);
        return 1;
    }
    if (!info.library_version || !strstr(info.library_version, "-GLES3")) {
        fprintf(stderr, "core_probe: library_version missing -GLES3: %s\n",
                info.library_version ? info.library_version : "(null)");
        dlclose(handle);
        return 1;
    }
    if (!info.valid_extensions ||
        !strstr(info.valid_extensions, "z64") ||
        !strstr(info.valid_extensions, "n64") ||
        !strstr(info.valid_extensions, "v64")) {
        fprintf(stderr, "core_probe: unexpected valid_extensions: %s\n",
                info.valid_extensions ? info.valid_extensions : "(null)");
        dlclose(handle);
        return 1;
    }

    set_environment(probe_env_cb);
    if (!g_saw_options_v2 || !g_has_dynarec || !g_dynarec_default || !g_has_gliden64 || !g_has_hle) {
        fprintf(stderr,
                "core_probe: core options check failed (v2=%d dynarec=%d default=%d gliden64=%d hle=%d)\n",
                g_saw_options_v2, g_has_dynarec, g_dynarec_default, g_has_gliden64, g_has_hle);
        dlclose(handle);
        return 1;
    }

    printf("core_probe: verified ARM64 Dynarec (default), GLideN64 GLES3, RSP HLE\n");
    dlclose(handle);
    return 0;
}
