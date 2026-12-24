# M5 Td S211 公共组件证据册

[返回方案](m5-public-component-boundaries.md)。以下是冻结的审计输入，不是构建或依赖声明。路径均相对各自仓库。

## 链接输入

取各 Windows Release 目录 build.ninja 中最终 EXE 的显式对象和 LINK_LIBRARIES，排除 order-only 边，再展开静态归档的对象及对应编译源。名称去掉路径，保留重复库和顺序。obj 用编译源标识，含生成文件。为便于评审仅列直接对象和链接项。日志列为 .ninja_log 有该输出记录，摘要列为候选与正式文件 SHA-256 比较。表中源数是链接输入涵盖的唯一源，不等于该次增量重编文件数。没有从 LTO 反推最终保留函数。缓存可能跨轮复用。

|EXE|库数去重|直接对象|唯一源|日志|摘要|候选 SHA-256|
|---|---:|---:|---:|---|---|---|
|my5160_0_5_0600_x64.exe|49|1|157|有|同|b040f4203d5d8ada79bc109cdaf46bb97a29c4286cebfc281c8e61ed1cc5f6c5|
|my5170_0_5_0600_x64.exe|45|1|152|有|同|a80342207ea86a3c5742aafba8c1d214eb666ce42c515e2913403cd88132e314|
|mynes_0_0_0044_x64.exe|19|1|69|有|同|557f6f3a956233c8f85bb7239c8b608ca7a919cf9a0fc8cb86aa89580e05551d|
|myob300_0_5_0600_x64.exe|43|2|153|有|同|d5b4e2ad2c575a12a3ac7595e96de56a3905671e9f0f8432bcbb91197a114ea3|
|myob300_0_5_0600_whp.exe|41|2|148|有|同|a22c8ac695356c27cedf48c8c5e16a35ec2fc688c000b969f31ec8dc717bb9d6|
|mypc110_x64.exe|49|1|171|有|同|2b4b89a620d711f686242c9c1f8d1d1214ad8da3a2ea0b749a2933855c26d55f|
|mypc110_whp.exe|46|1|165|有|同|9620cf7d2ad0e1db054274ee8afae2d20a53d47eab1a01a57d6a3758f73c21ea|
|myraidenii_0_0_0007_x64.exe|21|1|94|有|同|a632f81da25a9ce71a6e062d395a039de75d8ecda65d10bdff1fb2599ea933ad|
|nxvm_0_5_0600_x64.exe|43|1|149|有|同|74a3bdda297f4ebeb8900cc7ce9fad1468e7856afba6576b2329cfdb9d8cf044|
|nxvm_0_5_0600_whp.exe|41|1|144|有|同|a879229599a3ce8b9ec8964841a573a2916add1b01053197bae893e1bdbde4be|
|runos.exe|34|29|150|有|异|22be01958dcf7549ab22b024d95c66d063c414c38da93070ef06c0fc04452bd9|
|my5160_0_5_0600_x86.exe|49|1|157|有|同|218f93809749b50ba5e9e15ae604180ba0091d9e34f91678b6f910d3e530a9b6|
|my5170_0_5_0600_x86.exe|45|1|152|有|同|7d2a0dd7d51ce6a71b3ca79553b2838e12ab82cf99fc88e4b8dae1727d2d15f5|
|mynes_0_0_0044_x86.exe|19|1|69|有|同|414f316d2594e74e4b36ed725a00be64f311e796a4a6a99b53c6f536f5d4026c|
|myob300_0_5_0600_x86.exe|43|2|153|有|同|cb9aa44318e19a66e5e88ba3a95cae85c2199ba7837a503151ecd0e17c8521c2|
|mypc110_x86.exe|49|1|171|有|同|5794b0e6aff147005f3a3bfb31080881f93172d45af873e8ee78445de9c2df8c|
|myraidenii_0_0_0007_x86.exe|21|1|94|有|同|c1fd2611b2aecbc625ce56fc5ad3e7ea4a89154c15a227aa6f53af5df9145427|
|nxvm_0_5_0600_x86.exe|43|1|149|有|同|97e3b49754d4f78121492df4289a2dcfef67b163c3300e64be30dcb53a6f501f|
|softpc32.exe|21|12|327|有|同|9ca12cac6ea5037f375dbaa4aa5d731cd5601b5f2ea11dc8090f166c1694ef24|

### 各产品传入项


#### my5160_0_5_0600_x64.exe

```
src/app-my5160/main.c
libmy5160-vm-app.a libmy5160-nxvm-product-firmware.a libx86-nxvm-product.a libx86-ibmpc-product-entry.a libx86-ibmpc-product-command.a libx86-ibmpc-product-keyboard.a libemulator-product.a libemulator-session.a libkvm-session.a libkvm-window.a libwindow.a -lgdi32 libkvm-console.a libemulator-control.a libconsole-broker.a libconsole.a libx86-debug-product.a libx86-debug-xasm32.a libmy5160-machine.a libx86-nxvm-machine.a libemulator-machine.a libx86-nxvm-machine-media.a libx86-nxvm-machine-conversion.a libkvm-base.a libx86-nxvm-xt-binding.a libx86-nxvm-board-xt.a libx86-nxvm-chip-ppi8255.a libx86-nxvm-chip-xtkeyboard.a libx86-nxvm-xebec.a libx86-nxvm-cga.a libx86-nxvm-board-base.a libx86-nxvm-chip-hdc.a libx86-nxvm-chip-video.a libx86-nxvm-board-support.a libx86-nxvm-chip-dma8237.a libx86-nxvm-chip-pic8259.a libx86-nxvm-chip-fdc8272.a libx86-nxvm-chip-rtc146818.a libx86-nxvm-board-at.a libx86-nxvm-chip-pit825x.a libx86-nxvm-chip-kbc8042.a libx86-nxvm-chip-keyboard.a libx86-nxvm-chip-ps2mouse.a libx86-core-machine.a libx86-core-base.a libx86-core-soft-cpu.a libx86-core-soft-fpu.a libstorage.a libbase.a -luser32 -lbcrypt libx86-nxvm-product-exact.a -lkernel32 -luser32 -lgdi32 -lwinspool -lshell32 -lole32 -loleaut32 -luuid -lcomdlg32 -ladvapi32
```


#### my5170_0_5_0600_x64.exe

```
src/app-my5170/main.c
libmy5170-vm-app.a libmy5170-nxvm-product-firmware.a libx86-nxvm-product.a libx86-ibmpc-product-entry.a libx86-ibmpc-product-command.a libx86-ibmpc-product-keyboard.a libemulator-product.a libemulator-session.a libkvm-session.a libkvm-window.a libwindow.a -lgdi32 libkvm-console.a libemulator-control.a libconsole-broker.a libconsole.a libx86-debug-product.a libx86-debug-xasm32.a libmy5170-machine.a libx86-nxvm-machine.a libemulator-machine.a libx86-nxvm-machine-media.a libx86-nxvm-machine-conversion.a libkvm-base.a libx86-nxvm-wd1003.a libx86-nxvm-cga.a libx86-nxvm-board-base.a libx86-nxvm-chip-hdc.a libx86-nxvm-chip-video.a libx86-nxvm-board-support.a libx86-nxvm-chip-dma8237.a libx86-nxvm-chip-pic8259.a libx86-nxvm-chip-fdc8272.a libx86-nxvm-chip-rtc146818.a libx86-nxvm-board-at.a libx86-nxvm-chip-pit825x.a libx86-nxvm-chip-kbc8042.a libx86-nxvm-chip-keyboard.a libx86-nxvm-chip-ps2mouse.a libx86-core-machine.a libx86-core-base.a libx86-core-soft-cpu.a libx86-core-soft-fpu.a libstorage.a libbase.a -luser32 -lbcrypt libx86-nxvm-product-exact.a -lkernel32 -luser32 -lgdi32 -lwinspool -lshell32 -lole32 -loleaut32 -luuid -lcomdlg32 -ladvapi32
```


#### mynes_0_0_0044_x64.exe

```
src/app-mynes/product/main.c
libmynes-app-composition.a libmynes-app.a libmynes-machine-driver.a libmynes-core-hardware.a libmynes-core-protocol.a libaudio-pcm.a -lole32 libemulator-product.a libemulator-session.a libemulator-machine.a libstorage.a libkvm-session.a libkvm-window.a libwindow.a -lgdi32 libkvm-console.a libemulator-control.a libconsole-broker.a libconsole.a libkvm-base.a libbase.a -luser32 -lbcrypt -lkernel32 -luser32 -lgdi32 -lwinspool -lshell32 -lole32 -loleaut32 -luuid -lcomdlg32 -ladvapi32
```


#### myob300_0_5_0600_x64.exe

```
src/app-myob300/main.c
src/app-myob300/ob300_card_identity.c
libmyob300-machine.a libmyob300-board.a libx86-nxvm-chip-ct-vga.a libx86-nxvm-product.a libx86-nxvm-machine.a libx86-nxvm-machine-media.a libx86-nxvm-machine-conversion.a libx86-nxvm-board-base.a libx86-nxvm-board-support.a libx86-nxvm-chip-dma8237.a libx86-nxvm-chip-pic8259.a libx86-nxvm-chip-fdc8272.a libx86-nxvm-chip-hdc.a libx86-nxvm-chip-video.a libx86-nxvm-chip-rtc146818.a libx86-nxvm-board-at.a libx86-nxvm-chip-pit825x.a libx86-nxvm-chip-kbc8042.a libx86-nxvm-chip-keyboard.a libx86-nxvm-chip-ps2mouse.a libx86-core-machine.a libx86-core-base.a libx86-core-soft-cpu.a libx86-core-soft-fpu.a libx86-ibmpc-product-entry.a libx86-ibmpc-product-command.a libx86-ibmpc-product-keyboard.a libx86-debug-product.a libx86-debug-xasm32.a libemulator-product.a libemulator-session.a libemulator-machine.a libkvm-session.a libkvm-window.a libwindow.a -lgdi32 libkvm-console.a libkvm-base.a libemulator-control.a libconsole-broker.a libconsole.a libstorage.a libbase.a -luser32 -lbcrypt libx86-nxvm-product-exact.a -lkernel32 -luser32 -lgdi32 -lwinspool -lshell32 -lole32 -loleaut32 -luuid -lcomdlg32 -ladvapi32
```


#### myob300_0_5_0600_whp.exe

```
src/app-myob300/main.c
src/app-myob300/ob300_card_identity.c
libmyob300-machine.a libmyob300-board.a libx86-nxvm-chip-ct-vga.a libx86-nxvm-product.a libx86-nxvm-machine.a libx86-nxvm-machine-media.a libx86-nxvm-machine-conversion.a libx86-nxvm-board-base.a libx86-nxvm-board-support.a libx86-nxvm-chip-dma8237.a libx86-nxvm-chip-pic8259.a libx86-nxvm-chip-fdc8272.a libx86-nxvm-chip-hdc.a libx86-nxvm-chip-video.a libx86-nxvm-chip-rtc146818.a libx86-nxvm-board-at.a libx86-nxvm-chip-pit825x.a libx86-nxvm-chip-kbc8042.a libx86-nxvm-chip-keyboard.a libx86-nxvm-chip-ps2mouse.a libx86-core-whp.a libx86-core-base-untrained.a -lwinhvplatform -lwinhvemulation libx86-ibmpc-product-entry.a libx86-ibmpc-product-command.a libx86-ibmpc-product-keyboard.a libx86-debug-product.a libx86-debug-xasm32.a libemulator-product.a libemulator-session.a libemulator-machine.a libkvm-session.a libkvm-window.a libwindow.a -lgdi32 libkvm-console.a libkvm-base.a libemulator-control.a libconsole-broker.a libconsole.a libstorage.a libbase.a -luser32 -lbcrypt libmyob300-product-service.a -lkernel32 -luser32 -lgdi32 -lwinspool -lshell32 -lole32 -loleaut32 -luuid -lcomdlg32 -ladvapi32
```


#### mypc110_x64.exe

```
src/app-mypc110/main.c
libmypc110-product.a libmypc110-model-cmos.a libmypc110-board.a libx86-nxvm-chip-vl82c420.a libx86-nxvm-chip-ct-vga.a libx86-nxvm-chip-rb5c396.a libx86-nxvm-chip-uart16550.a libaudio-pcm.a -lole32 -lm libx86-nxvm-product.a libx86-nxvm-machine.a libx86-nxvm-board-base.a libx86-nxvm-board-support.a libx86-core-machine.a libx86-core-base.a libx86-core-soft-cpu.a libx86-core-soft-fpu.a libx86-nxvm-chip-dma8237.a libx86-nxvm-chip-pic8259.a libx86-nxvm-chip-fdc8272.a libx86-nxvm-chip-hdc.a libx86-nxvm-chip-video.a libx86-nxvm-chip-rtc146818.a libx86-nxvm-board-at.a libx86-nxvm-chip-pit825x.a libx86-nxvm-chip-kbc8042.a libx86-nxvm-chip-keyboard.a libx86-nxvm-chip-ps2mouse.a libx86-nxvm-machine-media.a libx86-nxvm-machine-conversion.a libx86-ibmpc-product-entry.a libx86-ibmpc-product-command.a libx86-ibmpc-product-keyboard.a libx86-debug-product.a libx86-debug-xasm32.a libemulator-product.a libemulator-session.a libemulator-machine.a libstorage.a libkvm-session.a libkvm-window.a libwindow.a -lgdi32 libkvm-console.a libkvm-base.a libemulator-control.a libconsole-broker.a libconsole.a libbase.a -luser32 -lbcrypt libmypc110-real-firmware-dstn.a libx86-nxvm-product-exact.a -lkernel32 -luser32 -lgdi32 -lwinspool -lshell32 -lole32 -loleaut32 -luuid -lcomdlg32 -ladvapi32
```


#### mypc110_whp.exe

```
src/app-mypc110/main.c
libmypc110-product.a libmypc110-board.a libx86-nxvm-chip-vl82c420.a libx86-nxvm-chip-ct-vga.a libx86-nxvm-chip-rb5c396.a libx86-nxvm-chip-uart16550.a libaudio-pcm.a -lole32 -lm libx86-nxvm-product.a libx86-nxvm-machine.a libx86-nxvm-board-base.a libx86-nxvm-board-support.a libx86-core-whp.a libx86-core-base-untrained.a -lwinhvplatform -lwinhvemulation libx86-nxvm-chip-dma8237.a libx86-nxvm-chip-pic8259.a libx86-nxvm-chip-fdc8272.a libx86-nxvm-chip-hdc.a libx86-nxvm-chip-video.a libx86-nxvm-chip-rtc146818.a libx86-nxvm-board-at.a libx86-nxvm-chip-pit825x.a libx86-nxvm-chip-kbc8042.a libx86-nxvm-chip-keyboard.a libx86-nxvm-chip-ps2mouse.a libx86-nxvm-machine-media.a libx86-nxvm-machine-conversion.a libx86-ibmpc-product-entry.a libx86-ibmpc-product-command.a libx86-ibmpc-product-keyboard.a libx86-debug-product.a libx86-debug-xasm32.a libemulator-product.a libemulator-session.a libemulator-machine.a libstorage.a libkvm-session.a libkvm-window.a libwindow.a -lgdi32 libkvm-console.a libkvm-base.a libemulator-control.a libconsole-broker.a libconsole.a libbase.a -luser32 -lbcrypt libmypc110-real-firmware-dstn.a libmypc110-product-service.a -lkernel32 -luser32 -lgdi32 -lwinspool -lshell32 -lole32 -loleaut32 -luuid -lcomdlg32 -ladvapi32
```


#### myraidenii_0_0_0007_x64.exe

```
src/app-myraidenii/product/main.c
libmyraidenii-product.a libemulator-product.a libemulator-session.a libkvm-session.a libkvm-window.a libwindow.a -lgdi32 libkvm-console.a libemulator-control.a libconsole-broker.a libconsole.a libkvm-base.a libmyraidenii-machine.a libaudio-pcm.a -lole32 libmyraidenii-core.a libx86-core-machine.a libx86-core-base.a libx86-core-soft-cpu.a libx86-core-soft-fpu.a libemulator-machine.a libstorage.a libbase.a -luser32 -lbcrypt -lkernel32 -luser32 -lgdi32 -lwinspool -lshell32 -lole32 -loleaut32 -luuid -lcomdlg32 -ladvapi32
```


#### nxvm_0_5_0600_x64.exe

```
src/app-nxvm/main.c
libvm-app.a libnxvm-product-firmware.a libx86-nxvm-product.a libx86-ibmpc-product-entry.a libx86-ibmpc-product-command.a libx86-ibmpc-product-keyboard.a libemulator-product.a libemulator-session.a libkvm-session.a libkvm-window.a libwindow.a -lgdi32 libkvm-console.a libemulator-control.a libconsole-broker.a libconsole.a libx86-debug-product.a libx86-debug-xasm32.a libnxvm-machine.a libx86-nxvm-machine.a libemulator-machine.a libx86-nxvm-machine-media.a libx86-nxvm-machine-conversion.a libkvm-base.a libx86-nxvm-board-base.a libx86-nxvm-board-support.a libx86-nxvm-chip-dma8237.a libx86-nxvm-chip-pic8259.a libx86-nxvm-chip-fdc8272.a libx86-nxvm-chip-hdc.a libx86-nxvm-chip-video.a libx86-nxvm-chip-rtc146818.a libx86-nxvm-board-at.a libx86-nxvm-chip-pit825x.a libx86-nxvm-chip-kbc8042.a libx86-nxvm-chip-keyboard.a libx86-nxvm-chip-ps2mouse.a libx86-core-machine.a libx86-core-base.a libx86-core-soft-cpu.a libx86-core-soft-fpu.a libstorage.a libbase.a -luser32 -lbcrypt libx86-nxvm-product-exact.a -lkernel32 -luser32 -lgdi32 -lwinspool -lshell32 -lole32 -loleaut32 -luuid -lcomdlg32 -ladvapi32
```


#### nxvm_0_5_0600_whp.exe

```
src/app-nxvm/main.c
libvm-app.a libnxvm-product-firmware.a libx86-nxvm-product.a libx86-ibmpc-product-entry.a libx86-ibmpc-product-command.a libx86-ibmpc-product-keyboard.a libemulator-product.a libemulator-session.a libkvm-session.a libkvm-window.a libwindow.a -lgdi32 libkvm-console.a libemulator-control.a libconsole-broker.a libconsole.a libx86-debug-product.a libx86-debug-xasm32.a libnxvm-machine.a libx86-nxvm-machine.a libemulator-machine.a libx86-nxvm-machine-media.a libx86-nxvm-machine-conversion.a libkvm-base.a libx86-nxvm-board-base.a libx86-nxvm-board-support.a libx86-nxvm-chip-dma8237.a libx86-nxvm-chip-pic8259.a libx86-nxvm-chip-fdc8272.a libx86-nxvm-chip-hdc.a libx86-nxvm-chip-video.a libx86-nxvm-chip-rtc146818.a libx86-nxvm-board-at.a libx86-nxvm-chip-pit825x.a libx86-nxvm-chip-kbc8042.a libx86-nxvm-chip-keyboard.a libx86-nxvm-chip-ps2mouse.a libx86-core-whp.a libx86-core-base-untrained.a -lwinhvplatform -lwinhvemulation libstorage.a libbase.a -luser32 -lbcrypt libvm-product-service.a -lkernel32 -luser32 -lgdi32 -lwinspool -lshell32 -lole32 -loleaut32 -luuid -lcomdlg32 -ladvapi32
```


#### runos.exe

```
src/app-runos/product/main.c
src/app-runos/product/config.c
src/app-runos/product/controls.c
src/app-runos/board/media.c
src/app-runos/board/input.c
src/app-runos/machine/session.c
src/app-runos/machine/console.c
src/app-runos/storage/vhd.c
src/app-runos/machine/scanout.c
src/app-runos/machine/probe.c
src/app-runos/board/power.c
src/app-runos/board/ports.c
src/app-runos/board/pci.c
src/app-runos/board/transfer.c
src/app-runos/board/bar.c
src/app-runos/board/display.c
src/app-runos/board/ide.c
src/app-runos/board/optical_pci.c
src/app-runos/board/ohci.c
src/app-runos/storage/optical.c
src/app-runos/machine/driver.c
src/app-runos/machine/heartbeat.c
src/app-runos/board/pc.c
src/app-runos/board/ata.c
src/app-runos/board/video.c
src/app-runos/firmware/firmware.c
src/app-runos/firmware/fwcfg.c
src/app-runos/firmware/acpi.c
build/.ninja/gcc-x64-release/src/app-runos/runos-vbe.c
libx86-nxvm-chip-optical.a libx86-nxvm-chip-svga.a libx86-nxvm-ata-dma.a libx86-nxvm-chip-uart16550.a libstorage.a -lbcrypt libemulator-product.a libx86-ibmpc-product-keyboard.a libx86-nxvm-board-base.a libx86-nxvm-machine-conversion.a libemulator-session.a libkvm-session.a libkvm-window.a libwindow.a -lgdi32 libkvm-console.a libemulator-control.a libconsole-broker.a libconsole.a libemulator-machine.a libstorage.a libx86-nxvm-chip-hdc.a libx86-nxvm-board-support.a libx86-core-whp.a libx86-core-base-untrained.a -lwinhvplatform -lwinhvemulation libx86-nxvm-chip-dma8237.a libx86-nxvm-chip-pic8259.a libx86-nxvm-chip-fdc8272.a libx86-nxvm-chip-video.a libx86-nxvm-chip-rtc146818.a libx86-nxvm-board-at.a libx86-nxvm-chip-pit825x.a libx86-nxvm-chip-kbc8042.a libx86-nxvm-chip-keyboard.a libx86-nxvm-chip-ps2mouse.a libkvm-base.a libbase.a -lbcrypt -luser32 -lkernel32 -luser32 -lgdi32 -lwinspool -lshell32 -lole32 -loleaut32 -luuid -lcomdlg32 -ladvapi32
```

- my5160_0_5_0600_x86.exe 同对应 x64 的对象源及链接项，使用 x86 归档。
- my5170_0_5_0600_x86.exe 同对应 x64 的对象源及链接项，使用 x86 归档。
- mynes_0_0_0044_x86.exe 同对应 x64 的对象源及链接项，使用 x86 归档。
- myob300_0_5_0600_x86.exe 同对应 x64 的对象源及链接项，使用 x86 归档。
- mypc110_x86.exe 同对应 x64 的对象源及链接项，使用 x86 归档。
- myraidenii_0_0_0007_x86.exe 同对应 x64 的对象源及链接项，使用 x86 归档。
- nxvm_0_5_0600_x86.exe 同对应 x64 的对象源及链接项，使用 x86 归档。

#### softpc32.exe

```
src/app-softpc/product/main.c
src/app-softpc/product/config.c
src/app-softpc/product/firmware.rc
src/app-softpc/machine/machine.c
src/app-softpc/machine/driver.c
src/app-softpc/machine/input.c
src/app-softpc/machine/debug.c
src/app-softpc/machine/debug_memory.c
src/app-softpc/machine/snapshot.c
src/app-softpc/machine/snapshot_image.c
src/app-softpc/product/composed_machine.c
src/app-softpc/product/extensions.c
libstorage.a libsoftpc-machine.a libaudio-pcm.a -lole32 libaudio-midi.a -lwinmm libibmpc-product-entry.a libibmpc-product-command.a libx86-debug-product.a libx86-debug-xasm32.a libibmpc-product-hotkey.a libemulator-product.a libemulator-session.a libemulator-machine.a libstorage.a libkvm-session.a libkvm-window.a libwindow.a -lgdi32 libkvm-console.a libkvm-base.a libemulator-control.a libconsole-broker.a libconsole.a libbase.a -luser32 -lbcrypt -lkernel32 -luser32 -lgdi32 -lwinspool -lshell32 -lole32 -loleaut32 -luuid -lcomdlg32 -ladvapi32
```
