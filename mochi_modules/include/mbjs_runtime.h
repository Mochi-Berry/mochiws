/* mbjs_runtime.h — ABI compatibility layer (vendored per native module).
 *
 * The engine's old mbjs_runtime.h no longer exists: the C API was flattened, so
 * every entry point is now called directly as MBJS_<name>(...) and the engine
 * export table (269 MBJS_* symbols in mbjs.exe) is the ABI.
 *
 * A native module still does NOT link the engine. It resolves the handful of
 * symbols it needs from the host image at load time and then calls them through
 * this struct. Consequences that matter:
 *
 *   - one engine in the process, not two (linking libmbjs.a gives a second
 *     engine and segfaults on load: exit 139, no JS output);
 *   - no import library required, so a module builds against only the headers
 *     and loads into any host that exports the same symbol names.
 *
 * Field order is ABI: append new APIs at the end, never reorder or remove,
 * because a module compiled against one revision of this struct must still load
 * into a host exporting the same symbols.
 */
#ifndef MBJS_RUNTIME_H
#define MBJS_RUNTIME_H

#include "mbjs.h"

#ifdef _WIN32
#include <windows.h>
#endif

/* MBJS_ToCStringLen is a header inline over the exported MBJS_ToCStringLen2
   (4 args, the last one a cesu8 flag). Keep the historical 3-arg field and
   bridge the missing argument here, so call sites keep their shape. */
static const char *(*mbjs_rt_tcs2)(MBJSContext *ctx, size_t *plen,
                                   MBJSValueConst val, int cesu8);

static const char *mbjs_rt_to_cstring_len(MBJSContext *ctx, size_t *plen,
                                          MBJSValueConst val)
{
    return mbjs_rt_tcs2 ? mbjs_rt_tcs2(ctx, plen, val, 0) : NULL;
}

typedef struct MBJSRuntime {
    /* 1 once mbjs_runtime_resolve() has succeeded; the guard in the modules */
    int ready;

    /* strings */
    const char *(*ToCStringLen)(MBJSContext *ctx, size_t *plen, MBJSValueConst val);
    MBJSValue (*NewStringLen)(MBJSContext *ctx, const char *str, size_t len);
    void (*FreeCString)(MBJSContext *ctx, const char *ptr);

    /* errors */
    MBJSValue (*ThrowTypeError)(MBJSContext *ctx, const char *fmt, ...);

    /* values */
    int (*ToFloat64)(MBJSContext *ctx, double *pres, MBJSValueConst val);
    MBJSValue (*NewBigInt64)(MBJSContext *ctx, int64_t v);
    int (*ToBigInt64)(MBJSContext *ctx, int64_t *pres, MBJSValueConst val);
    MBJSValue (*NewBigUint64)(MBJSContext *ctx, uint64_t v);
    int (*ToBigUint64)(MBJSContext *ctx, uint64_t *pres, MBJSValueConst val);

    /* module machinery */
    MBJSModuleDef *(*NewCModule)(MBJSContext *ctx, const char *name,
                                 MBJSModuleInitFunc *func);
    int (*AddModuleExportList)(MBJSContext *ctx, MBJSModuleDef *m,
                               const MBJSCFunctionListEntry *tab, int len);
    int (*SetModuleExportList)(MBJSContext *ctx, MBJSModuleDef *m,
                               const MBJSCFunctionListEntry *tab, int len);
} MBJSRuntime;

/*
 * Fill rt from the host image. Returns the name of the first symbol the host
 * does not export, or NULL when the module can run. The host is the executable
 * this module was loaded into, which is where the engine lives.
 */
static const char *mbjs_runtime_resolve(MBJSRuntime *rt)
{
    struct { const char *name; void **slot; } tab[] = {
        { "MBJS_ToCStringLen2",     (void **)&mbjs_rt_tcs2 },
        { "MBJS_NewStringLen",      (void **)&rt->NewStringLen },
        { "MBJS_FreeCString",       (void **)&rt->FreeCString },
        { "MBJS_ThrowTypeError",    (void **)&rt->ThrowTypeError },
        { "MBJS_ToFloat64",         (void **)&rt->ToFloat64 },
        { "MBJS_NewBigInt64",       (void **)&rt->NewBigInt64 },
        { "MBJS_ToBigInt64",        (void **)&rt->ToBigInt64 },
        { "MBJS_NewBigUint64",      (void **)&rt->NewBigUint64 },
        { "MBJS_ToBigUint64",       (void **)&rt->ToBigUint64 },
        { "MBJS_NewCModule",        (void **)&rt->NewCModule },
        { "MBJS_AddModuleExportList", (void **)&rt->AddModuleExportList },
        { "MBJS_SetModuleExportList", (void **)&rt->SetModuleExportList },
    };
    HMODULE host = GetModuleHandleA(NULL);
    size_t i;

    if (!host)
        return "host image";
    for (i = 0; i < sizeof(tab) / sizeof(tab[0]); i++) {
        *tab[i].slot = (void *)GetProcAddress(host, tab[i].name);
        if (!*tab[i].slot)
            return tab[i].name;
    }
    /* The ToCStringLen field is a bridge to MBJS_ToCStringLen2 above, not a
       host export, so it must be wired up here rather than through the table:
       a NULL field segfaults on the first string argument. */
    rt->ToCStringLen = mbjs_rt_to_cstring_len;
    rt->ready = 1;
    return NULL;
}

#endif /* MBJS_RUNTIME_H */