#!/bin/bash -e

# enter scripts working directory
cd "$(cd "$(dirname "$0")" && pwd)"

CROSS_PREFIX=$PWD/../arm-linux-gnueabi/bin/arm-linux-gnueabi-
KERNEL=$PWD/../kernel-b300
PATH=$PWD/sunxi-pack-tools/bin:${PATH}

CHIP=sun8iw15p1
OUT_UBOOT=u-boot.img

function err {
	echo -e "\033[31;1mError: $@\033[0m"
	exit 1
}

trap 'err command \""$0 $*"\" at line ${LINENO} failed with $?' ERR

if [ ! -e ${CROSS_PREFIX}gcc ] ; then
	err Cross compiler not found. Please check CROSS_PREFIX variable in build script
fi

#uboot build configuration depend on kernel dtb and sys_config from "out" directory
if [ ! -d $KERNEL ] ; then
	echo Kernel source tree not found. Please check KERNEL variable in build script
	exit 1
fi

make distclean
make ${CHIP}_config
make CROSS_COMPILE=${CROSS_PREFIX}

cd sunxi-pack-tools
make
cd ..

#pack uboot image
#copy necessary resources
rm -rf out
mkdir -p out

cp -v u-boot.bin out/u-boot.fex
cp -v sunxi_imgs/* out
cp -v $KERNEL/out/sys_config.fex out/sys_config.fex
cp -v $KERNEL/out/sunxi.dtb out/sunxi.fex

cd out

sunxi_script sys_config.fex >/dev/null 2>&1
cp -f sys_config.bin config.fex

update_dtb sunxi.fex 4096
update_scp scp.fex sunxi.fex
update_boot0 boot0_sdcard.fex sys_config.bin SDMMC_CARD
update_fes1 fes1.fex sys_config.bin
update_uboot -no_merge u-boot.fex sys_config.bin

# create boot package
cat >boot_package.cfg <<EOF
[package]
item=scp,                    scp.fex
item=optee,                  optee.fex
item=u-boot,                 u-boot.fex
item=soc-cfg,                sys_config.bin
item=dtb,                    sunxi.fex
EOF

dragonsecboot -pack boot_package.cfg

cp boot_package.fex ../$OUT_UBOOT

echo
echo "u-boot built successfully!"
echo "copy u-boot.img to device end run commands:"
echo
echo "  dd if=u-boot.img of=/dev/mmcblk0 bs=512 seek=24576"
echo "  dd if=u-boot.img of=/dev/mmcblk0 bs=512 seek=32800"
echo

