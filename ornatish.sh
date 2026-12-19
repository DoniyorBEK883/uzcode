#!/bin/sh
# UZCODE o'rnatish (Linux / macOS)
set -e
PAPKA="$(cd "$(dirname "$0")" && pwd)"
PY="$(command -v python3 || true)"
if [ -z "$PY" ]; then
    echo "[X] python3 topilmadi. Avval Python 3.9+ ni o'rnating."; exit 1
fi
"$PY" -c "import sys; sys.exit(0 if sys.version_info >= (3, 9) else 1)" || {
    echo "[X] Python 3.9 yoki yangisi kerak."; exit 1; }

mkdir -p "$HOME/.local/share/uzcode" "$HOME/.local/bin"
cp "$PAPKA/uzcode.py" "$HOME/.local/share/uzcode/uzcode.py"
printf '#!/bin/sh\nexec "%s" "%s/.local/share/uzcode/uzcode.py" "$@"\n' "$PY" "$HOME" > "$HOME/.local/bin/uzcode"
chmod +x "$HOME/.local/bin/uzcode"
echo "[+] O'rnatildi: $HOME/.local/bin/uzcode"

if command -v code >/dev/null 2>&1 && [ -f "$PAPKA/uzcode-vscode.vsix" ]; then
    code --install-extension "$PAPKA/uzcode-vscode.vsix" --force >/dev/null 2>&1 && \
        echo "[+] VS Code uchun UZCODE kengaytmasi o'rnatildi"
fi

case ":$PATH:" in
    *":$HOME/.local/bin:"*) ;;
    *) echo "[!] ~/.local/bin PATH da yo'q. ~/.bashrc yoki ~/.zshrc ga qo'shing:"
       echo '    export PATH="$HOME/.local/bin:$PATH"' ;;
esac
echo "TAYYOR! Sinab ko'ring:  uzcode --versiya"
