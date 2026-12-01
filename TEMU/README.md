# TEMU

TEMU 的 C 仿真器位于 `temu/`。汇编示例、链接脚本和映像转换工具位于 `loongarch_sc/`。

## WSL2 构建环境

在 x86_64 的 Ubuntu 22.04 WSL2 中，安装 GCC、GNU Make 4.3 或更高版本、GNU Readline 开发库和解压工具。

```sh
sudo apt update
sudo apt install build-essential libreadline-dev unzip
```

在仓库根目录运行以下命令。课程工具链压缩包放在 `attachments/`，解压后的工具链保存在 `artifacts/toolchains/`。每次打开新终端后，重新执行 `export PATH` 命令。

```sh
mkdir -p artifacts/toolchains
unzip -p attachments/loongarch32r-linux-gnusf-2022-05-20-x86.zip \
    loongarch32r-linux-gnusf-2022-05-20-x86.tar.gz | tar -xz -C artifacts/toolchains
export PATH="$PWD/artifacts/toolchains/loongarch32r-linux-gnusf-2022-05-20/bin:$PATH"
loongarch32r-linux-gnusf-gcc --version
```

## 构建和运行示例

从仓库根目录运行以下命令以清理并重建 `logic.S` 的映像和仿真器。

```sh
make -C TEMU clean
make -C TEMU/loongarch_sc
make -C TEMU run
```

在 `(temu)` 提示符输入 `c`。示例执行到 `0x80000010` 的 `HIT_GOOD_TRAP` 宏时，TEMU 报告 `HIT GOOD TRAP` 并返回控制台。输入 `q` 退出。

示例的 ELF、反汇编、`inst.bin`、`data.bin`、COE 和 `log.txt` 位于 `artifacts/temu/programs/logic/`，仿真器位于 `artifacts/temu/bin/temu`。只需重建仿真器时，运行 `make -C TEMU clean-temu` 再运行 `make -C TEMU run`。

```sh
loongarch32r-linux-gnusf-readelf -hSW artifacts/temu/programs/logic/logic
wc -c artifacts/temu/programs/logic/inst.bin artifacts/temu/programs/logic/data.bin
```

ELF 的入口和 `.text` 起始地址均为 `0x80000000`。链接脚本将 `.data` 放在 `0x80010000`。TEMU 清除地址最高位，将两个映像分别加载到物理地址 `0x00000000` 和 `0x00010000`，每段最多 64 KiB。`logic.S` 没有初始化数据，生成的 `data.bin` 是可正常加载的 0 字节文件。
