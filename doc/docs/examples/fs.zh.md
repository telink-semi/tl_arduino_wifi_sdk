> [English](fs.md) | 中文

# 文件系统示例

| 示例 | 重点 |
| --- | --- |
| `fs` | LittleFS 读取/定位 |

### fs

`sdk/libraries/FS/examples/fs/fs.ino`

**用途：** 演示 LittleFS 文件读取和定位。

**关键接口：** `littleFS.open("/hello.txt", "r")`、`file.read()`、
`file.seek(0)`、`file.close()`。

**现象：** 启动时读取一次 `/hello.txt`，之后每秒回到文件头再读一次。文件
必须存在于已烧录的 LittleFS 镜像中，镜像制作和烧录见
[文件系统实验](#文件系统实验)。

## 文件系统实验

**概述**
本实验旨在帮助开发者了解 WiFi 系列文件系统的基本使用，主要包括`镜像文件制作`、`镜像文件烧录`以及`软件操作`。

### 镜像文件制作
Arduino WiFi 系列使用 littleFS 作为文件系统，关于 littleFS 系统的详细介绍请参考[LittleFS GitHub 主页](https://github.com/littlefs-project/littlefs)。
使用 littlefs-python 工具来制作镜像文件，步骤如下：  
Step1. 安装 python 环境（已有可忽略）。  
Step2. 打开终端，使用`pip install littlefs-python`来安装相关软件包。  
Step3. 准备需要打包的文件，统一放在一个文件夹下，该文件夹便是文件系统的根目录。  
Step4. 使用`python -m littlefs create --block-size=4096 --block-count=64 [folder path] [image file path]`来进行打包。  
**注意**：WiFi 系列预留了`256KB`的 Flash 空间供文件系统使用，请注意打包的文件大小。

### 镜像文件烧录
镜像文件的烧录步骤如下：  
Step1. 下载[WiFi 系列烧录工具](https://doc.telink-semi.cn/arduino/tools/telink_wifi_upload_tool_v100.zip)到本地并解压。  
Step2. 打开终端并进入到解压的目录下。  
Step3. 使用`sctool.exe -p [serial] -b 2000000 -da ./da/da.ram.bin --after hw_reset flash_write 0x80180000 [image file]`指令进行烧录。

### 软件操作
请使用 FS 示例`Arduino IDE->File->Examples->FS->fs`进行基本的文件操作测试。
文件系统相关的 API 的使用请参照[编程参考](../api_reference/fs_wire.zh.md)中的 FS 章节。

## 另见

- [示例索引](README.zh.md)
- [开发者指南](../developer_guide.zh.md)
- [文件系统与 I2C API](../api_reference/fs_wire.zh.md)
