# File System Examples

| Example | Focus |
| --- | --- |
| `fs` | LittleFS read/seek |

### fs

`sdk/libraries/FS/examples/fs/fs.ino`

**Purpose:** demonstrate LittleFS file reads and seeking.

**Key APIs:** `littleFS.open("/hello.txt", "r")`, `file.read()`,
`file.seek(0)`, `file.close()`.

**Behavior:** reads `/hello.txt` at boot and once per second with a rewind.
The file must exist in the flashed LittleFS image; see
[File System Experiment](#file-system-experiment) for image creation and
flashing.

## File System Experiment

**Overview**
This experiment aims to help developers understand the basic usage of the WiFi
series file system, mainly including `image file creation`, `image file
flashing`, and `software operations`.

### Image File Creation
The Arduino WiFi series uses littleFS as the file system. For more detailed
information about the littleFS system, please refer to
[LittleFS GitHub Homepage](https://github.com/littlefs-project/littlefs).
To create an image file using the littlefs-python tool, follow these steps:  
Step1. Install a Python environment (skip if already installed).  
Step2. Open your terminal and use `pip install littlefs-python` to install the required software packages.  
Step3. Prepare the files you want to package. All these files should be placed in one folder, which will serve as the root directory of the file system.  
Step4. Use `python -m littlefs create --block-size=4096 --block-count=64 [folder path] [image file path]` to package them.  
**Note**: The WiFi series reserves `256KB` of Flash space for the file system, so please ensure that the total size of the packaged files does not exceed this limit.

### Image File Flashing
The steps to flash an image file are as follows:  
Step1. Download the [WiFi Series Programming Tool](https://doc.telink-semi.cn/arduino/tools/telink_wifi_upload_tool_v100.zip) and extract it to your local machine.  
Step2. Open a terminal and navigate to the extracted directory.  
Step3. Use the `sctool.exe -p [serial] -b 2000000 -da ./da/da.ram.bin --after hw_reset flash_write 0x80180000 [image file]` command to flash the image.

### Software Operations
Please use the FS example in `Arduino IDE->File->Examples->FS->fs` for basic file operation testing.  
For usage of file system-related APIs, please refer to the FS section in the [Programming Reference](../api_reference/fs_wire.md).

## See also

- [Examples index](README.md)
- [Developer Guide](../developer_guide.md)
- [File System and I2C API](../api_reference/fs_wire.md)
