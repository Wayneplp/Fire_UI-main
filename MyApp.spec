# -*- mode: python ; coding: utf-8 -*-
# 百安消防主站 — 单文件 exe（onefile），无控制台，长期运行
# 可写数据(history.json / app.log) 落在 exe 同级 data 子目录

from pathlib import Path
import sys

conda_bin = Path(sys.prefix) / 'Library' / 'bin'
conda_dlls = Path(sys.prefix) / 'DLLs'

binaries = [('.\\PCANBasic.dll', '.')]
# 新版 conda 可能是 ffi-8.dll，旧版是 ffi.dll；有哪个打哪个
for name in ('ffi-8.dll', 'ffi.dll', 'sqlite3.dll'):
    for folder in (conda_bin, conda_dlls):
        p = folder / name
        if p.exists():
            binaries.append((str(p), '.'))
            break

a = Analysis(
    ['can_init.py'],
    pathex=[],
    binaries=binaries,
    datas=[('base/www', 'base/www')],
    hiddenimports=[
        'can',
        'can.interfaces.pcan',
        'can.interfaces.pcan.pcan',
        'can.interfaces.pcan.basic',
        'webview',
        'webview.platforms.winforms',
        'webview.platforms.edgechromium',
        'clr',
        'bottle',
        'proxy_tools',
    ],
    hookspath=[],
    hooksconfig={},
    runtime_hooks=[],
    excludes=[],
    noarchive=False,
    optimize=0,
)
pyz = PYZ(a.pure)

exe = EXE(
    pyz,
    a.scripts,
    a.binaries,
    a.datas,
    [],
    name='百安消防主站',
    debug=False,
    bootloader_ignore_signals=False,
    strip=False,
    upx=False,
    upx_exclude=[],
    runtime_tmpdir=None,
    console=False,
    disable_windowed_traceback=False,
    argv_emulation=False,
    target_arch=None,
    codesign_identity=None,
    entitlements_file=None,
)
