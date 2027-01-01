#
# circle-config.mk
#
# Circle configuration for Dexed816.
#
# This file is copied to third_party/Circle/Config.mk before building.
# "Config.mk" is ignored by Circle's git repository (see
# third_party/Circle/.gitignore), so the submodule stays clean.
#
# Official Circle way (see third_party/Circle/README.md, section "AArch64"):
#   AARCH    - 32 or 64
#   RASPPI   - 3 for Raspberry Pi 3 / Zero 2 / CM3
#   PREFIX64 - toolchain prefix for AArch64 builds
#
# Target: Raspberry Pi 3 Model A+ (BCM2837, Cortex-A53), 64-bit,
#         results in target "kernel8" -> kernel8.img
#
AARCH	 = 64
RASPPI	 = 3
PREFIX64 = aarch64-none-elf-
