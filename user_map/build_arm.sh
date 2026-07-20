#!/bin/bash

# user_map ARM 交叉编译脚本

set -e

PROJECT_DIR=/home/d/PRj/user_map
BUILD_DIR=$PROJECT_DIR/build-arm
SDK_ENV=/opt/fsl-imx-x11/4.1.15-2.1.0/environment-setup-cortexa7hf-neon-poky-linux-gnueabi
PRO_FILE=$PROJECT_DIR/user_map.pro
TARGET_NAME=user_map
NFS_DIR=/home/d/nfs

echo "1. 进入工程目录..."
cd $PROJECT_DIR

echo "2. 加载 IMX6ULL SDK 交叉编译环境..."
source $SDK_ENV

echo "3. 创建 ARM 编译目录..."
mkdir -p $BUILD_DIR
cd $BUILD_DIR

echo "4. 执行 qmake..."
qmake $PRO_FILE

echo "5. 清理旧文件..."
make clean

echo "6. 开始编译..."
make -j4

echo "7. 检查可执行文件架构..."
file $TARGET_NAME

echo "8. 复制到 NFS 目录..."
cp $TARGET_NAME $NFS_DIR/$TARGET_NAME

echo "编译完成！"
echo "可执行文件已复制到：$NFS_DIR/$TARGET_NAME"
