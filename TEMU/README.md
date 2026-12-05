# TEMU

TEMU 是 LoongArch32 Lite 指令集仿真器，支持 26 条课程指令，控制台和网页共用 C 仿真核心。

| 目录 | 内容 |
| --- | --- |
| [`temu/`](temu/) | 指令执行、存储和调试 |
| [`loongarch_sc/`](loongarch_sc/) | 汇编示例、链接脚本和映像构建 |
| [`gui/`](gui/) | 网页界面和本地 HTTP 服务 |

## 构建环境

在 x86_64 的 Ubuntu 22.04 WSL2 中安装 GCC、GNU Make 4.3 或更高版本、Readline 开发库和 Python 3。

```sh
sudo apt update
sudo apt install build-essential libreadline-dev python3
```

构建汇编示例时，将支持 `-mabi=ilp32s` 的 LoongArch32 交叉工具链的 `bin/` 目录加入 `PATH`，默认工具前缀为 `loongarch32r-linux-gnusf-`。

以下代码块中的构建和启动命令均从 WSL2 的仓库根目录运行。

## 构建示例映像

[`debug_demo.S`](loongarch_sc/src/debug_demo.S) 演示字与字节访存、条件分支和监视点调试。

```sh
demo_dir=$(mktemp -d)
make -C TEMU/loongarch_sc USER_PROGRAM=debug_demo TESTCASE_BUILD_DIR="$demo_dir"
wslpath -w "$demo_dir"
```

`wslpath` 显示生成目录的 Windows 路径，该目录内的 `inst.bin` 来自 ELF 的 `.text` 段，`data.bin` 来自 `.data` 段。

指令和数据映像分别装入地址 `0x80000000` 和 `0x80010000`，每份映像最大为 64 KiB，数据映像可为空。

## 网页调试

同时使用两种调试入口时，在另一个 WSL2 终端启动网页服务。

```sh
make -C TEMU web
```

在 `TEMU/` 目录中可直接运行 `make web`。

服务就绪后会打开 Windows 默认浏览器，也可手动访问 [本地调试页](http://127.0.0.1:8765/)。

点击「载入程序」，在上一步显示的 Windows 目录中选择同一次构建生成的 `inst.bin` 和 `data.bin`。

- 页面提供运行、暂停、单步、复位、内存、表达式和监视点操作。
- 使用 `WEB_PORT=8766` 可更换端口，使用 `WEB_OPEN=0` 可从终端显示的地址手动打开。
- 按 `Ctrl+C` 停止网页服务。

## 控制台调试

在构建演示映像的同一个终端运行以下命令，沿用其中的 `demo_dir`。

```sh
make -C TEMU run USER_PROGRAM=debug_demo TESTCASE_BUILD_DIR="$demo_dir"
```

| 命令 | 功能 |
| --- | --- |
| `help [COMMAND]` | 查看命令帮助 |
| `c`、`q` | 继续运行、退出 |
| `si [N]` | 执行 N 条指令，默认执行一条 |
| `info r`、`info w` | 查看寄存器和监视点 |
| `p EXPR` | 求表达式的值 |
| `x N EXPR` | 从表达式给出的地址起查看 N 个连续的 32 位字 |
| `w EXPR`、`d N` | 设置监视点、删除指定编号的监视点 |

表达式按 32 位无符号整数求值，支持十进制、`0x` 十六进制、寄存器名、括号和 `+`、`-`、`*`、`/`、`==`、`!=`、`&&`、`||`、`!`。

## 演示与 Golden Trace

在控制台或网页上载入 `debug_demo`，按以下步骤观察程序状态。

1. 添加表达式 `$pc == 0x80000010` 的监视点并运行，程序执行 4 条指令后暂停在该地址。
2. 求值 `$t1 + 1` 得到 `0x0000002b`，从 `$a0` 查看内存可见前两个字为 `0000002a` 和 `55667788`。
3. 删除监视点后单步执行 `beq`，PC 跳到 `0x80000018`，继续运行会在 `0x80000028` 结束，地址 `0x80010004` 的值变为 `55665a88`。

控制台在映像目录生成 `golden_trace.txt`，网页在复位前点击「导出 .txt」可取得完整记录，两端运行同一演示程序时均生成 5 条写回记录。

Golden Trace 的每行依次为指令 PC、目标寄存器编号和写入值，三列以空格分隔，分别使用 8、2、8 位十六进制数。

记录跳过分支、Store 和对 `r0` 的写入，可用 `cmp` 比较两端生成的文件。
