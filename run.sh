#!/bin/bash

if [ -x "./audit_uk" ]; then
    BIN="./audit_uk"
elif [ -x "./build/audit_uk" ]; then
    BIN="./build/audit_uk"
else
    echo "Бинарник audit_uk не найден (сначала собери проект в build/)"
    exit 1
fi

# Чистим окружение от переменных snap-версии VS Code, иначе Qt падает
env -i HOME="$HOME" LANG="${LANG:-ru_RU.UTF-8}" DISPLAY="$DISPLAY" XAUTHORITY="$XAUTHORITY" WAYLAND_DISPLAY="$WAYLAND_DISPLAY" XDG_RUNTIME_DIR="$XDG_RUNTIME_DIR" "$BIN" "$@"
