#!/bin/bash

# 指定需要清理的根目录
TARGET_DIR="/usr/local/freeswitch/log"
LOG_DIR="/alidata1/freeswitch/log"
# 指定要保留的天数（例如，15天）
DAYS_TO_KEEP=2

# 重要的安全检查：确保 TARGET_DIR 存在且不为空，以防止意外删除
if [ ! -d "$TARGET_DIR" ] || [ -z "$(ls -A "$TARGET_DIR")" ]; then
    echo "Warning: TARGET_DIR ($TARGET_DIR) does not exist or is empty. No cleanup performed." >> ${LOG_DIR}/cleanup.log
    exit 1
fi

echo "Starting cleanup in $TARGET_DIR..." >> ${LOG_DIR}/cleanup.log

# 使用 find 命令查找并删除超过指定天数的目录及其下的所有内容
# -maxdepth 1: 只在 TARGET_DIR 的第一层查找，不进入子目录
# -type d: 只查找目录
# -mtime +$DAYS_TO_KEEP: 查找修改时间超过指定天数的目录
# -exec rm -rf {} +: 对找到的每一个目录执行删除命令
find "$TARGET_DIR" -maxdepth 1 -type d -mtime "+$DAYS_TO_KEEP" -exec rm -rf {} +

echo "Cleanup finished. Directories older than $DAYS_TO_KEEP days have been deleted." >> ${LOG_DIR}/cleanup.log
