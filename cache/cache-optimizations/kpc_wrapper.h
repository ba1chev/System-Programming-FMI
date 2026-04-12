#pragma once
// =============================================================================
// PerfCounters — C++ wrapper around Apple's private kperf/kperfdata frameworks
// for reading hardware performance counters (cache misses, cycles, etc.)
// on macOS Apple Silicon (M1–M4). Requires root privileges.
//
// Based on: https://gist.github.com/ibireme/173517c208c7dc333ba962c1f0d67d12
// =============================================================================

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <dlfcn.h>
#include <functional>

namespace PerfCounters {

// ---- type aliases matching the kernel API -----------------------------------

using u8    = uint8_t;
using u32   = uint32_t;
using u64   = uint64_t;
using i32   = int32_t;
using usize = size_t;
using kpc_config_t = u64;

// ---- KPC class constants ----------------------------------------------------

static constexpr u32 KPC_CLASS_FIXED            = 0;
static constexpr u32 KPC_CLASS_CONFIGURABLE     = 1;
static constexpr u32 KPC_CLASS_FIXED_MASK       = 1u << KPC_CLASS_FIXED;
static constexpr u32 KPC_CLASS_CONFIGURABLE_MASK= 1u << KPC_CLASS_CONFIGURABLE;
static constexpr int KPC_MAX_COUNTERS           = 32;

// ---- kpep structs (reverse-engineered) --------------------------------------

struct kpep_event {
    const char *name;
    const char *description;
    const char *errata;
    const char *alias;
    const char *fallback;
    u32 mask;
    u8  number;
    u8  umask;
    u8  reserved;
    u8  is_fixed;
};

struct kpep_db {
    const char *name;
    const char *cpu_id;
    const char *marketing_name;
    void *plist_data;
    void *event_map;
    kpep_event *event_arr;
    kpep_event **fixed_event_arr;
    void *alias_map;
    usize reserved_1;
    usize reserved_2;
    usize reserved_3;
    usize event_count;
    usize alias_count;
    usize fixed_counter_count;
    usize config_counter_count;
    usize power_counter_count;
    u32 archtecture;
    u32 fixed_counter_bits;
    u32 config_counter_bits;
    u32 power_counter_bits;
};

struct kpep_config {
    kpep_db *db;
    kpep_event **ev_arr;
    usize *ev_map;
    usize *ev_idx;
    u32   *flags;
    u64   *kpc_periods;
    usize  event_count;
    usize  counter_count;
    u32    classes;
    u32    config_counter;
    u32    power_counter;
    u32    reserved;
};

// ---- function pointer declarations ------------------------------------------

static int  (*kpc_cpu_string)(char *buf, usize buf_size);
static u32  (*kpc_get_counting)(void);
static int  (*kpc_set_counting)(u32 classes);
static u32  (*kpc_get_thread_counting)(void);
static int  (*kpc_set_thread_counting)(u32 classes);
static u32  (*kpc_get_config_count)(u32 classes);
static u32  (*kpc_get_counter_count)(u32 classes);
static int  (*kpc_set_config)(u32 classes, kpc_config_t *config);
static int  (*kpc_get_config)(u32 classes, kpc_config_t *config);
static int  (*kpc_get_thread_counters)(u32 tid, u32 buf_count, u64 *buf);
static int  (*kpc_force_all_ctrs_set)(int val);
static int  (*kpc_force_all_ctrs_get)(int *val_out);

static int  (*kpep_config_create)(kpep_db *db, kpep_config **cfg_ptr);
static void (*kpep_config_free)(kpep_config *cfg);
static int  (*kpep_config_add_event)(kpep_config *cfg, kpep_event **ev_ptr, u32 flag, u32 *err);
static int  (*kpep_config_force_counters)(kpep_config *cfg);
static int  (*kpep_config_events_count)(kpep_config *cfg, usize *count_ptr);
static int  (*kpep_config_kpc)(kpep_config *cfg, kpc_config_t *buf, usize buf_size);
static int  (*kpep_config_kpc_count)(kpep_config *cfg, usize *count_ptr);
static int  (*kpep_config_kpc_classes)(kpep_config *cfg, u32 *classes_ptr);
static int  (*kpep_config_kpc_map)(kpep_config *cfg, usize *buf, usize buf_size);

static int  (*kpep_db_create)(const char *name, kpep_db **db_ptr);
static void (*kpep_db_free)(kpep_db *db);
static int  (*kpep_db_event)(kpep_db *db, const char *name, kpep_event **ev_ptr);

// ---- dynamic library loading ------------------------------------------------

namespace Detail {

struct LibSymbol {
    const char *name;
    void **impl;
};

#define KPC_SYM(name) { #name, reinterpret_cast<void**>(&name) }

static const LibSymbol kperf_symbols[] = {
    KPC_SYM(kpc_cpu_string),
    KPC_SYM(kpc_set_counting),
    KPC_SYM(kpc_get_counting),
    KPC_SYM(kpc_set_thread_counting),
    KPC_SYM(kpc_get_thread_counting),
    KPC_SYM(kpc_get_config_count),
    KPC_SYM(kpc_get_counter_count),
    KPC_SYM(kpc_set_config),
    KPC_SYM(kpc_get_config),
    KPC_SYM(kpc_get_thread_counters),
    KPC_SYM(kpc_force_all_ctrs_set),
    KPC_SYM(kpc_force_all_ctrs_get),
};

static const LibSymbol kperfdata_symbols[] = {
    KPC_SYM(kpep_config_create),
    KPC_SYM(kpep_config_free),
    KPC_SYM(kpep_config_add_event),
    KPC_SYM(kpep_config_force_counters),
    KPC_SYM(kpep_config_events_count),
    KPC_SYM(kpep_config_kpc),
    KPC_SYM(kpep_config_kpc_count),
    KPC_SYM(kpep_config_kpc_classes),
    KPC_SYM(kpep_config_kpc_map),
    KPC_SYM(kpep_db_create),
    KPC_SYM(kpep_db_free),
    KPC_SYM(kpep_db_event),
};

#undef KPC_SYM

static bool g_lib_inited = false;
static bool g_lib_has_err = false;
static char g_lib_err[256];
static void *g_handle_kperf = nullptr;
static void *g_handle_kperfdata = nullptr;

inline void libDeinit() {
    g_lib_inited = false;
    g_lib_has_err = false;
    if (g_handle_kperf)     dlclose(g_handle_kperf);
    if (g_handle_kperfdata) dlclose(g_handle_kperfdata);
    g_handle_kperf = nullptr;
    g_handle_kperfdata = nullptr;
}

inline bool libInit() {
    if (g_lib_inited) return !g_lib_has_err;

    g_handle_kperf = dlopen(
        "/System/Library/PrivateFrameworks/kperf.framework/kperf", RTLD_LAZY);
    if (!g_handle_kperf) {
        snprintf(g_lib_err, sizeof(g_lib_err),
                 "Failed to load kperf.framework: %s", dlerror());
        g_lib_inited = true; g_lib_has_err = true;
        return false;
    }

    g_handle_kperfdata = dlopen(
        "/System/Library/PrivateFrameworks/kperfdata.framework/kperfdata", RTLD_LAZY);
    if (!g_handle_kperfdata) {
        snprintf(g_lib_err, sizeof(g_lib_err),
                 "Failed to load kperfdata.framework: %s", dlerror());
        dlclose(g_handle_kperf); g_handle_kperf = nullptr;
        g_lib_inited = true; g_lib_has_err = true;
        return false;
    }

    for (auto &sym : kperf_symbols) {
        *sym.impl = dlsym(g_handle_kperf, sym.name);
        if (!*sym.impl) {
            snprintf(g_lib_err, sizeof(g_lib_err),
                     "Missing kperf symbol: %s", sym.name);
            libDeinit(); g_lib_inited = true; g_lib_has_err = true;
            return false;
        }
    }
    for (auto &sym : kperfdata_symbols) {
        *sym.impl = dlsym(g_handle_kperfdata, sym.name);
        if (!*sym.impl) {
            snprintf(g_lib_err, sizeof(g_lib_err),
                     "Missing kperfdata symbol: %s", sym.name);
            libDeinit(); g_lib_inited = true; g_lib_has_err = true;
            return false;
        }
    }

    g_lib_inited = true;
    g_lib_has_err = false;
    return true;
}

} // namespace Detail

// ---- event alias table with cross-chip fallbacks ----------------------------

static constexpr int EVENT_NAME_MAX = 8;

struct EventAlias {
    const char *alias;
    const char *names[EVENT_NAME_MAX];
};

static const EventAlias g_profile_events[] = {
    { "cycles", {
        "FIXED_CYCLES",
        "CPU_CLK_UNHALTED.THREAD",
        "CPU_CLK_UNHALTED.CORE",
        nullptr
    }},
    { "instructions", {
        "FIXED_INSTRUCTIONS",
        "INST_RETIRED.ANY",
        nullptr
    }},
    { "l1d_miss_ld", {
        "L1D_CACHE_MISS_LD",
        "L1D_CACHE_MISS_LD_NONSPEC",
        "L1D_CACHE_MISS_RD",
        nullptr
    }},
    { "l1d_miss_st", {
        "L1D_CACHE_MISS_ST",
        "L1D_CACHE_MISS_ST_NONSPEC",
        nullptr
    }},
    { "l2_miss", {
        "L2_CACHE_MISS_DATA",
        "L2_CACHE_MISS_DATA_RD",
        "L2_CACHE_MISS",
        nullptr
    }},
    { "branch_mispredict", {
        "BRANCH_MISPRED_NONSPEC",
        "BRANCH_MISPREDICT",
        "BR_MISP_RETIRED.ALL_BRANCHES",
        nullptr
    }},
};

static constexpr usize EVENT_COUNT = sizeof(g_profile_events) / sizeof(g_profile_events[0]);

// ---- public result struct ---------------------------------------------------

struct CounterResult {
    u64 cycles           = 0;
    u64 instructions     = 0;
    u64 l1d_miss_ld      = 0;
    u64 l1d_miss_st      = 0;
    u64 l2_miss          = 0;
    u64 branch_mispredict= 0;
};

// ---- Session: RAII handle for a counter configuration -----------------------

class Session {
public:
    Session() {
        if (!Detail::libInit()) {
            fprintf(stderr, "[PerfCounters] %s\n", Detail::g_lib_err);
            return;
        }

        int force_ctrs = 0;
        if (kpc_force_all_ctrs_get(&force_ctrs)) {
            fprintf(stderr, "[PerfCounters] Permission denied — run with sudo.\n");
            return;
        }

        if (kpep_db_create(nullptr, &db_)) {
            fprintf(stderr, "[PerfCounters] Cannot load PMC database.\n");
            return;
        }

        if (kpep_config_create(db_, &cfg_)) {
            fprintf(stderr, "[PerfCounters] Cannot create config.\n");
            return;
        }
        kpep_config_force_counters(cfg_);

        for (usize i = 0; i < EVENT_COUNT; i++) {
            kpep_event *ev = nullptr;
            for (int j = 0; j < EVENT_NAME_MAX; j++) {
                const char *name = g_profile_events[i].names[j];
                if (!name) break;
                if (kpep_db_event(db_, name, &ev) == 0 && ev) break;
                ev = nullptr;
            }
            if (!ev) {
                fprintf(stderr, "[PerfCounters] Cannot find event: %s (skipped)\n",
                        g_profile_events[i].alias);
                ev_arr_[i] = nullptr;
                continue;
            }
            ev_arr_[i] = ev;
            if (kpep_config_add_event(cfg_, &ev, 0, nullptr)) {
                fprintf(stderr, "[PerfCounters] Cannot add event: %s\n",
                        g_profile_events[i].alias);
                ev_arr_[i] = nullptr;
            }
        }

        kpep_config_kpc_classes(cfg_, &classes_);
        kpep_config_kpc_count(cfg_, &reg_count_);
        kpep_config_kpc_map(cfg_, counter_map_, sizeof(counter_map_));
        kpep_config_kpc(cfg_, regs_, sizeof(regs_));

        if (kpc_force_all_ctrs_set(1)) {
            fprintf(stderr, "[PerfCounters] Failed to force counters.\n");
            return;
        }

        if ((classes_ & KPC_CLASS_CONFIGURABLE_MASK) && reg_count_) {
            if (kpc_set_config(classes_, regs_)) {
                fprintf(stderr, "[PerfCounters] Failed to set config.\n");
                return;
            }
        }

        if (kpc_set_counting(classes_) || kpc_set_thread_counting(classes_)) {
            fprintf(stderr, "[PerfCounters] Failed to enable counting.\n");
            return;
        }

        active_ = true;
        fprintf(stderr, "[PerfCounters] Session active — %s (%s), "
                "%zu fixed + %zu configurable counters\n",
                db_->name, db_->marketing_name,
                db_->fixed_counter_count, db_->config_counter_count);
    }

    ~Session() {
        if (active_) {
            kpc_set_counting(0);
            kpc_set_thread_counting(0);
            kpc_force_all_ctrs_set(0);
        }
        if (cfg_) kpep_config_free(cfg_);
        if (db_)  kpep_db_free(db_);
    }

    Session(const Session&) = delete;
    Session& operator=(const Session&) = delete;

    bool isActive() const { return active_; }

    template <typename F>
    CounterResult measure(F&& func) {
        CounterResult result{};
        if (!active_) {
            func();
            return result;
        }

        u64 before[KPC_MAX_COUNTERS] = {};
        u64 after[KPC_MAX_COUNTERS]  = {};

        kpc_get_thread_counters(0, KPC_MAX_COUNTERS, before);
        func();
        kpc_get_thread_counters(0, KPC_MAX_COUNTERS, after);

        u64 deltas[EVENT_COUNT] = {};
        for (usize i = 0; i < EVENT_COUNT; i++) {
            if (ev_arr_[i]) {
                usize idx = counter_map_[i];
                deltas[i] = after[idx] - before[idx];
            }
        }

        result.cycles            = deltas[0];
        result.instructions      = deltas[1];
        result.l1d_miss_ld       = deltas[2];
        result.l1d_miss_st       = deltas[3];
        result.l2_miss           = deltas[4];
        result.branch_mispredict = deltas[5];
        return result;
    }

private:
    bool active_ = false;
    kpep_db     *db_  = nullptr;
    kpep_config *cfg_ = nullptr;
    u32   classes_  = 0;
    usize reg_count_= 0;
    kpc_config_t regs_[KPC_MAX_COUNTERS]        = {};
    usize        counter_map_[KPC_MAX_COUNTERS]  = {};
    kpep_event  *ev_arr_[EVENT_COUNT]            = {};
};

} // namespace PerfCounters
