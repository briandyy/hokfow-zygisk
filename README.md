# hokfow-zygisk

Zygisk module (arm64) untuk trace/patch native FOW Honor of Kings (`libGameCore.so`).

## Build
Push ke GitHub -> tab **Actions** -> workflow `build-zygisk` -> download artifact `hokfow-zygisk.zip`.

## Install (Magisk di VM)
1. Extract zip -> folder `hokfow/` (isi: `module.prop`, `zygisk/arm64-v8a.so`)
2. Copy ke `/data/adb/modules/hokfow/`
3. Restart VM
4. Log: `logcat -s HOKFOW`

## Target
- `libGameCore.so + 0x2fc7790` FowNotify(self, obj, flag)
- `libGameCore.so + 0x2fc7280` FowIsVisible(self, idx)
