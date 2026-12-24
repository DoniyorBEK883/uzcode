#!/bin/sh
# UZCODE 2.0 o'rnatish (Linux / macOS)
set -e
PAPKA="$(cd "$(dirname "$0")" && pwd)"
CXX="$(command -v g++ || command -v clang++ || true)"
[ -n "$CXX" ] || { echo "[X] C++ kompilyator topilmadi. g++ o'rnating."; exit 1; }
mkdir -p "$HOME/.local/bin"
"$CXX" -std=c++17 -O2 -pthread "$PAPKA/uzcode.cpp" -o "$HOME/.local/bin/uzcode"
echo "[+] O'rnatildi: $HOME/.local/bin/uzcode"
if command -v code >/dev/null 2>&1; then
    code --install-extension "$PAPKA/uzcode-vscode.vsix" --force >/dev/null 2>&1 && echo "[+] VS Code kengaytmasi o'rnatildi"
fi
case ":$PATH:" in
    *":$HOME/.local/bin:"*) ;;
    *) echo '[!] PATH ga qo'"'"'shing: export PATH="$HOME/.local/bin:$PATH"' ;;
esac
