# CAST-128 - Быстрый старт

## Компиляция (Windows)

Просто запустите:
```cmd
build.bat
```

Или вручную:
```cmd
gcc -O2 -c Cast128.c cast128_cli.c
gcc Cast128.o cast128_cli.o -o cast128.exe
```

## Использование

### Зашифровать файл
```cmd
cast128.exe -e -k 0123456789ABCDEF0123456789ABCDEF -i myfile.txt -o myfile.enc
```

### Расшифровать файл
```cmd
cast128.exe -d -k 0123456789ABCDEF0123456789ABCDEF -i myfile.enc -o myfile.txt
```

### Справка
```cmd
cast128.exe -h
```

## Примеры

Запустите файл с примерами:
```cmd
examples.bat
```

## Важно

- Ключ должен быть **32 шестнадцатеричных символа** (128 бит)
- По умолчанию используется режим **CBC** (более безопасный)
- IV автоматически генерируется и сохраняется в зашифрованном файле
- **Не теряйте ключ!** Без него невозможно расшифровать данные

## Генерация случайного ключа

PowerShell:
```powershell
-join ((48..57) + (65..70) | Get-Random -Count 32 | % {[char]$_})
```

Онлайн: https://www.random.org/strings/

