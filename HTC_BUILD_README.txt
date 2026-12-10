defconfig file: msm_defconfig

Download:
=========
Download the corresponding official android toolchain:

linux-x86:
git clone https://android.googlesource.com/platform/prebuilts/gcc/linux-x86/aarch64/aarch64-linux-android-4.9

darwin-x86:
git clone https://android.googlesource.com/platform/prebuilts/gcc/darwin-x86/aarch64/aarch64-linux-android-4.9

Build the kernel:
=================
set the following environment variables:

export ARCH=arm64
export CROSS_COMPILE=<path-to-toolchain>/bin/aarch64-linux-android-

mkdir -p ../out ; make O=../out msm_defconfig ; make O=../out

Output Binary Files:
====================
After the build process is finished, the kernel image is located at: ../out/arch/$ARCH/boot/Image

For additional information:
===========================
http://htcdev.com
