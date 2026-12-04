# Builds the ULP-RISC-V program in ulp_riscv/ for ESP32-S3 environments.
#
# pioarduino only compiles a ULP program for "framework = espidf" (or "arduino, espidf"). This
# script does the same for a plain Arduino build: it runs the ULP CMake project of ESP-IDF and
# provides the result to the firmware:
#   - ulp_main.h      exported ULP variables (ulp_<name>)
#   - ulp_main_bin.h  the ULP binary as byte array (ulp_main_bin)
#   - ulp_main.ld     addresses of the exported variables, passed to the linker
#
# Requires CONFIG_ULP_COPROC_TYPE_RISCV=y in custom_sdkconfig, otherwise nothing is done.
# The folder is not named "ulp": pioarduino would then also build it during the IDF lib compile,
# including the ESP32 environments that use the ULP-FSM.

import os
import subprocess
import sys
from pathlib import Path

Import("env", "projenv")  # noqa: F821

PROJECT_DIR = Path(env.subst("$PROJECT_DIR"))
ULP_SRC_DIR = PROJECT_DIR / "ulp_riscv"
ULP_BUILD_DIR = Path(env.subst("$BUILD_DIR")) / "ulp_main"


def read_sdkconfig_header(path):
    """Reads the CONFIG_* values of sdkconfig.h in the format of sdkconfig (bool -> "y")."""
    config = {}
    for line in path.read_text(encoding="utf-8").splitlines():
        parts = line.split(None, 2)
        if len(parts) == 3 and parts[0] == "#define" and parts[1].startswith("CONFIG_"):
            config[parts[1]] = "y" if parts[2] == "1" else parts[2]
    return config


def write_if_changed(path, content):
    if path.is_file() and path.read_text(encoding="utf-8") == content:
        return False
    path.write_text(content, encoding="utf-8")
    return True


def cmake_value(value):
    return value.replace("\\", "/").replace('"', '\\"')


def run(cmd, tool_env):
    result = subprocess.run(cmd, env=tool_env, capture_output=True, text=True)
    if result.returncode != 0:
        sys.stderr.write(result.stdout + result.stderr + "\n")
        sys.stderr.write("*** ULP build failed ***\n")
        env.Exit(1)


def build_ulp():
    platform = env.PioPlatform()
    mcu = env.BoardConfig().get("build.mcu", "")

    # sdkconfig.h of the Arduino libs the firmware is built with (depends on flash/PSRAM mode)
    framework_includes = [env.subst(p) for p in env.get("CPPPATH", [])]
    sdkconfig_header = next((Path(p) / "sdkconfig.h" for p in framework_includes
                             if (Path(p) / "sdkconfig.h").is_file()), None)
    if sdkconfig_header is None:
        return
    sdkconfig = read_sdkconfig_header(sdkconfig_header)
    if sdkconfig.get("CONFIG_ULP_COPROC_TYPE_RISCV") != "y":
        return

    idf_dir = Path(platform.get_package_dir("framework-espidf"))
    cmake = Path(platform.get_package_dir("tool-cmake")) / "bin" / "cmake"
    ninja_dir = platform.get_package_dir("tool-ninja")
    # only installed by the platform for a folder named "ulp"
    riscv_pkg = platform.get_package_dir("toolchain-riscv32-esp")
    if not riscv_pkg:
        platform.install_tool("toolchain-riscv32-esp")
        # get_package_dir() still answers from its cache
        riscv_pkg = str(Path(env.subst("$PROJECT_PACKAGES_DIR")) / "toolchain-riscv32-esp")
    riscv_dir = Path(riscv_pkg) / "bin"

    # the Arduino libs only ship the ULP-FSM headers, take the ULP-RISC-V ones from ESP-IDF
    ulp_includes = [str(idf_dir / "components" / "ulp" / d / "include")
                    for d in ("ulp_common", "ulp_riscv", "ulp_riscv/shared")]
    includes = ulp_includes + framework_includes

    ULP_BUILD_DIR.mkdir(parents=True, exist_ok=True)

    sdkconfig_cmake = ULP_BUILD_DIR / "sdkconfig.cmake"
    write_if_changed(sdkconfig_cmake, "".join(
        'set(%s "%s")\n' % (k, cmake_value(v.strip('"'))) for k, v in sorted(sdkconfig.items())))

    sources = sorted(str(p) for p in ULP_SRC_DIR.iterdir() if p.suffix in (".c", ".S", ".s"))
    preload = {
        "ULP_S_SOURCES": ";".join(cmake_value(s) for s in sources),
        "ULP_APP_NAME": "ulp_main",
        "COMPONENT_DIR": cmake_value(str(ULP_SRC_DIR)),
        "COMPONENT_INCLUDES": ";".join(cmake_value(p) for p in includes),
        "IDF_TARGET": mcu,
        "IDF_PATH": cmake_value(str(idf_dir)),
        "SDKCONFIG_HEADER": cmake_value(str(sdkconfig_header)),
        "SDKCONFIG_CMAKE": cmake_value(str(sdkconfig_cmake)),
        "PYTHON": cmake_value(env.subst("$PYTHONEXE")),
        "ADD_PICOLIBC_SPECS": "ON" if sdkconfig.get("CONFIG_LIBC_PICOLIBC") == "y" else "OFF",
        "CMAKE_MODULE_PATH": cmake_value(str(idf_dir / "components" / "ulp" / "cmake")),
    }
    preload_file = ULP_BUILD_DIR / "ulp_preload.cmake"
    preload_changed = write_if_changed(preload_file, "".join(
        'set(%s "%s" CACHE STRING "" FORCE)\n' % (k, v) for k, v in preload.items()))

    tool_env = os.environ.copy()
    tool_env["IDF_PATH"] = str(idf_dir)
    tool_env["PATH"] = os.pathsep.join([str(riscv_dir), ninja_dir, str(cmake.parent), tool_env["PATH"]])

    if preload_changed or not (ULP_BUILD_DIR / "build.ninja").is_file():
        run([str(cmake), "-GNinja",
             "-DCMAKE_TOOLCHAIN_FILE=" + str(idf_dir / "components" / "ulp" / "cmake" / "toolchain-ulp-riscv.cmake"),
             "-C", str(preload_file), "-B", str(ULP_BUILD_DIR),
             str(idf_dir / "components" / "ulp" / "cmake")], tool_env)
    run([str(cmake), "--build", str(ULP_BUILD_DIR), "--target", "build"], tool_env)

    binary = (ULP_BUILD_DIR / "ulp_main.bin").read_bytes()
    rows = [", ".join("0x%02x" % b for b in binary[i:i + 16]) for i in range(0, len(binary), 16)]
    write_if_changed(ULP_BUILD_DIR / "ulp_main_bin.h",
                     "// Generated by build_ulp.py, do not edit.\n#pragma once\n#include <stdint.h>\n\n"
                     "static const uint8_t ulp_main_bin[] = {\n    " + ",\n    ".join(rows) + "\n};\n")

    ulp_ld = ULP_BUILD_DIR / "ulp_main.ld"
    projenv.Append(CPPPATH=[str(ULP_BUILD_DIR)] + ulp_includes)
    projenv.Append(CPPDEFINES=[("HAS_ULP_RISCV", 1)])
    env.Append(LINKFLAGS=["-T", str(ulp_ld)])
    env.Depends("$BUILD_DIR/${PROGNAME}.elf", str(ulp_ld))
    print("ULP-RISC-V program: %d bytes" % len(binary))


if ULP_SRC_DIR.is_dir() and not env.IsIntegrationDump():
    build_ulp()
