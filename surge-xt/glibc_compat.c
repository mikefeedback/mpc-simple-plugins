/*
 * MPC Simple - glibc symbol-version compat shim (aarch64 device build only).
 *
 * The problem: we cross-compile on a WSL that has glibc 2.43. Some libm
 * functions (sqrtf, atan2f, log10f) picked up fresh symbol versions in 2.43, so the
 * default link tags them as GLIBC_2.43. The MPC Sample runs an older glibc
 * (its stock /usr/bin/MPC Sample needs no newer than GLIBC_2.39), so our
 * binary fails to load:
 *   "/lib/libm.so.6: version `GLIBC_2.43' not found (required by /tmp/mpcsimple)"
 *
 * Why pinning is OK: both sqrtf and atan2f have been in aarch64 glibc since
 * GLIBC_2.17 (the aarch64 baseline). The 2.43 revisions are internal perf
 * tweaks with identical semantics. Pinning just makes the Verneed entry point
 * at a long-standing version the device actually has.
 *
 * How the pin works: `.symver` only renames symbols WITHIN the TU that
 * assembles the directive. Since the symbol references we want to rebind live
 * in JUCE's precompiled object files, we can't retroactively tag them. So we
 * define our OWN sqrtf/atan2f here that call the pinned 2.17 versions, and
 * rely on the linker to prefer our definitions over libm's for the undefined
 * references from JUCE. This file is small, hot-path overhead is one indirect
 * call, and the result is a binary with no GLIBC_2.43 requirement at all.
 *
 * This file is linked into the aarch64 cross build only (see CMakeLists.txt).
 */

#if !defined(__aarch64__)
# error "glibc_compat.c is only for the aarch64 cross build"
#endif

/* The real, baseline-version implementations live in libm as sqrtf@GLIBC_2.17
 * and atan2f@GLIBC_2.17. We rename pinned-version references here as
 * _mpcs_old_sqrtf / _mpcs_old_atan2f so our thin wrappers below can call them
 * without recursing into themselves. */
__asm__(".symver _mpcs_old_sqrtf,  sqrtf@GLIBC_2.17");
__asm__(".symver _mpcs_old_atan2f, atan2f@GLIBC_2.17");
__asm__(".symver _mpcs_old_log10f, log10f@GLIBC_2.17");
extern float _mpcs_old_sqrtf (float x);
extern float _mpcs_old_atan2f(float y, float x);
extern float _mpcs_old_log10f(float x);

/* Our own sqrtf/atan2f definitions. The linker picks these over libm's
 * because they are already defined in a regular object file; libm's are only
 * considered for still-undefined references.
 *
 * CRUCIAL: these wrappers MUST have HIDDEN visibility. Our binary links with
 * -rdynamic (so backtrace_symbols can resolve names in crash logs), which
 * exports every non-static symbol to the dynamic symbol table. If our
 * unversioned sqrtf is in dynsym, the dynamic linker's search for
 * sqrtf@GLIBC_2.17 FINDS OUR WRAPPER FIRST (unversioned symbols satisfy any
 * version query), fills the PLT/GOT entry with our wrapper's own address, and
 * our wrapper's `return _mpcs_old_sqrtf(x)` call recurses infinitely into
 * itself. First device test caught this: a 50+ frame "sqrtf -> sqrtf -> sqrtf"
 * backtrace. Hidden visibility keeps the wrapper out of dynsym; the dynamic
 * linker then resolves sqrtf@GLIBC_2.17 straight through to libm as intended. */
__attribute__((visibility("hidden"))) float sqrtf (float x)         { return _mpcs_old_sqrtf (x);    }
__attribute__((visibility("hidden"))) float atan2f(float y, float x){ return _mpcs_old_atan2f(y, x); }
__attribute__((visibility("hidden"))) float log10f(float x)          { return _mpcs_old_log10f(x);    }
