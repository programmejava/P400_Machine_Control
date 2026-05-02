#!/bin/bash
# deploy.sh — 将 P400BurnerControl 打包成独立可运行的目录（含全部依赖库）
# 用法：在项目根目录执行  bash scripts/deploy.sh
# 输出：dist/P400BurnerControl-<version>-linux-aarch64.tar.gz

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"
BUILD_DIR="$PROJECT_DIR/build"
BINARY="$BUILD_DIR/P400BurnerControl"

# ── 读取版本号 ─────────────────────────────────────────────────
VERSION=$(grep -m1 'project.*VERSION' "$PROJECT_DIR/CMakeLists.txt" \
    | grep -oP '(?<=VERSION )[0-9]+\.[0-9]+\.[0-9]+' || echo "1.0.0")
ARCH=$(uname -m)
PKG_NAME="P400BurnerControl-${VERSION}-linux-${ARCH}"
DIST_DIR="$PROJECT_DIR/dist/${PKG_NAME}"

echo "==> 打包目标: $PKG_NAME"
echo "==> 构建目录: $BUILD_DIR"

# ── 确认可执行文件存在 ────────────────────────────────────────
if [[ ! -f "$BINARY" ]]; then
    echo "错误: 可执行文件不存在，请先编译: cd build && ninja"
    exit 1
fi

# ── 清理并创建目录结构 ─────────────────────────────────────────
rm -rf "$DIST_DIR"
mkdir -p "$DIST_DIR/lib" \
         "$DIST_DIR/plugins/platforms" \
         "$DIST_DIR/plugins/sqldrivers" \
         "$DIST_DIR/plugins/imageformats" \
         "$DIST_DIR/plugins/xcbglintegrations" \
         "$DIST_DIR/plugins/styles" \
         "$DIST_DIR/plugins/platformthemes" \
         "$DIST_DIR/plugins/egldeviceintegrations" \
         "$DIST_DIR/config"

# ── 拷贝可执行文件 ─────────────────────────────────────────────
cp "$BINARY" "$DIST_DIR/"

# ── 拷贝配置文件 ───────────────────────────────────────────────
cp "$PROJECT_DIR/config/machine_config.json" "$DIST_DIR/config/"

# ── 收集直接和间接依赖的 .so（递归 ldd）──────────────────────
collect_libs() {
    local binary="$1"
    ldd "$binary" 2>/dev/null \
        | grep "=> /" \
        | awk '{print $3}' \
        | grep -v "^$"
}

COPIED_LIBS=()
copy_lib_with_deps() {
    local lib="$1"
    # 跳过系统基础库（目标机器一定有）
    local basename
    basename=$(basename "$lib")
    [[ "$basename" =~ ^(libc\.so|libpthread\.so|libm\.so|libdl\.so|librt\.so|libgcc_s\.so|ld-linux) ]] && return
    # 避免重复拷贝
    for already in "${COPIED_LIBS[@]}"; do
        [[ "$already" == "$lib" ]] && return
    done
    COPIED_LIBS+=("$lib")
    cp -L "$lib" "$DIST_DIR/lib/" 2>/dev/null || true
    # 递归收集二阶依赖
    while IFS= read -r dep; do
        copy_lib_with_deps "$dep"
    done < <(collect_libs "$lib")
}

echo "==> 收集共享库依赖..."
while IFS= read -r lib; do
    copy_lib_with_deps "$lib"
done < <(collect_libs "$BINARY")

# ── 拷贝 Qt 插件 ──────────────────────────────────────────────
QT_PLUGIN_ROOT="/lib/${ARCH}-linux-gnu/qt6/plugins"
echo "==> 拷贝 Qt 插件..."

copy_plugin_dir() {
    local src="$QT_PLUGIN_ROOT/$1"
    local dst="$DIST_DIR/plugins/$1"
    [[ -d "$src" ]] || return
    mkdir -p "$dst"
    for so in "$src"/*.so; do
        [[ -f "$so" ]] || continue
        cp -L "$so" "$dst/"
        # 也收集插件本身的依赖
        while IFS= read -r dep; do
            copy_lib_with_deps "$dep"
        done < <(collect_libs "$so")
    done
}

copy_plugin_dir platforms
copy_plugin_dir sqldrivers
copy_plugin_dir imageformats
copy_plugin_dir xcbglintegrations
copy_plugin_dir styles
copy_plugin_dir platformthemes
copy_plugin_dir egldeviceintegrations

# ── 生成 qt.conf（告知 Qt 插件路径）────────────────────────────
cat > "$DIST_DIR/qt.conf" <<'EOF'
[Paths]
Plugins = plugins
EOF

# ── 生成启动脚本 ───────────────────────────────────────────────
cat > "$DIST_DIR/run.sh" <<'LAUNCHER'
#!/bin/bash
# P400BurnerControl 启动脚本
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export LD_LIBRARY_PATH="$SCRIPT_DIR/lib:$LD_LIBRARY_PATH"
export QT_PLUGIN_PATH="$SCRIPT_DIR/plugins"
export QT_QPA_PLATFORM="${QT_QPA_PLATFORM:-xcb}"
# 切换到程序目录，使 config/ 路径可以找到
cd "$SCRIPT_DIR"
exec "$SCRIPT_DIR/P400BurnerControl" "$@"
LAUNCHER
chmod +x "$DIST_DIR/run.sh"

# ── 打包 tar.gz ───────────────────────────────────────────────
echo "==> 打包压缩..."
mkdir -p "$PROJECT_DIR/dist"
cd "$PROJECT_DIR/dist"
tar czf "${PKG_NAME}.tar.gz" "${PKG_NAME}/"

echo ""
echo "✔ 完成: dist/${PKG_NAME}.tar.gz"
echo "  解压后运行: ./${PKG_NAME}/run.sh"
du -sh "$PROJECT_DIR/dist/${PKG_NAME}.tar.gz"
