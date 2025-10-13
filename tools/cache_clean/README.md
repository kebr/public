# Cache Clean Script

## Overview

The `cache_clean.cmd` script is a Windows batch file designed to perform system cleanup tasks, including clearing temporary files, NVIDIA cache, and game-specific cache (e.g., Call of Duty GLCache). It also runs disk defragmentation and generates a detailed cleanup report.

## Features

- Deletes temporary files from system and user directories.
- Clears NVIDIA cache directories (`DXCache`, `GLCache`, and `NV_Cache`).
- Prompts the user to specify the Call of Duty installation folder and removes its `GLCache` if present.
- Runs `cleanmgr` for system cleanup.
- Defragments all available drives.
- Generates a cleanup report (`cache_clean_report.txt`) in the script's directory.

## Requirements

- **Administrator Privileges**: The script must be run as an administrator.
- **Windows OS**: The script is designed for Windows systems.

## Usage

1. **Run as Administrator**:
   - Right-click the script file and select "Run as administrator."
   - If not run as an administrator, the script will terminate with an error message.

2. **Follow Prompts**:
   - The script will prompt you to enter the path to your Call of Duty installation folder (if applicable).

3. **View Report**:
   - After execution, a detailed report (`cache_clean_report.txt`) will be available in the script's directory.

## Notes

- Ensure you have sufficient permissions to delete files and folders in the specified locations.
- The script uses `cleanmgr` with `sagerun:1`. Configure `cleanmgr` settings beforehand using `cleanmgr /sageset:1`.

## Disclaimer

Use this script at your own risk. Ensure you understand the operations it performs before running it. The author is not responsible for any unintended consequences.