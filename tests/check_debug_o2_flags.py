#!/usr/bin/env python3
"""Verify CMakeLists.txt per-file Debug -O2 and Release/MinSizeRel flag behavior."""
import json
import os
import shlex
import subprocess
import tempfile
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

STRING_GENERIC = [
    "src/simple/getenv.c",
    "src/string/arm64/static.c",
    "src/string/generic/bzero.c",
    "src/string/generic/ffsll.c",
    "src/string/generic/flsll.c",
    "src/string/generic/memccpy.c",
    "src/string/generic/memchr.c",
    "src/string/generic/memcmp.c",
    "src/string/generic/memcmp_zero.c",
    "src/string/generic/memmove.c",
    "src/string/generic/memset_pattern.c",
    "src/string/generic/strchr.c",
    "src/string/generic/strcmp.c",
    "src/string/generic/strcpy.c",
    "src/string/generic/strlcat.c",
    "src/string/generic/strlcpy.c",
    "src/string/generic/strlen.c",
    "src/string/generic/strncmp.c",
    "src/string/generic/strncpy.c",
    "src/string/generic/strnlen.c",
    "src/string/generic/strstr.c",
]

HOT_OS = [
    "src/atomics/init.c",
    "src/atomics/common/MKGetTimeBaseInfo.c",
    "src/cachecontrol/generic/cache.c",
    "src/os/alloc_once.c",
    "src/os/atomic.c",
    "src/os/lock.c",
    "src/os/semaphore.c",
    "src/os/wait_on_address.c",
    "src/simple/asl.c",
    "src/simple/string_io.c",
]

EXCLUDED = [
    "src/init.c",
    "src/force_libplatform_to_build.c",
    "src/setjmp/generic/setjmperr.c",
    "src/setjmp/generic/sigaction.c",
    "src/setjmp/generic/sigtramp.c",
    "src/ucontext/generic/getmcontext.c",
    "src/ucontext/generic/makecontext.c",
    "src/ucontext/generic/setcontext.c",
    "src/ucontext/generic/swapcontext.c",
]

HARNESS_CMAKE = """
cmake_minimum_required(VERSION 3.13)
set(CMAKE_C_COMPILER_WORKS 1)
set(CMAKE_C_COMPILER "/usr/bin/cc")
project(libplatform_flag_test C)
set(CMAKE_C_FLAGS_RELEASE "-O3 -DNDEBUG" CACHE STRING "" FORCE)
set(CMAKE_C_FLAGS_RELWITHDEBINFO "-O2 -g -DNDEBUG" CACHE STRING "" FORCE)
set(CMAKE_C_FLAGS_MINSIZEREL "-Os -DNDEBUG" CACHE STRING "" FORCE)
set(CMAKE_C_FLAGS_DEBUG "-O0 -ggdb" CACHE STRING "" FORCE)
set(DARLING_ARCHS "arm64;x86_64;i386")
set(DARLING_PPC FALSE)
set(ENABLE_TESTS FALSE)
set(APPLE_TARGET_TRIPLET_PRIMARY "aarch64-apple-darwin20")
add_custom_target(ranlib)
add_custom_target(lipo)
add_custom_target(aarch64-apple-darwin20-ar)
function(_filter_c_sources outvar)
    set(res "")
    foreach(s IN LISTS ARGN)
        if(s MATCHES "\\\\.c$")
            list(APPEND res "${s}")
        endif()
    endforeach()
    set(${outvar} "${res}" PARENT_SCOPE)
endfunction()
function(add_darling_object_library name)
    cmake_parse_arguments(ARG "" "" "ARCHS;SOURCES" ${ARGN})
    _filter_c_sources(csrcs ${ARG_SOURCES})
    if(csrcs)
        add_library(${name} OBJECT ${csrcs})
    else()
        add_custom_target(${name})
    endif()
endfunction()
function(add_circular name)
    cmake_parse_arguments(ARG "" "" "SOURCES;OBJECTS;SIBLINGS;PPC_SIBLINGS;PPC_SOURCES;PPC_LINK_OPTIONS;LINK_FLAGS" ${ARGN})
    _filter_c_sources(csrcs ${ARG_SOURCES})
    add_library(${name} STATIC ${csrcs})
endfunction()
function(add_darling_static_library name)
    cmake_parse_arguments(ARG "" "" "ARCHS;SOURCES" ${ARGN})
    _filter_c_sources(csrcs ${ARG_SOURCES})
    add_library(${name} STATIC ${csrcs})
endfunction()
function(darling_lipo_static_library_slices name)
endfunction()
function(install)
endfunction()
macro(include_directories)
endmacro()
add_subdirectory("${LIBPLATFORM_DIR}" libplatform_sub)
"""


class LibplatformDebugO2FlagTest(unittest.TestCase):
    def configure_commands(self, build_type):
        with tempfile.TemporaryDirectory() as tmp:
            src_dir = os.path.join(tmp, "src")
            bld_dir = os.path.join(tmp, "bld")
            os.makedirs(src_dir)
            with open(os.path.join(src_dir, "CMakeLists.txt"), "w") as fh:
                fh.write(f'set(LIBPLATFORM_DIR "{ROOT}")\n' + HARNESS_CMAKE)
            try:
                subprocess.run(
                    [
                        "cmake",
                        "-G", "Unix Makefiles",
                        "-S", src_dir,
                        "-B", bld_dir,
                        f"-DCMAKE_BUILD_TYPE={build_type}",
                        "-DCMAKE_EXPORT_COMPILE_COMMANDS=ON",
                    ],
                    check=True,
                    stdout=subprocess.PIPE,
                    stderr=subprocess.PIPE,
                    text=True,
                )
            except subprocess.CalledProcessError as exc:
                self.fail(f"cmake failed ({build_type}):\n{exc.stderr}")
            with open(os.path.join(bld_dir, "compile_commands.json")) as fh:
                entries = json.load(fh)

        by_target = {}
        for e in entries:
            rel = os.path.relpath(e["file"], ROOT)
            tokens = shlex.split(e["command"])
            dir_segs = [seg[:-4] for tok in tokens if ".dir/" in tok for seg in tok.split("/") if seg.endswith(".dir")]
            self.assertTrue(dir_segs, f"missing .dir/ target segment in {tokens}")
            by_target.setdefault(dir_segs[0], {})[rel] = tokens
        return by_target

    def test_empty_and_debug_configs(self):
        for cfg in ("", "Debug"):
            cmds = self.configure_commands(cfg)
            plat = cmds["platform"]
            self.assertIn("src/string/generic/memcmp_zero.c", plat)
            for f in STRING_GENERIC:
                for opt in ("-O2", "-fno-builtin", "-ffreestanding", "-fno-strict-aliasing"):
                    self.assertIn(opt, plat[f], (cfg, f, opt))
                self.assertNotIn("-O0", plat[f][plat[f].index("-O2"):], (cfg, f))
            for f in HOT_OS:
                self.assertIn("-O2", plat[f], (cfg, f))
                self.assertIn("-fno-strict-aliasing", plat[f], (cfg, f))
                self.assertNotIn("-O0", plat[f][plat[f].index("-O2"):], (cfg, f))
            for f in EXCLUDED:
                self.assertNotIn("-O2", plat[f], (cfg, f))
            arm = cmds["platform_arm64"]
            for opt in ("-O2", "-fno-builtin", "-ffreestanding"):
                self.assertIn(opt, arm["src/string/arm64/string.c"], (cfg, opt))
            for arch in ("arm64", "x86_64", "i386"):
                st = cmds[f"platform_static_{arch}"]
                self.assertIn("-DVARIANT_STATIC", st["src/string/generic/strlen.c"], (cfg, arch))
                self.assertIn("-O2", st["src/string/generic/strlen.c"], (cfg, arch))
                self.assertNotIn("-O0", st["src/string/generic/strlen.c"][st["src/string/generic/strlen.c"].index("-O2"):], (cfg, arch))
                self.assertNotIn("-O2", st["src/setjmp/generic/sigaction.c"], (cfg, arch))

    def test_release_relwithdebinfo_and_minsizerel_preserve_optimization(self):
        expected_opt = {"Release": "-O3", "RelWithDebInfo": "-O2", "MinSizeRel": "-Os"}
        opt_tokens = ("-O0", "-O2", "-O3", "-Os")
        for cfg, exp in expected_opt.items():
            cmds = self.configure_commands(cfg)
            plat = cmds["platform"]
            for f in STRING_GENERIC:
                for opt in ("-fno-builtin", "-ffreestanding", "-fno-strict-aliasing"):
                    self.assertIn(opt, plat[f], (cfg, f, opt))
                self.assertEqual([t for t in plat[f] if t in opt_tokens], [exp], (cfg, f))
            for f in HOT_OS:
                self.assertIn("-fno-strict-aliasing", plat[f], (cfg, f))
                self.assertEqual([t for t in plat[f] if t in opt_tokens], [exp], (cfg, f))
            for f in EXCLUDED:
                self.assertEqual([t for t in plat[f] if t in opt_tokens], [exp], (cfg, f))
            for arch in ("arm64", "x86_64", "i386"):
                st = cmds[f"platform_static_{arch}"]
                for f in STRING_GENERIC + HOT_OS + EXCLUDED:
                    if f == "src/string/generic/memcmp_zero.c":
                        continue
                    self.assertEqual([t for t in st[f] if t in opt_tokens], [exp], (cfg, arch, f))
            arm = cmds["platform_arm64"]
            self.assertIn("-O2", arm["src/string/arm64/string.c"], cfg)


if __name__ == "__main__":
    unittest.main(verbosity=2)
