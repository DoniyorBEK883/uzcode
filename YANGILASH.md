# UZCODE ni yangilash (1.0 → 1.1)

Eski versiyani o'chirish shart emas. Yangisi ustiga o'rnatiladi, dasturlaringiz joyida qoladi.

## Windows
1. Yangi arxivni oching (Extract All).
2. `ornatish.bat` ni ikki marta bosing. U uzcode.py ni yangilaydi va VS Code kengaytmasini almashtiradi.
3. VS Code ochiq bo'lsa, uni to'liq yopib qayta oching.
4. Yangi terminal ochib tekshiring: `uzcode --versiya` (UZCODE 1.1.0 chiqishi kerak).

## Linux / macOS
```
sh ornatish.sh
uzcode --versiya
```

## pip orqali o'rnatgan bo'lsangiz
Yangi papka ichida: `pip install --upgrade .`

## Kengaytma o'rnatilmasa (qo'lda)
VS Code → `Ctrl+Shift+P` → **Extensions: Install from VSIX...** → `uzcode-vscode.vsix`
