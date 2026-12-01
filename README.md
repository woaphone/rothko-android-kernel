# Redmi K70 Ultra · Android 18 / Linux 7.3

这是 Redmi K70 至尊版（`rothko`，MediaTek MT6989）的内核移植。当前分支 `rothko/android18-7.3` 以 Android Common Kernel `bf136280696b` 为基线，接入 6.18 的设备支持，并提供 NoGZ/VHE 单包构建。[ACK 基线](https://android.googlesource.com/kernel/common/+/bf136280696b06966b7c6b2cfb7cf583431ba43d) · [设备移植提交](https://github.com/woaphone/rothko-android-kernel-7.3/commit/94c5b21a9e74b1a7e0c491bc3d1ab3d13853a11b)

## 当前进度

以下状态更新于 2026-12-01。

| 项目 | 状态 |
| --- | --- |
| Android 启动 | 7.3 已实机进入桌面，验证了 UFS 枚举、`/data` 挂载、ADB 和 SurfaceFlinger 启动。 |
| GPU 与显示 | 已接入 Mali CSF 固件，修复 GPUFREQ 绑定和 EGL 初始化所依赖的驱动路径。 |
| Wi-Fi 与 KeyMint | 已接入 MT6639 固件和复位处理。针对 Wi-Fi 随机 MAC 和热点触发的框架崩溃，修复了 MiTEE 共享缓冲区注销后跳过 FF-A 回收的问题。两版单包工作树均通过 Kleaf 与 AK3 校验，随机 MAC 和热点在新镜像上的实机结果待补。 [MiTEE 驱动](drivers/tee/mt6989/ffa_abi.c) |
| 蓝牙 | 修复 UART 关闭后重开时的 APDMA 描述符恢复，用户确认蓝牙可以开启。 |
| KernelSU | 内建主线 `339c2ac7`（版本 32741），实机 `su` 已取得 UID 0。[KernelSU 源提交](https://github.com/tiann/KernelSU/commit/339c2ac700e71ed2f33067dab137fc5a74b56725) |
| 重启 | 详细 pstore 将旧版卡点定位到 `arm-ffa` 关机入口。修复已编译、验签并回读。系统内重启与进入 fastboot 的修复后日志待补。 |

## 构建单包内核

使用 Linux x86-64 或 WSL2，安装 Git 和 Android Repo。这个仓库对应 AOSP 内核工作区里的 `common/`。用 `common-android18-7.3` manifest 同步 Kleaf 和各预编译依赖，再切到设备分支。已验证工作区的 manifest 提交为 `738ede0f697c`。[AOSP manifest](https://android.googlesource.com/kernel/manifest/+/refs/heads/common-android18-7.3)

```sh
mkdir -p rothko-kernel
cd rothko-kernel
repo init -u https://android.googlesource.com/kernel/manifest -b common-android18-7.3
repo sync -c -j4
git -C common fetch https://github.com/woaphone/rothko-android-kernel-7.3.git refs/heads/rothko/android18-7.3
git -C common switch --detach FETCH_HEAD
```

从匹配设备 ROM 的原厂 vendor 提取下表文件，放到 `common/firmware/rothko/`。这些文件是本地编译输入，下表 SHA-256 可用于核对已验证的版本。[固件配置](arch/arm64/configs/rothko_nogz_vhe_defconfig)

| 文件 | SHA-256 |
| --- | --- |
| `mali_csffw.bin` | `946f0d4bae90b7a2da47b8c4c82841c4534c289ae0569c1a043a487a6b4bb4fe` |
| `WIFI_MT6639_PATCH_MCU_dx3_1_hdr.bin` | `aa7f88e6e63b14522c994ecdcab060cc20c85019c622f0f278dd4d0959520b66` |
| `WIFI_RAM_CODE_MT6639_dx3_1.bin` | `fb864f9ff64e22752dc61dc1d4b2f321caf23430b7ab7c9599c769719e5bd64e` |
| `wifi.cfg` | `41eb07f3da4621d36b2a5958b9a9bb52dbca590a8b822c8a3c6def12b6abf4c1` |
| `txpowerctrl.cfg` | `d75fb33e6b49f1c2480ed990cd5db6be69602785fa64c92c3d47f2476e93e3b1` |
| `BT_RAM_CODE_MT6639_dx3_1_hdr.bin` | `7e6e5945733167ffe1c17061aeb06e48397dac8266f111ccf42efd23b9c75a6e` |

从工作区根目录运行已验证的 Kleaf 构建入口。Kleaf 配置指定 Clang `r596125` 和 Rust `1.98.1.p1`。[工具链版本](bazel/constants.scl)

```sh
tools/bazel run --config=fast --config=stamp --jobs=8 --lto=none \
  --defconfig_fragment=//common:rothko_nogz_vhe_defconfigs \
  //common:rothko_dist -- --destdir=out/rothko/dist
```

在 `out/rothko/dist/` 中可取 `Image.lz4`、`vmlinux`、`.config`、`System.map` 和模块清单。当前交付的 `boot.img` 用 `Image.lz4` 封装为 64 MiB、header v4、无 ramdisk 的单个镜像，并按设备现有的 AVB 配置签名。

## 从 6.18 移植到 7.3

1. **保留目标树历史。** 在目标 ACK 分支上导入设备独有驱动，对共用文件做三方合并。检查目标树已有的驱动、头文件和 Kconfig 依赖，避免重复导出模块。构建入口在 [`BUILD.bazel`](BUILD.bazel)，设备配置从 [`rothko_gki.fragment`](arch/arm64/configs/rothko_gki.fragment) 和 [`rothko_nogz_vhe_defconfig`](arch/arm64/configs/rothko_nogz_vhe_defconfig) 接入。
2. **先打通存储和显示。** 以目标 ROM 的运行设备树为准，核对 DVFSRC、调压器、UFS host/PHY 和 SCSI WLUN。确认 `/data` 挂载后，再检查 GPUFREQ、Mali 固件加载、EGL 和 SurfaceFlinger。[DVFSRC 驱动](drivers/soc/mediatek/mtk-dvfsrc.c) · [固件加载器](drivers/base/firmware_loader/main.c)
3. **复核无线设备重新开启。** 蓝牙预校准会先开关一次 UART，Android 随后再打开。每次打开都要让 8250 恢复 MediaTek 驱动持有的 DMA 描述符并重新申请通道。验收应覆盖 `0xfc6f` 应答、蓝牙反复开关和 Wi-Fi 断链恢复。[MediaTek 8250](drivers/tty/serial/8250/8250_mtk.c) · [8250 DMA](drivers/tty/serial/8250/8250_dma.c)
4. **区分 FF-A 卸载与硬件复位。** 本机 NoGZ、FF-A 1.0、无 kexec 的组合沿用 6.18 的硬件重启行为。移植时核对实际协商版本和目标配置，再分别验收系统内重启回到 Android，以及 `adb reboot bootloader` 后枚举到 fastboot。[FF-A 驱动](drivers/firmware/arm_ffa/driver.c)

---

# How do I submit patches to Android Common Kernels

1. BEST: Make all of your changes to upstream Linux. If appropriate, backport to the stable releases.
   These patches will be merged automatically in the corresponding common kernels. If the patch is already
   in upstream Linux, post a backport of the patch that conforms to the patch requirements below.
   - Do not send patches upstream that contain only symbol exports. To be considered for upstream Linux,
additions of `EXPORT_SYMBOL_GPL()` require an in-tree modular driver that uses the symbol -- so include
the new driver or changes to an existing driver in the same patchset as the export.
   - When sending patches upstream, the commit message must contain a clear case for why the patch
is needed and beneficial to the community. Enabling out-of-tree drivers or functionality is not
a persuasive case.

2. LESS GOOD: Develop your patches out-of-tree (from an upstream Linux point-of-view). Unless these are
   fixing an Android-specific bug, these are very unlikely to be accepted unless they have been
   coordinated with kernel-team@android.com. If you want to proceed, post a patch that conforms to the
   patch requirements below.

# Common Kernel patch requirements

- All patches must conform to the Linux kernel coding standards and pass `scripts/checkpatch.pl`
- Patches shall not break gki_defconfig or allmodconfig builds for arm, arm64, x86, x86_64 architectures
(see  https://source.android.com/setup/build/building-kernels)
- If the patch is not merged from an upstream branch, the subject must be tagged with the type of patch:
`UPSTREAM:`, `BACKPORT:`, `FROMGIT:`, `FROMLIST:`, or `ANDROID:`.
- All patches must have a `Change-Id:` tag (see https://gerrit-review.googlesource.com/Documentation/user-changeid.html)
- If an Android bug has been assigned, there must be a `Bug:` tag.
- All patches must have a `Signed-off-by:` tag by the author and the submitter

Additional requirements are listed below based on patch type

## Requirements for backports from mainline Linux: `UPSTREAM:`, `BACKPORT:`

- If the patch is a cherry-pick from Linux mainline with no changes at all
    - tag the patch subject with `UPSTREAM:`.
    - add upstream commit information with a `(cherry picked from commit ...)` line
    - if applicable, prefer to cherry-pick the commit from the corresponding LTS branch.
    - append new signature tags (e.g. `Bug:`, `Change-Id:`, etc.) at the end to keep the
      chronological order.
    - Example:
        - if the upstream commit message is
```
        important patch from upstream

        This is the detailed description of the important patch

        Signed-off-by: Fred Jones <fred.jones@foo.org>
```
>- then Joe Smith would upload the patch for the common kernel as
```
        UPSTREAM: important patch from upstream

        This is the detailed description of the important patch

        Signed-off-by: Fred Jones <fred.jones@foo.org>

        Bug: 135791357
        Change-Id: I4caaaa566ea080fa148c5e768bb1a0b6f7201c01
        (cherry picked from commit c31e73121f4c1ec41143423ac6ce3ce6dafdcec1)
        Signed-off-by: Joe Smith <joe.smith@foo.org>
```

- If the patch requires any changes from the upstream version, tag the patch with `BACKPORT:`
instead of `UPSTREAM:`.
    - use the same tags as `UPSTREAM:`
    - add comments about the changes under the `(cherry picked from commit ...)` line
    - Example:
```
        BACKPORT: important patch from upstream

        This is the detailed description of the important patch

        Signed-off-by: Fred Jones <fred.jones@foo.org>

        Bug: 135791357
        Change-Id: I4caaaa566ea080fa148c5e768bb1a0b6f7201c01
        (cherry picked from commit c31e73121f4c1ec41143423ac6ce3ce6dafdcec1)
        [joe: Resolved minor conflict in drivers/foo/bar.c ]
        Signed-off-by: Joe Smith <joe.smith@foo.org>
```

## Requirements for other backports: `FROMGIT:`, `FROMLIST:`,

- If the patch has been merged into an upstream maintainer tree, but has not yet
been merged into Linux mainline
    - tag the patch subject with `FROMGIT:`
    - add info on where the patch came from as `(cherry picked from commit <sha1> <repo> <branch>)`.
This must be a branch on a tree which is normally merged into Linus's tree and is not rebased. For
example, don't use `linux-next` which is rebased and never directly merged into Linus's tree, but
you *can* use SHAs from `net` *or* `net-next`, which are merged into Linus's tree at various points
in the release.
    - if changes were required, use `BACKPORT: FROMGIT:`
    - Example:
        - if the commit message in the maintainer tree is
```
        important patch from upstream

        This is the detailed description of the important patch

        Signed-off-by: Fred Jones <fred.jones@foo.org>
```
>- then Joe Smith would upload the patch for the common kernel as
```
        FROMGIT: important patch from upstream

        This is the detailed description of the important patch

        Signed-off-by: Fred Jones <fred.jones@foo.org>

        Bug: 135791357
        (cherry picked from commit 878a2fd9de10b03d11d2f622250285c7e63deace
         https://git.kernel.org/pub/scm/linux/kernel/git/foo/bar.git test-branch)
        Change-Id: I4caaaa566ea080fa148c5e768bb1a0b6f7201c01
        Signed-off-by: Joe Smith <joe.smith@foo.org>
```


- If the patch has been submitted to LKML, but not accepted into any maintainer tree
    - tag the patch subject with `FROMLIST:`
    - add a `Link:` tag with a link to the submittal on lore.kernel.org
    - add a `Bug:` tag with the Android bug (required for patches not accepted into
a maintainer tree)
    - if changes were required, use `BACKPORT: FROMLIST:`
    - Example:
```
        FROMLIST: important patch from upstream

        This is the detailed description of the important patch

        Signed-off-by: Fred Jones <fred.jones@foo.org>

        Bug: 135791357
        Link: https://lore.kernel.org/lkml/20190619171517.GA17557@someone.com/
        Change-Id: I4caaaa566ea080fa148c5e768bb1a0b6f7201c01
        Signed-off-by: Joe Smith <joe.smith@foo.org>
```

- If a patch has been submitted to the community, but rejected, do NOT use the
  `FROMLIST:` tag to try to hide this fact.  Use the `ANDROID:` tag as
  described below as this must be considered as an Android-specific submission,
  not an upstream submission as the community will not accept these changes
  as-is.

## Requirements for Android-specific patches: `ANDROID:`

- If the patch is fixing a bug to Android-specific code
    - tag the patch subject with `ANDROID:`
    - add a `Fixes:` tag that cites the patch with the bug
    - Example:
```
        ANDROID: fix android-specific bug in foobar.c

        This is the detailed description of the important fix

        Fixes: 1234abcd2468 ("foobar: add cool feature")
        Change-Id: I4caaaa566ea080fa148c5e768bb1a0b6f7201c01
        Signed-off-by: Joe Smith <joe.smith@foo.org>
```

- If the patch is a new feature
    - tag the patch subject with `ANDROID:`
    - add a `Bug:` tag with the Android bug (required for android-specific features)

## Requirements for revert patches:

- Add a reason for the revert
- Do not delete or modify the revert information that is generated when using
`git revert`
- If modifications have been made after creating the revert, include a list of
these in the commit message
- Example:
```
        Revert "ANDROID: fix android-specific bug in foobar.c"

        This reverts commit a57a7913f53e34c8a8d905444b126b3316146e69.

        Reason for revert: Breaks a lot of internal tests

        Additional modifications: Resolved merge conflicts

        Bug: 135791357
        Change-Id: I4caaaa566ea080fa148c5e768bb1a0b6f7201c01
        Signed-off-by: Joe Smith <joe.smith@foo.org>
```
