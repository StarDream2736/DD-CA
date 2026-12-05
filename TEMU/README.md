# TEMU

TEMU 的 C 仿真器位于 `temu/`；汇编示例、链接脚本和映像转换工具位于 `loongarch_sc/`。

## 启动方式

在 WSL2 的仓库根目录选择所需的启动命令。

| 启动命令 | 功能 |
| --- | --- |
| `make -C TEMU run` | 载入已构建的映像并进入控制台调试器 |
| `make -C TEMU web` | 启动网页调试器，在服务就绪后打开 Windows 默认浏览器 |

## WSL2 构建环境

在 x86_64 的 Ubuntu 22.04 WSL2 中，安装 GCC、GNU Make 4.3 或更高版本、GNU Readline 开发库、Python 3 和解压工具。

```sh
sudo apt update
sudo apt install build-essential libreadline-dev python3 unzip
```

在仓库根目录运行以下命令；课程工具链压缩包放在 `attachments/`，解压后的工具链保存在 `artifacts/toolchains/`；每次打开新终端后，重新执行 `export PATH` 命令。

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

在 `(temu)` 提示符输入 `c`，示例执行到 `0x80000010` 的 `HIT_GOOD_TRAP` 宏时，TEMU 报告 `HIT GOOD TRAP` 并返回控制台；输入 `q` 退出。

示例的 ELF、反汇编、`inst.bin`、`data.bin`、COE 和 `log.txt` 位于 `artifacts/temu/programs/logic/`，仿真器位于 `artifacts/temu/bin/temu`；只需重建仿真器时，运行 `make -C TEMU clean-temu` 再运行 `make -C TEMU run`。

```sh
loongarch32r-linux-gnusf-readelf -hSW artifacts/temu/programs/logic/logic
wc -c artifacts/temu/programs/logic/inst.bin artifacts/temu/programs/logic/data.bin
```

ELF 的入口和 `.text` 起始地址均为 `0x80000000`，链接脚本将 `.data` 放在 `0x80010000`；TEMU 清除地址最高位，将两个映像分别加载到物理地址 `0x00000000` 和 `0x00010000`，每段最多 64 KiB；`logic.S` 没有初始化数据，生成的 `data.bin` 是可正常加载的 0 字节文件。

## 控制台调试

| 命令 | 功能 |
| --- | --- |
| `help [COMMAND]` | 查看命令帮助 |
| `c`、`q` | 继续运行、退出 |
| `si [N]` | 执行 N 条指令，默认执行一条 |
| `info r`、`info w` | 查看寄存器、查看监视点 |
| `p EXPR` | 求表达式的值 |
| `x N EXPR` | 从表达式给出的地址起查看 N 个连续的 4 字节值 |
| `w EXPR`、`d N` | 设置表达式监视点、删除指定编号的监视点 |

表达式以 32 位无符号整数求值，支持十进制、`0x` 十六进制、`$a0`、`$r4`、`$pc` 等寄存器名，以及括号和 `+`、`-`、`*`、`/`、`==`、`!=`、`&&`、`||`、`!`；监视点在每条指令执行后检查，输入 `w $pc == 0x80000010` 可在 PC 到达该地址时暂停。

每次运行在程序的映像目录生成 `golden_trace.txt`；每行记录一次有效的通用寄存器写回，依次为 8 位指令 PC、2 位寄存器编号和 8 位写回值，三列均使用十六进制，以空格分隔；输出跳过分支、Store 和写入 `r0` 的指令。

## 网页调试

在 WSL2 的仓库根目录运行 `make -C TEMU web`；此入口需要 Python 3，将页面和调试接口提供在 `http://127.0.0.1:8765/`，并在服务就绪后打开 Windows 默认浏览器；使用 `WEB_PORT=8766` 可更换端口，使用 `WEB_OPEN=0` 可从终端显示的地址手动打开页面。

在网页中点击「载入程序」，选择同一构建生成的 `inst.bin` 和 `data.bin`，示例映像在 `artifacts/temu/programs/logic/`，构建方法见上文。可以单步查看当前指令，或添加 `$pc == 0x80000010` 监视点后继续运行；内存地址可以使用 `$a0 + 4` 等表达式；页面支持暂停和复位，显示 Golden Trace 最近 16 条写回，导出文件包含全部写回；每次载入的映像、仿真日志和 Trace 归档到 `artifacts/temu/web/` 的独立会话目录。

按 Ctrl+C 停止网页服务。

页面、样式、脚本和本地 HTTP 服务放在 `gui/`。[网页入口](gui/index.html)

网页启动后打开亮色方块版调试界面。

## 双端演示与 Golden Trace 对比

克隆仓库后，在 WSL2 的仓库根目录编译 `debug_demo`。[演示源码](loongarch_sc/src/debug_demo.S)

```sh
make -C TEMU/loongarch_sc USER_PROGRAM=debug_demo
```

此命令在本地 `artifacts/temu/programs/debug_demo/` 生成 `inst.bin` 和 `data.bin`。

运行 `make -C TEMU run USER_PROGRAM=debug_demo` 启动控制台;另开终端运行 `make -C TEMU web`，在网页中选择刚生成的两份映像。

| 验收项 | 控制台 | 网页 | 预期结果 |
| --- | --- | --- | --- |
| 单步 | `si` | 点击「单步」 | PC 到达 `0x80000004` |
| 监视点暂停 | `w $pc == 0x80000010`，再输入 `c` | 添加同一表达式的监视点，点击「继续运行」 | 执行 4 条指令后停在 `0x80000010` |
| 求值与内存 | `p $t1 + 1`，再输入 `x 2 $a0` | 求值 `$t1 + 1`，在内存框用 `$a0` 跳转 | 求值为 `0x0000002b`，前两个字为 `0000002a` 和 `55667788` |
| 条件分支 | `d 0`，再输入 `si` | 删除监视点 `#0`，再点击「单步」 | `beq` 跳到 `0x80000018`，跳过 `0x80000014` |
| 结束与字节写入 | `c`，再输入 `x 2 $a0` | 点击「继续运行」，查看内存第二行 | PC 为 `0x80000028`，`0x80010004` 的 32 位字为 `55665a88` |

控制台执行 `q` 后，Trace 位于 `artifacts/temu/programs/debug_demo/golden_trace.txt`;网页在复位前点击「导出 .txt」，将下载的文件保存为同一目录下的 `web-golden-trace.txt`。

```sh
cmp artifacts/temu/programs/debug_demo/golden_trace.txt \
    artifacts/temu/programs/debug_demo/web-golden-trace.txt
```

两份文件相同，`cmp` 没有输出,演示程序应产生以下 5 条记录。

```text
80000000 04 80010000
80000004 0c 0000002a
8000000c 0d 0000002a
80000018 0e 0000005a
80000020 0f 0000005a
```

导出后点击「复位」，PC 应回到 `0x80000000`，执行数和 Trace 计数归零，内存恢复为载入时的值。
