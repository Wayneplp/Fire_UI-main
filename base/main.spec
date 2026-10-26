# -*- mode: python ; coding: utf-8 -*-

block_cipher = None

a = Analysis(
    ['web_binding2.py'],
    pathex=[],
    binaries=[],
    datas=[('www', 'www')],  # 包含www文件夹及其内容
    hiddenimports=[
        'serial',
        'serial.tools',
        'serial.tools.list_ports',
        'webview',
        'numpy',
        'config_loader',
    ],
    hookspath=[],
    hooksconfig={},
    runtime_hooks=[],
    excludes=[],
    win_no_prefer_redirects=False,
    win_private_assemblies=False,
    cipher=block_cipher,
    noarchive=False,
)

pyz = PYZ(a.pure, a.zipped_data, cipher=block_cipher)

exe = EXE(
    pyz,
    a.scripts,
    a.binaries,
    a.zipfiles,
    a.datas,
    [],
    name='百安消防主站控制系统',
    debug=False,
    bootloader_ignore_signals=False,
    strip=False,
    upx=True,
    upx_exclude=[],
    runtime_tmpdir=None,
    console=False,
    disable_windowed_traceback=False,
    argv_emulation=False,
    target_arch=None,
    codesign_identity=None,
    entitlements_file=None,
)
