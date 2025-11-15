@echo off
REM Examples of using CAST-128 CLI utility

echo ========================================
echo CAST-128 Usage Examples
echo ========================================
echo.

if not exist cast128.exe (
    echo ERROR: cast128.exe not found!
    echo Please run build.bat first
    pause
    exit /b 1
)

echo Creating test file...
echo This is a secret message that needs to be encrypted! > secret.txt
echo Это секретное сообщение, которое нужно зашифровать! >> secret.txt
echo.

echo Example 1: Encrypting with CBC mode (default)
echo Command: cast128.exe -e -k 0123456789ABCDEF0123456789ABCDEF -i secret.txt -o secret.enc
echo.
cast128.exe -e -k 0123456789ABCDEF0123456789ABCDEF -i secret.txt -o secret.enc
echo.
pause

echo.
echo Example 2: Decrypting the file
echo Command: cast128.exe -d -k 0123456789ABCDEF0123456789ABCDEF -i secret.enc -o decrypted.txt
echo.
cast128.exe -d -k 0123456789ABCDEF0123456789ABCDEF -i secret.enc -o decrypted.txt
echo.
pause

echo.
echo Comparing original and decrypted files:
fc /b secret.txt decrypted.txt
echo.
pause

echo.
echo Example 3: Encrypting with ECB mode
echo Command: cast128.exe -e -k FEDCBA9876543210FEDCBA9876543210 -i secret.txt -o secret_ecb.enc -m ecb
echo.
cast128.exe -e -k FEDCBA9876543210FEDCBA9876543210 -i secret.txt -o secret_ecb.enc -m ecb
echo.
pause

echo.
echo Example 4: Quiet mode
echo Command: cast128.exe -e -k AABBCCDDEEFF00112233445566778899 -i secret.txt -o secret_quiet.enc -q
cast128.exe -e -k AABBCCDDEEFF00112233445566778899 -i secret.txt -o secret_quiet.enc -q
echo (No output in quiet mode)
echo.

echo.
echo ========================================
echo All examples completed!
echo ========================================
pause

